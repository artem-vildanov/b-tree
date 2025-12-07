#include "index.h"
#include <stdint.h>
#include <sys/_endian.h>

void serialize_page_header(PageHeader *header, uint8_t *buffer)
{
    if (header == NULL || buffer == NULL)
        return;

    size_t offset = 0;

    // uint8_t не нуждается в преобразовании
    memcpy(buffer + offset, &header->node_type, sizeof(header->node_type));
    offset += sizeof(header->node_type);

    uint64_t be_page_id = htonll(header->page_id);
    memcpy(buffer + offset, &be_page_id, sizeof(be_page_id));
    offset += sizeof(be_page_id);

    uint16_t be_slots_count = htons(header->slots_count);
    memcpy(buffer + offset, &be_slots_count, sizeof(be_slots_count));
    offset += sizeof(be_slots_count);

    uint16_t be_free_start = htons(header->free_start);
    memcpy(buffer + offset, &be_free_start, sizeof(be_free_start));
    offset += sizeof(be_free_start);

    uint16_t be_dir_start = htons(header->dir_start);
    memcpy(buffer + offset, &be_dir_start, sizeof(be_dir_start));
    offset += sizeof(be_dir_start);

    uint64_t be_parent_page_id;
    memcpy(&be_parent_page_id, buffer + offset, sizeof(be_parent_page_id));
    header->parent_page_id = htonll(be_parent_page_id);
    offset += sizeof(be_parent_page_id);

    memcpy(buffer + offset, &header->reserved, sizeof(header->reserved));
}

void deserialize_page_header(PageHeader *header, uint8_t *buffer)
{
    if (!header || !buffer)
        return;

    size_t offset = 0;

    header->node_type = buffer[offset];
    offset += sizeof(header->node_type);

    uint64_t be_page_id;
    memcpy(&be_page_id, buffer + offset, sizeof(be_page_id));
    header->page_id = ntohll(be_page_id);
    offset += sizeof(be_page_id);

    uint16_t be_slots_count;
    memcpy(&be_slots_count, buffer + offset, sizeof(be_slots_count));
    header->slots_count = ntohs(be_slots_count);
    offset += sizeof(be_slots_count);

    uint16_t be_free_start;
    memcpy(&be_free_start, buffer + offset, sizeof(be_free_start));
    header->free_start = ntohs(be_free_start);
    offset += sizeof(be_free_start);

    uint16_t be_dir_start;
    memcpy(&be_dir_start, buffer + offset, sizeof(be_dir_start));
    header->dir_start = ntohs(be_dir_start);
    offset += sizeof(be_dir_start);

    uint64_t be_parent_page_id;
    memcpy(&be_parent_page_id, buffer + offset, sizeof(be_parent_page_id));
    header->parent_page_id = ntohll(be_parent_page_id);
    offset += sizeof(be_parent_page_id);

    memcpy(header->reserved, buffer + offset, sizeof(header->reserved));
}

void serialize_page_slot(PageSlot *slot, uint8_t *buffer)
{
    size_t offset = 0;

    uint16_t be_offset = htons(slot->offset);
    memcpy(buffer, &be_offset, sizeof(be_offset));
    offset += sizeof(be_offset);

    uint16_t be_size = htons(slot->size);
    memcpy(buffer + offset, &be_size, sizeof(be_size));
    offset += sizeof(be_size);

    memcpy(buffer + offset, &slot->state, sizeof(slot->state)); // uint8_t не нуждается в преобразовании
}

void deserialize_page_slot(PageSlot *slot, uint8_t *buffer)
{
    if (!slot || !buffer)
        return;

    size_t offset = 0;

    uint16_t be_offset;
    memcpy(&be_offset, buffer + offset, sizeof(be_offset));
    slot->offset = ntohs(be_offset);
    offset += sizeof(be_offset);

    uint16_t be_size;
    memcpy(&be_size, buffer + offset, sizeof(be_size));
    slot->size = ntohs(be_size);
    offset += sizeof(be_size);

    slot->state = buffer[offset];
}

void serialize_index_header(IndexHeader *header, uint8_t *buffer)
{
    if (header == NULL || buffer == NULL)
        return;

    size_t offset = 0;

    uint32_t be_page_size = htonl(header->page_size);
    memcpy(buffer + offset, &be_page_size, sizeof(be_page_size));
    offset += sizeof(be_page_size);

    uint64_t be_pages_count = htonll(header->pages_count);
    memcpy(buffer + offset, &be_pages_count, sizeof(be_pages_count));
    offset += sizeof(be_pages_count);

    uint64_t be_root_page_id = htonll(header->root_page_id);
    memcpy(buffer + offset, &be_root_page_id, sizeof(be_root_page_id));
    offset += sizeof(be_root_page_id);

    uint16_t be_max_slots_per_page = htons(header->max_slots_per_page);
    memcpy(buffer + offset, &be_max_slots_per_page, sizeof(be_max_slots_per_page));
    offset += sizeof(be_max_slots_per_page);
}

void deserialize_index_header(IndexHeader *header, uint8_t *buffer)
{
    if (header == NULL || buffer == NULL)
        return;

    size_t offset = 0;

    uint32_t be_page_size;
    memcpy(&be_page_size, buffer + offset, sizeof(be_page_size));
    header->page_size = ntohl(be_page_size);
    offset += sizeof(be_page_size);

    uint64_t be_pages_count;
    memcpy(buffer + offset, &be_pages_count, sizeof(be_pages_count));
    header->pages_count = ntohll(be_pages_count);
    offset += sizeof(be_pages_count);

    uint64_t be_root_page_id;
    memcpy(buffer + offset, &be_root_page_id, sizeof(be_root_page_id));
    header->root_page_id = ntohll(be_root_page_id);
    offset += sizeof(be_root_page_id);

    uint16_t be_max_slots_per_page;
    memcpy(buffer + offset, &be_max_slots_per_page, sizeof(be_max_slots_per_page));
    header->max_slots_per_page = ntohs(be_max_slots_per_page);
    offset += sizeof(be_max_slots_per_page);
}

