/* Host-side tests for the payload's message formatting.
 * Build and run with: make test (host compiler, no SDK needed). */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "report.h"

int main(void)
{
    char buf[128];

    assert(mini_ps5_format_report(buf, sizeof buf, "CFI-2000", 52) > 0);
    assert(strcmp(buf, "Mini PS5 payload: CFI-2000, CPU 52 C") == 0);

    assert(mini_ps5_format_report(buf, sizeof buf, "CFI-2000", -1) > 0);
    assert(strcmp(buf, "Mini PS5 payload: CFI-2000") == 0);

    assert(mini_ps5_format_report(buf, sizeof buf, NULL, -1) > 0);
    assert(strcmp(buf, "Mini PS5 payload: unknown model") == 0);

    assert(mini_ps5_format_report(buf, sizeof buf, "", 0) > 0);
    assert(strcmp(buf, "Mini PS5 payload: unknown model, CPU 0 C") == 0);

    assert(mini_ps5_format_report(NULL, 0, "CFI-2000", 52) == -1);
    assert(mini_ps5_format_report(buf, 8, "CFI-2000", 52) == -1);

    puts("test_report: all tests passed");
    return 0;
}
