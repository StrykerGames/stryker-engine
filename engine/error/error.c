#include "stk_error.h"

#include <stdarg.h>
#include <stdio.h>

void stk_error_set(StkError *error, const char *format, ...)
{
    if (error == NULL) {
        return;
    }
    va_list values;
    va_start(values, format);
    vsnprintf(error->text, sizeof error->text, format, values);
    va_end(values);
}
