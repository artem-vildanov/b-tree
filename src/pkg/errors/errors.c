#include "errors.h"

bool is_err(error_t err)
{
    return err.code != NO_ERR;
}

error_t new_err(error_trace_t trace, char *message, error_code_t code)
{
    error_t err = {
        .message = message,
        .code = code,
        .calltrace = {trace},
        .current_calltrace_len = 1,
    };

    return err;
}

error_t wrap_err(error_t err, error_trace_t trace)
{
    if (err.code == NO_ERR)
        return err;

    err.calltrace[err.current_calltrace_len] = trace;
    return err;
}

char *fmt_err(error_t err)
{
    // todo: implement
    // format into json
}

error_code_t get_err_code(error_t err)
{
    return err.code;
}
