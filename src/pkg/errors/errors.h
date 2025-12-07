#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef enum
{
	// common
    NO_ERR = 0,
    ERR_OOM,
    BAD_ARG_ERR,

	// page
    PAGE_ERR_NOT_ENOUGH_SPACE,
    PAGE_ERR_BAD_SLOT_INDEX,
    PAGE_ERR_SIZE_TOO_BIG,
    PAGE_ERR_SIZE_TOO_SMALL,
    PAGE_ERR_BAD_PAGE_INDEX,
    PAGE_ERR_READ_FILE_FAILED,

    WRITE_PAGE_ERR,

    PAGE_ERR_EL_NOT_FOUND,
    PAGE_ERR_UNEXPECTED_NODE_TYPE,
    PAGE_ERR_INVALID_PAGE_SLOT,
    PAGE_ERR_UNIQUE_INSERT_KEY_VIOLATION,

	// index
    READ_INDEX_HEADER_ERR,
    WRITE_INDEX_ERR,
    CREATE_INDEX_ERR,

	// slice
    SLICE_OUT_OF_BOUNDS,
    SLICE_UNINITIALIZED,
} error_code_t;

#define CALLTRACE_MAX_DEPTH 30

typedef struct
{
    char *filename;
    char *function;
    uint64_t line;
} error_trace_t;

typedef struct
{
    size_t current_calltrace_len;
    error_trace_t calltrace[CALLTRACE_MAX_DEPTH];
    char *message;
    error_code_t code;
} error_t;

error_t new_err(error_trace_t trace, char *message, error_code_t code);
error_t wrap_err(error_t err, error_trace_t trace);
char *fmt_err(error_t err);
error_code_t get_err_code(error_t err);
bool is_err(error_t err);

#define NEW_ERROR_TRACE()                                                      \
    (error_trace_t)                                                            \
    {                                                                          \
        (char *)__FILE__, (char *)__func__, __LINE__                                           \
    }
#define NEW_ERROR(message, code)                                               \
    new_err(NEW_ERROR_TRACE(), (char *)message, code)
#define SUCCESS() new_err(NEW_ERROR_TRACE(), (char *)"", NO_ERR)
#define WRAP_ERROR(err) wrap_err(err, NEW_ERROR_TRACE())
