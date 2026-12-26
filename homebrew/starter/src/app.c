#include "app.h"

#include <stdio.h>

void app_info_init(app_info_t *info)
{
    if (!info) return;
#if defined(_WIN32)
    info->platform_name = "windows";
#elif defined(__linux__)
    info->platform_name = "linux";
#elif defined(__APPLE__)
    info->platform_name = "macos";
#else
    info->platform_name = "unknown";
#endif
    info->firmware_major = -1;
    info->firmware_minor = -1;
}

int app_greeting(const app_info_t *info, char *buf, size_t buf_size)
{
    if (!info || !buf || buf_size == 0) return -1;
    const char *platform = info->platform_name ? info->platform_name : "unknown";
    int n = snprintf(buf, buf_size,
                     "Hello from PS5 research starter (running on %s, off-console prototype)",
                     platform);
    if (n < 0 || (size_t)n >= buf_size) return -1;
    return n;
}

int app_is_target_firmware(const app_info_t *info)
{
    if (!info) return 0;
    return info->firmware_major == 14 && info->firmware_minor == 40;
}
