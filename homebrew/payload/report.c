#include "report.h"

#include <stdio.h>

int mini_ps5_format_report(char *out, size_t out_size,
                           const char *model, int cpu_temp_c)
{
    int n;

    if (out == NULL || out_size == 0)
        return -1;
    if (model == NULL || model[0] == '\0')
        model = "unknown model";

    if (cpu_temp_c >= 0)
        n = snprintf(out, out_size, "Mini PS5 payload: %s, CPU %d C",
                     model, cpu_temp_c);
    else
        n = snprintf(out, out_size, "Mini PS5 payload: %s", model);

    if (n < 0 || (size_t)n >= out_size)
        return -1;
    return n;
}
