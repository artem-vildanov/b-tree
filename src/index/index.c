#include "index.h"

error_t init_new_index_view(IndexConstructor *params, arena_t *arena,
                            IndexView *out_index_view)
{
    if (!out_index_view)
        return NEW_ERROR("out index view is null", BAD_ARG_ERR);

    if (!params)
        return NEW_ERROR("params is null", BAD_ARG_ERR);

    FILE *file = fopen(params->file_path, "wx");
    if (!file)
        return NEW_ERROR("failed to create index file", CREATE_INDEX_ERR);

    IndexHeader header = {
        .page_size = params->page_size,
        .max_slots_per_page = params->max_slots_per_page,
        .root_page_id = 0,
        .pages_count = 1,
    };
    uint8_t header_buffer[INDEX_HEADER_SIZE];
    serialize_index_header(&header, header_buffer);

    PageView page_view;
    error_t err =
        new_empty_page(arena, params->page_size, 0, 0, NODE_LEAF, &page_view);
    if (is_err(err))
        return WRAP_ERROR(err);

    fseek(file, 0, SEEK_SET);
    uint64_t bytes_wrote = fwrite(header_buffer, 1, INDEX_HEADER_SIZE, file);
    if (bytes_wrote != INDEX_HEADER_SIZE)
        return NEW_ERROR("failed to write header", WRITE_INDEX_ERR);

    IndexView index_view = {
        .file = file,
        .header = &header,
    };
    *out_index_view = index_view;

    return save_page(&index_view, &page_view);
}

Error load_index_view(IndexView *index_view, char *file_path)
{
    if (index_view == NULL || file_path == NULL)
        return ERR_BAD_ARG;

    FILE *file = fopen(file_path, "r+b");
    if (file == NULL)
        return INDEX_ERR_OPEN_FILE_FAILED;

    IndexHeader header;
    uint8_t header_buf[INDEX_HEADER_SIZE];

    fseek(file, 0, SEEK_END);
    uint64_t file_size = ftell(file);
    if (file_size < INDEX_HEADER_SIZE)
        return INDEX_ERR_FILE_WITHOUT_HEADER;

    fseek(file, 0, SEEK_SET);
    uint64_t bytes_read = fread(header_buf, 1, INDEX_HEADER_SIZE, file);
    if (bytes_read != INDEX_HEADER_SIZE)
        return READ_INDEX_HEADER_ERR;

    deserialize_index_header(&header, header_buf);

    index_view->file = file;
    index_view->header = &header;

    return NO_ERR;
}

Error save_index(IndexView *index_view)
{
    if (!index_view)
        return ERR_BAD_ARG;

    uint8_t index_header_buffer[INDEX_HEADER_SIZE];
    serialize_index_header(index_view->header, index_header_buffer);

    fseek(index_view->file, 0, SEEK_SET);
    uint64_t bytes_wrote =
        fwrite(index_header_buffer, 1, INDEX_HEADER_SIZE, index_view->file);
    if (bytes_wrote != INDEX_HEADER_SIZE)
        return WRITE_INDEX_ERR;

    return NO_ERR;
}

void free_index_view(IndexView *index_view)
{
    free(index_view->header);
    free(index_view);
}

Error read_page(const IndexView *index_view, uint64_t position,
                PageView *page_view)
{
    if (index_view == NULL || page_view == NULL || position < 0 ||
        index_view->header->pages_count <= position)
        return ERR_BAD_ARG;

    page_view->page_size = index_view->header->page_size;
    uint64_t offset =
        INDEX_HEADER_SIZE + index_view->header->page_size * position;

    fseek(index_view->file, 0, SEEK_END);
    uint64_t file_size = ftell(index_view->file);

    if (file_size <= offset ||
        file_size - offset < index_view->header->page_size)
        return PAGE_ERR_BAD_PAGE_INDEX;

    fseek(index_view->file, offset, SEEK_SET);
    size_t bytes_read = fread(page_view->base, 1, index_view->header->page_size,
                              index_view->file);

    if (bytes_read != index_view->header->page_size)
        return PAGE_ERR_READ_FILE_FAILED;

    return NO_ERR;
}

