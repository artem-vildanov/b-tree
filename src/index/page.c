#include "index.h"
#include <stdio.h>

error_t new_empty_page(arena_t *arena, size_t page_size, uint64_t page_id,
                       uint64_t parent_page_id, uint8_t node_type,
                       PageView *out_view)
{
    if (!out_view)
        return NEW_ERROR("out_view not provided", ERR_BAD_ARG);

    if (page_size > UINT16_MAX)
        return NEW_ERROR("page size too big", PAGE_ERR_SIZE_TOO_BIG);

    if (page_size < PAGE_HEADER_SIZE * 2)
        return NEW_ERROR("page size too small", PAGE_ERR_SIZE_TOO_SMALL);

    /* uint8_t *base = (uint8_t *)arena_alloc(arena, page_size); */
    /* if (!base) */
    /*     return NEW_ERROR(arena, "failed to alloc mem for page", ERR_OOM); */

    uint8_t *base;
    error_t err = arena_alloc(arena, page_size, &base);
    if (is_err(err))
        return WRAP_ERROR(err);

    memset(base, 0, page_size);

    PageHeader header = {
        .node_type = node_type,
        .page_id = page_id,
        .slots_count = 0,
        .free_start = (uint16_t)PAGE_HEADER_SIZE,
        .dir_start = (uint16_t)page_size,
        .parent_page_id = parent_page_id,
    };

    serialize_page_header(&header, base);

    out_view->base = base;
    out_view->page_size = page_size;

    return SUCCESS();
}

uint8_t *get_slot_ptr_at(const PageView *view, size_t i)
{
    size_t offset = view->page_size - (i + 1) * PAGE_SLOT_SIZE;
    return view->base + offset;
}

error_t get_slot_at(const PageView *view, size_t i, PageSlot *slot)
{
    if (!view)
        return NEW_ERROR(arena, message, code)

            PageHeader header;
    deserialize_page_header(&header, view->base);

    // attempt to get non existing slot
    if (i > header.slots_count - 1)
        return PAGE_ERR_BAD_SLOT_INDEX;

    uint8_t *slot_ptr = get_slot_ptr_at(view, i);
    deserialize_page_slot(slot, slot_ptr);

    return NO_ERR;
}

uint8_t *get_data_by_slot(const PageView *view, const PageSlot *slot)
{
    return view->base + slot->offset;
}

/*
 * запись в страницу на N слот
 * если слот уже занят, то его значение смещаем вправо,
 * на его место кладем новое значение
 */
Error write_in_page(PageView *view, const uint8_t *input, size_t input_size,
                    size_t target_index)
{
    if (input_size == 0)
        return NO_ERR;

    if (input_size > UINT16_MAX)
        return PAGE_ERR_SIZE_TOO_BIG;

    PageHeader header;
    deserialize_page_header(&header, view->base);

    size_t free_space = (size_t)header.dir_start - (size_t)header.free_start;
    if (free_space < (input_size + (size_t)PAGE_SLOT_SIZE))
        return PAGE_ERR_NOT_ENOUGH_SPACE;

    if (target_index > (size_t)header.slots_count)
        return PAGE_ERR_BAD_SLOT_INDEX;

    if (header.slots_count == 0 && target_index != 0)
        return PAGE_ERR_BAD_SLOT_INDEX;

    uint16_t moved_slots_count = header.slots_count - (uint16_t)target_index;

    if (moved_slots_count != 0)
    {
        // определяем текущий крайний левый указатель
        // и адрес на который переместим текущий крайний левый указатель
        uint8_t *old_left_slot_ptr =
            get_slot_ptr_at(view, header.slots_count - 1);
        uint8_t *new_left_slot_ptr = get_slot_ptr_at(view, header.slots_count);
        memmove(new_left_slot_ptr, old_left_slot_ptr,
                moved_slots_count * PAGE_SLOT_SIZE);
    }

    PageSlot new_slot = {
        .offset = header.free_start,
        .size = (uint16_t)input_size,
        .state = (uint8_t)SLOT_ACTIVE,
    };

    uint8_t *new_slot_ptr = get_slot_ptr_at(view, target_index);
    uint8_t *new_data_ptr = view->base + header.free_start;

    serialize_page_slot(&new_slot, new_slot_ptr);
    memcpy(new_data_ptr, input, input_size);

    header.dir_start -= PAGE_SLOT_SIZE;
    header.free_start += input_size;
    header.slots_count++;

    serialize_page_header(&header, view->base);

    return NO_ERR;
}

