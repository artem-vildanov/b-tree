#include "../arena/arena.h"
#include "../errors/errors.h"
#include <stdlib.h>
#include <string.h>

#define DECLARE_SLICE(type)                                                    \
    typedef struct                                                             \
    {                                                                          \
        size_t capacity;                                                       \
        size_t len;                                                            \
        uint8_t *ptr;                                                          \
    } type##_slice_t;                                                          \
                                                                               \
    static inline error_t new_##type##_slice(                                  \
        size_t length, size_t cap, arena_t *arena, type##_slice_t *out)        \
    {                                                                          \
        if (length > cap)                                                      \
            cap = length;                                                      \
                                                                               \
        uint8_t *ptr;                                                          \
        error_t err = arena_alloc(arena, cap * sizeof(type), &ptr);            \
        if (is_err(err))                                                       \
            return WRAP_ERROR(err);                                            \
                                                                               \
        out->ptr = ptr;                                                        \
        out->capacity = cap;                                                   \
        out->len = length;                                                     \
                                                                               \
        return SUCCESS();                                                      \
    }                                                                          \
                                                                               \
    static inline error_t get_##type##_slice_el(type##_slice_t slice,          \
                                                size_t i, type *out_el)        \
    {                                                                          \
        if (slice.len - 1 < i)                                                 \
            return NEW_ERROR("get slice el: index is more than slice.len - 1", \
                             SLICE_OUT_OF_BOUNDS);                             \
        if (!slice.ptr)                                                        \
            return NEW_ERROR("get slice el: use of uninitialized slice",       \
                             SLICE_UNINITIALIZED);                             \
        memcpy(out_el, slice.ptr + i * sizeof(type), sizeof(type));            \
        return SUCCESS();                                                      \
    }                                                                          \
                                                                               \
    static inline error_t set_##type##_slice_el(type##_slice_t slice,          \
                                                size_t i, type el)             \
    {                                                                          \
        if (slice.len - 1 < i)                                                 \
            return NEW_ERROR("set slice el: index is more than slice.len - 1", \
                             SLICE_OUT_OF_BOUNDS);                             \
        if (!slice.ptr)                                                        \
            return NEW_ERROR("set slice el: use of uninitialized slice",       \
                             SLICE_UNINITIALIZED);                             \
        memcpy(slice.ptr + i * sizeof(type), &el, sizeof(type));               \
        return SUCCESS();                                                      \
    }                                                                          \
                                                                               \
    static inline error_t append_el_##type##_slice(                            \
        arena_t *arena, type##_slice_t *slice, type el)                        \
    {                                                                          \
        if (!arena || !slice)                                                  \
            return NEW_ERROR("bad args", ERR_BAD_ARG);                         \
                                                                               \
        type##_slice_t new_slice = *slice;                                     \
                                                                               \
        if (slice->len + 1 > slice->capacity)                                  \
        {                                                                      \
            size_t new_cap = slice->capacity * 2;                              \
                                                                               \
            uint8_t *new_buff;                                                 \
            error_t err = arena_alloc(arena, new_cap, &new_buff);              \
            if (is_err(err))                                                   \
                return WRAP_ERROR(err);                                        \
                                                                               \
            memcpy(new_buff, slice->ptr, slice->capacity * sizeof(type));      \
            new_slice.ptr = new_buff;                                          \
            new_slice.capacity = new_cap;                                      \
        }                                                                      \
                                                                               \
        memcpy(new_slice.ptr + new_slice.len * sizeof(type), &el,              \
               sizeof(type));                                                  \
                                                                               \
        slice->len = new_slice.len;                                            \
        slice->capacity = new_slice.capacity;                                  \
        slice->ptr = new_slice.ptr;                                            \
                                                                               \
        return SUCCESS();                                                      \
    }                                                                          \
                                                                               \
    // static inline type##_slice_t append_slice_##type##_slice( \
    //     type##_slice_t dst, type##_slice_t src) \
    // { \
    //     return (type##_slice_t){}; \
    // }

typedef char *char_ptr;

DECLARE_SLICE(uint8_t);
DECLARE_SLICE(char_ptr);
DECLARE_SLICE(error_trace_t);