error_t save_page(const IndexView *index_view, const PageView *page_view)
{
    if (!index_view)
        return NEW_ERROR("index view is null", BAD_ARG_ERR);
    if (!page_view)
        return NEW_ERROR("page view is null", BAD_ARG_ERR);

    PageHeader header;
    deserialize_page_header(&header, page_view->base);
    uint64_t offset =
        INDEX_HEADER_SIZE + header.page_id * index_view->header->page_size;

    fseek(index_view->file, offset, SEEK_SET);
    uint64_t bytes_wrote = fwrite(
        page_view->base, 1, index_view->header->page_size, index_view->file);

    if (bytes_wrote != index_view->header->page_size)
        return NEW_ERROR("failed to write to page file", WRITE_PAGE_ERR);

    return SUCCESS();
}

error_t insert_leaf_node(IndexView *index_view, PageView *page_view,
                         uint64_t insert_key, uint8_t *insert_data,
                         size_t insert_data_len);

error_t insert_inner_node(IndexView *index_view, PageView *page_view,
                          uint64_t insert_key, uint8_t *insert_data,
                          size_t insert_data_len);

error_t index_insert(IndexView *index_view, uint64_t insert_key,
                     uint8_t *insert_data, size_t insert_data_len)
{
    if (!index_view)
        return NEW_ERROR("index view is null", BAD_ARG_ERR);
    if (!index_view->header)
        return NEW_ERROR("index view header is null", BAD_ARG_ERR);
    if (!insert_data)
        return NEW_ERROR("insert data is null", BAD_ARG_ERR);

    Error err;
    PageView page_view;
    err = read_page(index_view, index_view->header->root_page_id, &page_view);
    if (err != NO_ERR)
        return err;

    PageHeader page_header;
    deserialize_page_header(&page_header, page_view.base);

    switch (page_header.node_type)
    {
    case NODE_LEAF:
        return insert_leaf_node(index_view, &page_view, insert_key, insert_data,
                                insert_data_len);
    case NODE_INNER:
        return insert_inner_node(index_view, &page_view, insert_key,
                                 insert_data, insert_data_len);
    default:
        return PAGE_ERR_UNEXPECTED_NODE_TYPE;
    }
}

Error process_leaf_node_overflow(IndexView *index_view, PageView *page_view);

Error rebalance_inner_node(IndexView *index_view, PageView *page_view);

Error insert_leaf_node(IndexView *index_view, PageView *page_view,
                       uint64_t insert_key, uint8_t *insert_data,
                       size_t insert_data_len)
{
    Error err = NO_ERR;
    size_t i = 0;

    PageHeader page_header;
    deserialize_page_header(&page_header, page_view->base);

    for (; i < page_header.slots_count; i++)
    {
        PageSlot slot;
        err = get_slot_at(page_view, i, &slot);
        if (err != NO_ERR)
            return err;

        uint64_t data_key;
        uint8_t *slot_data;
        uint16_t slot_data_len;

        err = get_leaf_slot_data_at(page_view, i, &data_key, &slot_data,
                                    &slot_data_len);
        if (err != NO_ERR)
            return err;

        if (data_key == insert_key)
            return PAGE_ERR_UNIQUE_INSERT_KEY_VIOLATION;

        if (data_key > insert_key)
            break;
    }

    bool is_page_overflow =
        index_view->header->max_slots_per_page >= page_header.slots_count + 1;

    /*
     * Запись в формате
     * insert_key:insert_data
     */
    uint8_t buffer[sizeof(uint64_t) + insert_data_len];
    uint64_t be_insert_key = htonll(insert_key);
    memcpy(buffer, &be_insert_key, sizeof(be_insert_key));
    memcpy(buffer + sizeof(be_insert_key), insert_data, insert_data_len);

    err = write_in_page(page_view, insert_data, insert_data_len, i);

    if (err == PAGE_ERR_NOT_ENOUGH_SPACE || is_page_overflow)
    {
        return process_leaf_node_overflow(index_view, page_view);
    }
    else if (err != NO_ERR)
        return err;

    err = save_page(index_view, page_view);
    if (err != NO_ERR)
        return err;

    return NO_ERR;
}

Error insert_inner_node(IndexView *index_view, PageView *page_view,
                        uint64_t insert_key, uint8_t *insert_data,
                        size_t insert_data_len)
{
    if (!index_view || !page_view || !insert_data)
        return ERR_BAD_ARG;

    uint64_t next_page_id;
    Error err = inner_page_search(page_view, insert_key, &next_page_id);
    if (err != NO_ERR)
        return err;

    PageView next_page_view;
    err = read_page(index_view, next_page_id, &next_page_view);
    if (err != NO_ERR)
        return err;

    PageHeader page_header;
    deserialize_page_header(&page_header, next_page_view.base);

    switch (page_header.node_type)
    {
    case NODE_LEAF:
        return insert_leaf_node(index_view, &next_page_view, insert_key,
                                insert_data, insert_data_len);
    case NODE_INNER:
        return insert_inner_node(index_view, &next_page_view, insert_key,
                                 insert_data, insert_data_len);
    default:
        return PAGE_ERR_UNEXPECTED_NODE_TYPE;
    }
}

