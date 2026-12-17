/*
 * Config module - Load/save settings to SD card
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

#define CONFIG_MAX_URL_LEN 256
#define CONFIG_MAX_USER_LEN 64
#define CONFIG_MAX_PASS_LEN 64
#define CONFIG_MAX_PATH_LEN 256
#define CONFIG_MAX_SLUG_LEN 64
#define CONFIG_PATH "sdmc:/3ds/rommlet/config.ini"
#define CONFIG_DIR "sdmc:/3ds/rommlet"

typedef struct {
    char serverUrl[CONFIG_MAX_URL_LEN];
    char username[CONFIG_MAX_USER_LEN];
    char password[CONFIG_MAX_PASS_LEN];
    char romFolder[CONFIG_MAX_PATH_LEN];
} Config;

// Initialize config with defaults
void config_init(Config *config);

// Load config from SD card, returns true if successful
bool config_load(Config *config);

// Save config to SD card, returns true if successful
bool config_save(const Config *config);

// Check if config has required fields
bool config_is_valid(const Config *config);

// Platform folder mappings (slug -> subfolder name)
// Get subfolder for a platform slug, returns NULL if not mapped
const char *config_get_platform_folder(const char *platformSlug);

// Set subfolder for a platform slug and persist to config file
bool config_set_platform_folder(const Config *config, const char *platformSlug, const char *folderName);

// Remove the subfolder for a platform slug (the app asks again next time) and persist to config file
bool config_clear_platform_folder(const Config *config, const char *platformSlug);

// Number of platforms that have a subfolder set
int config_get_platform_folder_count(void);

// Hidden platforms are left out of the platform list and search
bool config_is_platform_hidden(const char *platformSlug);

// Hide or show a platform and persist to config file
bool config_set_platform_hidden(const Config *config, const char *platformSlug, bool hidden);

// Number of hidden platforms
int config_get_hidden_platform_count(void);

#endif // CONFIG_H
