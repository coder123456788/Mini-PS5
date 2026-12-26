#include "../src/app.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    app_info_t info;
    app_info_init(&info);
    assert(info.platform_name != NULL);
    assert(info.firmware_major == -1 && info.firmware_minor == -1);
    assert(app_is_target_firmware(&info) == 0);

    info.firmware_major = 14;
    info.firmware_minor = 40;
    assert(app_is_target_firmware(&info) == 1);
    info.firmware_minor = 41;
    assert(app_is_target_firmware(&info) == 0);
    assert(app_is_target_firmware(NULL) == 0);

    char buf[160];
    int n = app_greeting(&info, buf, sizeof buf);
    assert(n > 0 && (size_t)n == strlen(buf));
    assert(strstr(buf, "Hello from PS5 research starter") != NULL);
    assert(strstr(buf, "off-console prototype") != NULL);

    char tiny[4];
    assert(app_greeting(&info, tiny, sizeof tiny) == -1);
    assert(app_greeting(NULL, buf, sizeof buf) == -1);
    assert(app_greeting(&info, NULL, sizeof buf) == -1);

    puts("all tests passed");
    return 0;
}
