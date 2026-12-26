#include "app.h"

#include <stdio.h>

int main(void)
{
    app_info_t info;
    app_info_init(&info);
    /* Research target console firmware, preserved: 14.40.
       This binary runs on PC only; it does not talk to a console. */
    info.firmware_major = 14;
    info.firmware_minor = 40;

    char buf[160];
    if (app_greeting(&info, buf, sizeof buf) < 0) {
        fprintf(stderr, "greeting buffer too small\n");
        return 1;
    }
    puts(buf);
    printf("target firmware 14.40: %s\n",
           app_is_target_firmware(&info) ? "yes" : "no");
    return 0;
}
