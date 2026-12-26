#ifndef MINI_PS5_PLATFORM_H
#define MINI_PS5_PLATFORM_H
/* Platform abstraction for the Linux-boot research project.
   Pure logic only: no OS/console calls. A future platform layer
   (Linux on PC/Mini PS4, or a console SDK if one ever becomes
   legitimately available) fills these structs; app code is unchanged. */
typedef enum { PLATFORM_UNKNOWN=0, PLATFORM_LINUX, PLATFORM_WINDOWS, PLATFORM_MACOS, PLATFORM_PS5 } platform_kind_t;
typedef struct { int major; int minor; int known; } firmware_version_t; /* known=0 => unknown */
platform_kind_t platform_detect(void); /* compile-time host detection */
const char *platform_name(platform_kind_t kind);
/* Stub: no legitimate firmware query exists off-console, so this
   always reports unknown. Never guess a firmware version. */
firmware_version_t platform_firmware_query(void);
/* Parse "14.40" style strings. Returns 0 ok, -1 invalid. */
int firmware_parse(const char *text, firmware_version_t *out);
/* -1/0/1 compare; unknown sorts below any known version. */
int firmware_compare(firmware_version_t a, firmware_version_t b);
/* 1 only for exactly 14.40, the preserved research target. */
int firmware_is_target(firmware_version_t v);
#endif
