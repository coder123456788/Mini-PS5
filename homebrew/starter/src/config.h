#ifndef MINI_PS5_CONFIG_H
#define MINI_PS5_CONFIG_H
#include <stddef.h>
#define CONFIG_MAX_ENTRIES 32
#define CONFIG_KEY_MAX 32
#define CONFIG_VALUE_MAX 96
typedef struct { char key[CONFIG_KEY_MAX]; char value[CONFIG_VALUE_MAX]; } config_entry_t;
typedef struct { config_entry_t entries[CONFIG_MAX_ENTRIES]; size_t count; } config_t;
void config_init(config_t *cfg);
/* Parse key=value lines. '#' comments and blank lines ignored. Returns entries parsed or -1 on error. */
int config_parse(config_t *cfg, const char *text);
/* Load key=value config from a file on disk (path supplied by the
   platform layer / caller). Portable stdio only.
   Returns entries parsed (>= 0), -1 if the file cannot be opened
   (missing/unreadable: cfg is left untouched, so callers can fall
   back to defaults), or -2 on a read/parse error or a file larger
   than CONFIG_FILE_MAX_BYTES. Existing entries are kept; file
   values override them (last wins, as in config_parse). */
#define CONFIG_FILE_MAX_BYTES (1024 * 1024)
int config_load_file(config_t *cfg, const char *path);
/* config_load_file with a missing-file fallback: if path cannot be
   opened and defaults_text is non-NULL, parse defaults_text instead
   and return its entry count. A file that opens but fails to parse
   still returns -2 (a broken config is not silently replaced). */
int config_load_file_or_defaults(config_t *cfg, const char *path,
                                 const char *defaults_text);
const char *config_get(const config_t *cfg, const char *key, const char *fallback);
int config_get_int(const config_t *cfg, const char *key, int fallback);
int config_get_bool(const config_t *cfg, const char *key, int fallback);
#endif