Error mark_slot_deleted(PageView *view, size_t slot_index)
{
    Error err = NO_ERR;

    PageSlot slot;
    err = get_slot_at(view, slot_index, &slot);
    if (err != NO_ERR)
        return err;

    slot.state = SLOT_DELETED;
    serialize_page_slot(&slot, get_slot_ptr_at(view, slot_index));

    return err;
}

// todo: optimize by binary search
Error leaf_page_search(PageView *page_view, uint64_t search_key, uint8_t **out,
                       uint16_t *out_len)
{
    PageHeader page_header;
    Error err = NO_ERR;
    deserialize_page_header(&page_header, page_view->base);

    for (size_t i = 0; i < page_header.slots_count; i++)
    {
        uint64_t found_key;
        err = get_leaf_slot_data_at(page_view, i, &found_key, out, out_len);
        if (err != NO_ERR)
            return err;

        if (found_key == search_key)
            return NO_ERR;
    }

    return PAGE_ERR_EL_NOT_FOUND;
}

/*
 * Структура leaf slot data:
 * key:value
 *
 * key -> be uint64_t
 * value -> bytes
 */
Error get_leaf_slot_data_at(PageView *page_view, size_t i,
                            uint64_t *out_data_key, uint8_t **out_slot_data,
                            uint16_t *out_slot_data_len)
{
    if (!page_view || !out_data_key || !out_slot_data || !out_slot_data_len)
        return ERR_BAD_ARG;

    PageSlot slot;
    Error err = get_slot_at(page_view, i, &slot);
    if (err != NO_ERR)
        return err;

    uint8_t *slot_data = get_data_by_slot(page_view, &slot);

    // key -> value (uint64_t -> bytes)

    if (slot.size < sizeof(uint64_t))
        return PAGE_ERR_INVALID_PAGE_SLOT;

    uint64_t be_key;
    memcpy(&be_key, slot_data, sizeof(be_key));

    *out_data_key = ntohll(be_key);
    *out_slot_data = slot_data + sizeof(be_key);
    *out_slot_data_len = slot.size - sizeof(be_key);

    return NO_ERR;
}

// todo: optimize by binary search
Error inner_page_search(PageView *page_view, uint64_t search_key,
                        uint64_t *out_next_page_id)
{
    if (page_view == NULL || out_next_page_id == NULL)
        return ERR_BAD_ARG;

    Error err;
    PageHeader page_header;
    deserialize_page_header(&page_header, page_view->base);

    for (size_t i = 0; i < page_header.slots_count; i++)
    {
        uint64_t found_divider;
        err = get_inner_slot_data_at(page_view, i, &found_divider,
                                     out_next_page_id);
        if (err != NO_ERR)
            return err;

        if (search_key < found_divider)
            return NO_ERR;
    }

    // искомым промежутком является крайний правый
    return NO_ERR;
}

/*
 * Структура inner slot data:
 * divider:next_page_id (если слот не самый правый)
 * next_page_id (если слот самый правый)
 *
 * divider -> be uint64_t
 * next_page_id -> be uint64_t
 */
Error get_inner_slot_data_at(PageView *page_view, size_t i,
                             uint64_t *out_divider, uint64_t *out_next_page_id)
{
    PageHeader page_header;
    deserialize_page_header(&page_header, page_view->base);

    PageSlot slot;
    Error err = get_slot_at(page_view, i, &slot);
    if (err != NO_ERR)
        return err;

    uint8_t *slot_data = get_data_by_slot(page_view, &slot);

    // разделитель -> page_id (uint64_t -> uint64_t)
    // ...
    // page_id (крайний правый в узле)

    switch (slot.size)
    {
    case sizeof(uint64_t) * 2: {
        // разделитель -> page_id

        if (i + 1 == page_header.slots_count)
            return PAGE_ERR_INVALID_PAGE_SLOT;

        size_t offset = 0;
        uint64_t found_divider;
        uint64_t found_next_page_id;

        uint64_t be_divider;
        memcpy(&be_divider, slot_data + offset, sizeof(be_divider));
        offset += sizeof(be_divider);
        *out_divider = ntohll(be_divider);

        uint64_t be_next_page_id;
        memcpy(&be_next_page_id, slot_data + offset, sizeof(be_next_page_id));
        *out_next_page_id = ntohll(be_next_page_id);

        return NO_ERR;
    }
    case sizeof(uint64_t): {
        if (i + 1 != page_header.slots_count)
            return PAGE_ERR_INVALID_PAGE_SLOT;

        uint64_t be_next_page_id;
        memcpy(&be_next_page_id, slot_data, sizeof(be_next_page_id));
        *out_next_page_id = ntohll(be_next_page_id);

        return NO_ERR;
    }
    default:
        return PAGE_ERR_INVALID_PAGE_SLOT;
    }
}
