#include "../errors/errors.h"
#include <stddef.h>
#include <stdlib.h>

typedef struct arena_t arena_t;

error_t arena_create(size_t size, arena_t **out);
error_t arena_alloc(arena_t *arena, size_t size, uint8_t **out);
error_t arena_free(arena_t *arena);

// #define ARENA_ALLOC_SLICE(type, length, cap) \
//     ((type##_slice_t){ \
//         .capacity = ((length) > (cap)) ? (length) : (cap), \
//         .len = (length), \
//         .element_size = sizeof(type), \ .ptr = arena_alloc(((length) > (cap)
//         ? (length) : (cap)) * sizeof(type))})

// #define ARENA_NEW_ERROR() \ error_trace_t_slice_t calltrace =
// new_error_trace_t_slice(0,
// APPROX_CALLTRACE_CAP); \
// calltrace = append_el_error_trace_t_slice(calltrace, trace); \

