#include "../src/index/index.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// test new_empty_page
void test_new_empty_page();

// test write_in_page
void test_write_in_page_index_between_existing();
void test_write_in_page_not_enough_space();
void test_write_in_page_bad_slot_index();

// test get_slot_at
void test_get_slot_at_deleted_slot_index();

void test_index();

// utils
char *get_str_from_ptr(uint8_t *ptr, size_t len);
char *create_random_string(size_t length);

int main()
{
    // test new_empty_page
    test_new_empty_page();

    // test write_in_page
    test_write_in_page_index_between_existing();
    test_write_in_page_not_enough_space();
    test_write_in_page_bad_slot_index();

    // test get_slot_at
    test_get_slot_at_deleted_slot_index();

    // test read_slot
}

void test_new_empty_page()
{
    size_t page_size = PAGE_SIZE;
    uint8_t page_id = 10;
    uint8_t node_type = NODE_INNER;
    Error err = NO_ERR;

    PageView *view = malloc(page_size);
    err = new_empty_page(page_size, page_id, node_type, view);
    assert(err == NO_ERR);
    assert(view->page_size == page_size);

    PageHeader header;
    deserialize_page_header(&header, view->base);

    assert(header.page_id == page_id);
    assert(header.slots_count == 0);
    assert(header.node_type == node_type);
    assert(header.free_start == PAGE_HEADER_SIZE);
    assert(header.dir_start == page_size);

    free_page(view);
}

void test_write_in_page_index_between_existing()
{
    size_t page_size = PAGE_HEADER_SIZE * 3;
    uint8_t page_id = 10;
    uint8_t node_type = NODE_INNER;
    Error err = NO_ERR;

    PageView *view = malloc(PAGE_SIZE);
    err = new_empty_page(page_size, page_id, node_type, view);
    assert(err == NO_ERR);

    char *input_str_1 = create_random_string(8);
    char *input_str_2 = create_random_string(10);
    char *input_str_3 = create_random_string(7);

    err = write_in_page(view, (uint8_t *)input_str_2, strlen(input_str_2), 0);
    assert(err == NO_ERR);
    err = write_in_page(view, (uint8_t *)input_str_3, strlen(input_str_3), 1);
    assert(err == NO_ERR);
    // вставка смещает два помещенных элемента
    err = write_in_page(view, (uint8_t *)input_str_1, strlen(input_str_1), 0);
    assert(err == NO_ERR);

    PageSlot slot_1;
    err = get_slot_at(view, 0, &slot_1);
    assert(err == NO_ERR);
    PageSlot slot_2;
    err = get_slot_at(view, 1, &slot_2);
    assert(err == NO_ERR);
    PageSlot slot_3;
    err = get_slot_at(view, 2, &slot_3);
    assert(err == NO_ERR);

    uint8_t *data_ptr_1 = get_data_by_slot(view, &slot_1);
    uint8_t *data_ptr_2 = get_data_by_slot(view, &slot_2);
    uint8_t *data_ptr_3 = get_data_by_slot(view, &slot_3);

    char *data_str_1 = get_str_from_ptr(data_ptr_1, slot_1.size);
    char *data_str_2 = get_str_from_ptr(data_ptr_2, slot_2.size);
    char *data_str_3 = get_str_from_ptr(data_ptr_3, slot_3.size);

    assert(strcmp(data_str_1, input_str_1) == 0);
    assert(strcmp(data_str_2, input_str_2) == 0);
    assert(strcmp(data_str_3, input_str_3) == 0);

    free(data_str_1);
    free(data_str_2);
    free(data_str_3);
    free(input_str_1);
    free(input_str_2);
    free(input_str_3);
    free_page(view);
}

