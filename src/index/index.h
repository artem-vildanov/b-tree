#pragma once
#include "../pkg/arena/arena.h"
#include "../pkg/errors/errors.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// sizes
enum
{
    PAGE_SIZE = 4096,
    PAGE_HEADER_SIZE = 128,
    PAGE_SLOT_SIZE = 5,
    INDEX_HEADER_SIZE = 128,
};

// node types
enum
{
    NODE_INNER = 0,
    NODE_LEAF,
    // NODE_META,
};

// slot statuses
enum
{
    SLOT_ACTIVE = 0,
    SLOT_DELETED,
};

#pragma pack(push, 1)
typedef struct
{
    uint8_t node_type;
    uint64_t page_id;
    uint16_t slots_count;
    uint16_t free_start;
    uint16_t dir_start;
    uint64_t parent_page_id;
    uint8_t reserved[105];
} PageHeader;
#pragma pack(pop)
_Static_assert(sizeof(PageHeader) == PAGE_HEADER_SIZE,
               "Page header must be 128 bytes");

#pragma pack(push, 1)
typedef struct
{
    uint16_t offset;
    uint16_t size;
    uint8_t state;
} PageSlot;
#pragma pack(pop)
_Static_assert(sizeof(PageSlot) == PAGE_SLOT_SIZE, "Page slot must be 5 bytes");

// todo: optimize: cache PageHeader: add field and getter
typedef struct
{
    arena_t *arena;
    uint8_t *base;
    size_t page_size;
} PageView;

#pragma pack(push, 1)
typedef struct
{
    uint32_t page_size;
    uint64_t pages_count;
    uint64_t root_page_id;
    uint16_t max_slots_per_page;
    uint8_t reserved[106];
} IndexHeader;
#pragma pack(pop)
_Static_assert(sizeof(IndexHeader) == INDEX_HEADER_SIZE,
               "Index header slot must be 5 bytes");

typedef struct
{
    uint32_t page_size;
    uint16_t max_slots_per_page;
    char *file_path;
} IndexConstructor;

typedef struct
{
    FILE *file;
    IndexHeader *header;
} IndexView;

// page
error_t new_empty_page(arena_t *arena, size_t page_size, uint64_t page_id,
                       uint64_t parent_page_id, uint8_t node_type,
                       PageView *out_view);
error_t get_slot_at(const PageView *view, size_t i, PageSlot *slot);
uint8_t *get_data_by_slot(const PageView *view, const PageSlot *slot);
error_t get_leaf_slot_data_at(PageView *page_view, size_t i,
                              uint64_t *out_data_key, uint8_t **out_slot_data,
                              uint16_t *out_slot_data_len);

error_t write_in_page(PageView *view, const uint8_t *input, size_t input_size,
                      size_t target_index);
error_t mark_slot_deleted(PageView *view, size_t slot_index);
error_t inner_page_search(PageView *page_view, uint64_t search_key,
                          uint64_t *out_next_page_id);
error_t leaf_page_search(PageView *page_view, uint64_t search_key,
                         uint8_t **out, uint16_t *out_len);
error_t read_page(const IndexView *index_view, uint64_t position,
                  PageView *buf);
error_t save_page(const IndexView *index_view, const PageView *page);
error_t get_leaf_slot_data_at(PageView *page_view, size_t i,
                              uint64_t *out_data_key, uint8_t **out_slot_data,
                              uint16_t *out_slot_data_len);
error_t get_inner_slot_data_at(PageView *page_view, size_t i,
                               uint64_t *out_divider,
                               uint64_t *out_next_page_id);

// index
error_t init_new_index_view(IndexConstructor *params, arena_t *arena,
                            IndexView *out_index_view);
error_t load_index_view(IndexView *index_view, char *file_path);
error_t index_search(IndexView *index_view, uint64_t search_key, uint8_t **out,
                     uint16_t *out_len);
error_t index_insert(IndexView *index_view, uint64_t insert_key,
                     uint8_t *insert_data, size_t insert_data_len);
void free_index_view(IndexView *index_view);

// serialization
void serialize_page_header(PageHeader *header, uint8_t *buffer);
void deserialize_page_header(PageHeader *header, uint8_t *buffer);
void serialize_page_slot(PageSlot *slot, uint8_t *buffer);
void deserialize_page_slot(PageSlot *slot, uint8_t *buffer);
void serialize_index_header(IndexHeader *header, uint8_t *buffer);
void deserialize_index_header(IndexHeader *header, uint8_t *buffer);