Error process_inner_node_overflow(IndexView *index_view, PageView *page_view);

Error process_leaf_node_overflow(IndexView *index_view, PageView *page_view)
{
    // РАЗДЕЛЕНИЕ УЗЛА НА ДВЕ ЧАСТИ

    PageHeader page_header;
    deserialize_page_header(&page_header, page_view->base);

    // от 0 до divide_by - 1 : ключи левого узла
    // от divide_by до slots_count - 1 : ключи правого узла

    size_t divide_by = page_header.slots_count / 2;
    uint64_t new_page_id = index_view->header->pages_count;
    PageView left_node_page_view, right_node_page_view;

    Error err = new_empty_page(index_view->header->page_size,
                               page_header.page_id, page_header.parent_page_id,
                               NODE_LEAF, &left_node_page_view);
    if (err != NO_ERR)
        return err;

    err = new_empty_page(index_view->header->page_size, new_page_id,
                         page_header.parent_page_id, NODE_LEAF,
                         &right_node_page_view);
    if (err != NO_ERR)
        return err;

    size_t left_node_i, right_node_i;

    for (size_t i = 0; i < page_header.slots_count; i++)
    {
        PageSlot slot;
        Error err = get_slot_at(page_view, i, &slot);
        if (err != NO_ERR)
            return err;

        uint8_t *slot_data = get_data_by_slot(page_view, &slot);

        if (i < divide_by)
        {
            err = write_in_page(&left_node_page_view, slot_data, slot.size,
                                left_node_i);
            if (err != NO_ERR)
                return err;
            left_node_i++;
        }
        else
        {
            err = write_in_page(&right_node_page_view, slot_data, slot.size,
                                right_node_i);
            if (err != NO_ERR)
                return err;
            right_node_i++;
        }
    }

    err = save_page(index_view, &left_node_page_view);
    if (err != NO_ERR)
        return err;

    err = save_page(index_view, &right_node_page_view);
    if (err != NO_ERR)
        return err;

    index_view->header->pages_count++;
    err = save_index(index_view);
    if (err != NO_ERR)
        return err;

    // ВСТАВКА РАЗДЕЛИТЕЛЯ В РОДИТЕЛЬСКИЙ УЗЕЛ

    uint64_t left_slot_divider;
    uint16_t data_len;
    uint8_t *data_raw;

    err = get_leaf_slot_data_at(&right_node_page_view, 0, &left_slot_divider,
                                &data_raw, &data_len);
    if (err != NO_ERR)
        return err;

    PageView parent_node_page_view;
    err = read_page(index_view, page_header.parent_page_id,
                    &parent_node_page_view);
    if (err != NO_ERR)
        return err;

    PageHeader parent_node_page_header;
    deserialize_page_header(&parent_node_page_header,
                            parent_node_page_view.base);

    size_t i = 0;
    for (; i < parent_node_page_header.slots_count; i++)
    {
        uint64_t found_divider, next_page_id;
        err =
            get_inner_slot_data_at(page_view, i, &found_divider, &next_page_id);
        if (err != NO_ERR)
            return err;

        if (left_slot_divider < found_divider)
            break;
    }

    /*
     * Запись в формате
     * new_page_id если пишем в самый правый слот (подставляем new_page_id в
     * слот слева) new_parent_divider:new_page_id если пишем в другой слот
     */

    if (i == parent_node_page_header.slots_count)
    {
        /*
         * Запись в формате
         * new_page_id
         * &&
         * добавить divider в слот слева
         */

        // Добавление слота

        size_t slot_data_size = sizeof(uint64_t);
        uint8_t slot_data_buffer[slot_data_size];

        uint64_t be_new_page_id = htonll(new_page_id);
        memcpy(slot_data_buffer, &be_new_page_id, sizeof(be_new_page_id));

        err = write_in_page(&parent_node_page_view, slot_data_buffer,
                            slot_data_size, i);
        if (err != NO_ERR)
            return err;

        // Обновление слота слева

        size_t left_slot_i = i - 1;
        uint64_t left_slot_divider, left_slot_next_page_id;

        err =
            get_inner_slot_data_at(&parent_node_page_view, left_slot_i,
                                   &left_slot_divider, &left_slot_next_page_id);
        if (err != NO_ERR)
            return err;

        left_slot_divider = left_slot_divider;

        size_t left_slot_data_size = sizeof(uint64_t) * 2;
        uint8_t left_slot_data_buffer[left_slot_data_size];

        uint64_t be_left_slot_divider = htonll(left_slot_divider);
        memcpy(left_slot_data_buffer, &be_left_slot_divider,
               sizeof(be_left_slot_divider));

        uint64_t be_left_slot_next_page_id = htonll(left_slot_next_page_id);
        memcpy(left_slot_data_buffer + sizeof(be_left_slot_divider),
               &be_new_page_id, sizeof(be_new_page_id));

        err = write_in_page(&parent_node_page_view, left_slot_data_buffer,
                            left_slot_data_size, left_slot_i);
        if (err != NO_ERR)
            return err;
    }
    else
    {
        /*
         * Запись в формате
         * new_page_divider:new_page_id
         */

        size_t slot_data_size = sizeof(uint64_t) * 2;
        uint8_t slot_data_buffer[slot_data_size];

        uint64_t be_new_parent_divider = htonll(left_slot_divider);
        memcpy(slot_data_buffer, &be_new_parent_divider,
               sizeof(be_new_parent_divider));

        uint64_t be_new_page_id = htonll(new_page_id);
        memcpy(slot_data_buffer + sizeof(be_new_parent_divider),
               &be_new_page_id, sizeof(be_new_page_id));

        err = write_in_page(&parent_node_page_view, slot_data_buffer,
                            slot_data_size, i);
        if (err != NO_ERR)
            return err;
    }

    bool is_page_overflow = index_view->header->max_slots_per_page >=
                            parent_node_page_header.slots_count + 1;

    if (is_page_overflow)
        return process_inner_node_overflow(index_view, &parent_node_page_view);

    err = save_page(index_view, &parent_node_page_view);
    if (err != NO_ERR)
        return err;

    return NO_ERR;
}

