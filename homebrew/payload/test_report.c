/* Host-side tests for the payload's message formatting.
 * Build and run with: make test (host compiler, no SDK needed). */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "report.h"
#include "../starter/src/arena.h"
#include "../starter/src/diag.h"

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

    /* Cycle 3: arena + diag as used by main.c (host-side). */
    {
        static unsigned char arena_buf[512];
        static diag_entry_t diag_storage[16];
        arena_t arena;
        diag_t diag;
        char *copy;
        arena_init(&arena, arena_buf, sizeof arena_buf);
        diag_init(&diag, diag_storage, 16);
        copy = arena_strdup(&arena, "CFI-2000");
        assert(copy != NULL && strcmp(copy, "CFI-2000") == 0);
        assert(diag_push(&diag, DIAG_INFO, 0, 52, "cpu temp query") == 0);
        assert(diag_get(&diag, 0) != NULL);
        assert(diag_get(&diag, 0)->value == 52);
        assert(mini_ps5_format_report(buf, sizeof buf, copy, 52) > 0);
        assert(strcmp(buf, "Mini PS5 payload: CFI-2000, CPU 52 C") == 0);
    }

    puts("test_report: all tests passed");
    return 0;
}