void test_write_in_page_not_enough_space()
{
    size_t page_size = PAGE_HEADER_SIZE * 3;
    uint8_t page_id = 10;
    uint8_t node_type = NODE_INNER;
    Error err = NO_ERR;

    PageView *view = malloc(PAGE_SIZE);
    err = new_empty_page(page_size, page_id, node_type, view);
    assert(err == NO_ERR);

    size_t input_str_1_size = PAGE_HEADER_SIZE - PAGE_SLOT_SIZE;
    size_t input_str_2_size = PAGE_HEADER_SIZE - PAGE_SLOT_SIZE;
    size_t input_str_3_size = PAGE_HEADER_SIZE;

    char *input_str_1 = create_random_string(input_str_1_size - 1);
    char *input_str_2 = create_random_string(input_str_2_size - 1);
    char *input_str_3 = create_random_string(input_str_3_size - 1);

    err = write_in_page(view, (uint8_t *)input_str_1, input_str_1_size, 0);
    assert(err == NO_ERR);
    PageSlot slot_1;
    err = get_slot_at(view, 0, &slot_1);
    assert(err == NO_ERR);

    err = write_in_page(view, (uint8_t *)input_str_2, input_str_2_size, 1);
    assert(err == NO_ERR);
    PageSlot slot_2;
    err = get_slot_at(view, 1, &slot_2);
    assert(err == NO_ERR);

    err = write_in_page(view, (uint8_t *)input_str_3, input_str_3_size, 2);
    assert(err == PAGE_ERR_NOT_ENOUGH_SPACE);

    uint8_t *data_ptr_1 = get_data_by_slot(view, &slot_1);
    uint8_t *data_ptr_2 = get_data_by_slot(view, &slot_2);

    char *data_str_1 = get_str_from_ptr(data_ptr_1, slot_1.size);
    char *data_str_2 = get_str_from_ptr(data_ptr_2, slot_2.size);

    assert(strcmp(data_str_1, input_str_1) == 0);
    assert(strcmp(data_str_2, input_str_2) == 0);

    free(data_str_1);
    free(data_str_2);
    free(input_str_1);
    free(input_str_2);
    free(input_str_3);
    free_page(view);
}

void test_write_in_page_bad_slot_index()
{
    size_t page_size = PAGE_HEADER_SIZE * 3;
    uint8_t page_id = 10;
    uint8_t node_type = NODE_INNER;
    Error err = NO_ERR;

    PageView *view = malloc(PAGE_SIZE);
    err = new_empty_page(page_size, page_id, node_type, view);
    assert(err == NO_ERR);

    size_t input_str_1_size = 10;
    char *input_str_1 = create_random_string(input_str_1_size - 1);

    err = write_in_page(view, (uint8_t *)input_str_1, input_str_1_size, 1);
    assert(err == PAGE_ERR_BAD_SLOT_INDEX);

    err = write_in_page(view, (uint8_t *)input_str_1, input_str_1_size, 0);
    assert(err == NO_ERR);

    err = write_in_page(view, (uint8_t *)input_str_1, input_str_1_size, 2);
    assert(err == PAGE_ERR_BAD_SLOT_INDEX);

    free_page(view);
    free(input_str_1);
}

void test_get_slot_at_active_slot_index()
{
    size_t page_size = PAGE_HEADER_SIZE * 3;
    uint8_t page_id = 10;
    uint8_t node_type = NODE_INNER;
    Error err = NO_ERR;

    PageView *view = malloc(PAGE_SIZE);
    err = new_empty_page(page_size, page_id, node_type, view);
    assert(err == NO_ERR);

    size_t input_str_1_size = 10;
    char *input_str_1 = create_random_string(input_str_1_size - 1);
    size_t input_str_2_size = 21;
    char *input_str_2 = create_random_string(input_str_2_size - 1);

    err = write_in_page(view, (uint8_t *)input_str_1, input_str_1_size, 0);
    assert(err == NO_ERR);
    err = write_in_page(view, (uint8_t *)input_str_2, input_str_2_size, 1);
    assert(err == NO_ERR);

    PageSlot slot_1;
    err = get_slot_at(view, 0, &slot_1);
    assert(err == NO_ERR);
    assert(slot_1.size == input_str_1_size);
    assert(slot_1.state == SLOT_ACTIVE);
    assert(slot_1.offset == PAGE_HEADER_SIZE);

    PageSlot slot_2;
    err = get_slot_at(view, 1, &slot_2);
    assert(err == NO_ERR);
    assert(slot_2.size == input_str_2_size);
    assert(slot_2.state == SLOT_ACTIVE);
    assert(slot_2.offset == PAGE_HEADER_SIZE + input_str_1_size);

    free_page(view);
    free(input_str_1);
    free(input_str_2);
}