Error process_inner_node_overflow(IndexView *index_view, PageView *page_view)
{
}

Error index_search_recursevly(IndexView *index_view, uint64_t search_key,
                              uint64_t from_page_id, uint8_t **out,
                              uint16_t *out_len);

Error index_search(IndexView *index_view, uint64_t search_key, uint8_t **out,
                   uint16_t *out_len)
{
    if (!index_view || !index_view->header || !out || !out_len)
        return ERR_BAD_ARG;

    Error err = NO_ERR;
    PageView page_view;
    err = read_page(index_view, index_view->header->root_page_id, &page_view);
    if (err != NO_ERR)
        return err;

    PageHeader root_page_header;
    deserialize_page_header(&root_page_header, page_view.base);

    switch (root_page_header.node_type)
    {
    case NODE_LEAF:
        return leaf_page_search(&page_view, search_key, out, out_len);
    case NODE_INNER: {
        uint64_t next_page_id;
        err = inner_page_search(&page_view, search_key, &next_page_id);
        if (err != NO_ERR)
            return err;

        return index_search_recursevly(index_view, search_key, next_page_id,
                                       out, out_len);
    }
    default:
        return PAGE_ERR_UNEXPECTED_NODE_TYPE;
    }
}

Error index_search_recursevly(IndexView *index_view, uint64_t search_key,
                              uint64_t from_page_id, uint8_t **out,
                              uint16_t *out_len)
{
    if (index_view == NULL || out == NULL || out_len == NULL)
        return ERR_BAD_ARG;

    PageView page_view;
    Error err = NO_ERR;

    err = read_page(index_view, from_page_id, &page_view);
    if (err != NO_ERR)
        return err;

    PageHeader root_page_header;
    deserialize_page_header(&root_page_header, page_view.base);

    switch (root_page_header.node_type)
    {
    case NODE_LEAF:
        return leaf_page_search(&page_view, search_key, out, out_len);
    case NODE_INNER: {
        uint64_t next_page_id;
        err = inner_page_search(&page_view, search_key, &next_page_id);
        if (err != NO_ERR)
            return err;

        return index_search_recursevly(index_view, search_key, next_page_id,
                                       out, out_len);
    }
    default:
        return PAGE_ERR_UNEXPECTED_NODE_TYPE;
    }
}