void test_get_slot_at_deleted_slot_index()
{
    size_t page_size = PAGE_HEADER_SIZE * 3;
    uint8_t page_id = 10;
    uint8_t node_type = NODE_INNER;
    Error err = NO_ERR;

    PageView *view = malloc(PAGE_SIZE);
    err = new_empty_page(page_size, page_id, node_type, view);
    assert(err == NO_ERR);

    size_t input_str_1_size = 5;
    char *input_str_1 = create_random_string(input_str_1_size - 1);
    size_t input_str_2_size = 8;
    char *input_str_2 = create_random_string(input_str_2_size - 1);
    size_t input_str_3_size = 4;
    char *input_str_3 = create_random_string(input_str_3_size - 1);
    size_t input_str_4_size = 9;
    char *input_str_4 = create_random_string(input_str_4_size - 1);
    size_t input_str_5_size = 3;
    char *input_str_5 = create_random_string(input_str_5_size - 1);

    err = write_in_page(view, (uint8_t *)input_str_1, input_str_1_size, 0);
    assert(err == NO_ERR);
    err = write_in_page(view, (uint8_t *)input_str_2, input_str_2_size, 1);
    assert(err == NO_ERR);
    err = write_in_page(view, (uint8_t *)input_str_3, input_str_3_size, 2);
    assert(err == NO_ERR);
    err = write_in_page(view, (uint8_t *)input_str_4, input_str_4_size, 3);
    assert(err == NO_ERR);
    err = write_in_page(view, (uint8_t *)input_str_5, input_str_5_size, 4);
    assert(err == NO_ERR);

    {
        size_t offset = 0;

        PageSlot slot_1;
        err = get_slot_at(view, 0, &slot_1);
        assert(err == NO_ERR);
        assert(slot_1.size == input_str_1_size);
        assert(slot_1.state == SLOT_ACTIVE);
        assert(slot_1.offset == PAGE_HEADER_SIZE);

        offset += input_str_1_size;

        PageSlot slot_2;
        err = get_slot_at(view, 1, &slot_2);
        assert(err == NO_ERR);
        assert(slot_2.size == input_str_2_size);
        assert(slot_2.state == SLOT_ACTIVE);
        assert(slot_2.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_2_size;

        PageSlot slot_3;
        err = get_slot_at(view, 2, &slot_3);
        assert(err == NO_ERR);
        assert(slot_3.size == input_str_3_size);
        assert(slot_3.state == SLOT_ACTIVE);
        assert(slot_3.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_3_size;

        PageSlot slot_4;
        err = get_slot_at(view, 3, &slot_4);
        assert(err == NO_ERR);
        assert(slot_4.size == input_str_4_size);
        assert(slot_4.state == SLOT_ACTIVE);
        assert(slot_4.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_4_size;

        PageSlot slot_5;
        err = get_slot_at(view, 4, &slot_5);
        assert(err == NO_ERR);
        assert(slot_5.size == input_str_5_size);
        assert(slot_5.state == SLOT_ACTIVE);
        assert(slot_5.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_5_size;
    }

    err = mark_slot_deleted(view, 1);
    assert(err == NO_ERR);
    err = mark_slot_deleted(view, 3);
    assert(err == NO_ERR);

    {
        size_t offset = 0;

        PageSlot slot_1;
        err = get_slot_at(view, 0, &slot_1);
        assert(err == NO_ERR);
        assert(slot_1.size == input_str_1_size);
        assert(slot_1.state == SLOT_ACTIVE);
        assert(slot_1.offset == PAGE_HEADER_SIZE);

        offset += input_str_1_size;

        PageSlot slot_2;
        err = get_slot_at(view, 1, &slot_2);
        assert(err == NO_ERR);
        assert(slot_2.size == input_str_2_size);
        assert(slot_2.state == SLOT_DELETED);
        assert(slot_2.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_2_size;

        PageSlot slot_3;
        err = get_slot_at(view, 2, &slot_3);
        assert(err == NO_ERR);
        assert(slot_3.size == input_str_3_size);
        assert(slot_3.state == SLOT_ACTIVE);
        assert(slot_3.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_3_size;

        PageSlot slot_4;
        err = get_slot_at(view, 3, &slot_4);
        assert(err == NO_ERR);
        assert(slot_4.size == input_str_4_size);
        assert(slot_4.state == SLOT_DELETED);
        assert(slot_4.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_4_size;

        PageSlot slot_5;
        err = get_slot_at(view, 4, &slot_5);
        assert(err == NO_ERR);
        assert(slot_5.size == input_str_5_size);
        assert(slot_5.state == SLOT_ACTIVE);
        assert(slot_5.offset == PAGE_HEADER_SIZE + offset);

        offset += input_str_5_size;
    }

    free_page(view);
    free(input_str_1);
    free(input_str_2);
}

void test_index()
{
    Error err = NO_ERR;
    IndexView index_view;

    err = init_index_view(&index_view, "../data.dat");
    assert(err != NO_ERR);
    assert(index_view.header != NULL);
    assert(index_view.file != NULL);
    // todo дописать
}

char *get_str_from_ptr(uint8_t *ptr, size_t len)
{
    char *str = malloc(len + 1);
    memcpy(str, ptr, len);
    str[len] = '\0';
    return str;
}

char *create_random_string(size_t length)
{
    if (length == 0)
        return NULL;

    char *str = malloc(length + 1);
    if (str == NULL)
        return NULL;

    static int initialized = 0;
    if (!initialized)
    {
        srand(time(NULL));
        initialized = 1;
    }

    for (size_t i = 0; i < length; i++)
    {
        str[i] = 32 + rand() % 95; // ASCII 32-126
    }
    str[length] = '\0';

    return str;
}
