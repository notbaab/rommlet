/*
 * Settings screen - Configure server connection, folders and hidden platforms
 */

#include "settings.h"
#include "../ui.h"
#include "../browser.h"
#include "../listnav.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

typedef enum {
    FIELD_SERVER_URL,
    FIELD_USERNAME,
    FIELD_PASSWORD,
    FIELD_ROM_FOLDER,
    FIELD_PLATFORM_FOLDERS,
    FIELD_HIDDEN_PLATFORMS,
    FIELD_COUNT
} SettingsField;

typedef enum { PAGE_MAIN, PAGE_PLATFORM_FOLDERS, PAGE_HIDDEN_PLATFORMS } SettingsPage;

typedef enum { BROWSE_NONE, BROWSE_ROM_FOLDER, BROWSE_PLATFORM_FOLDER } BrowseTarget;

static Config *currentConfig = NULL;
static int selectedField = FIELD_SERVER_URL;
static int scrollOffset = 0;
static SettingsPage page = PAGE_MAIN;
static BrowseTarget browsing = BROWSE_NONE;
static int browsePlatformIndex = -1;

// Platforms from the server, for the platform pages (owned by main.c)
static const Platform *platformList = NULL;
static int platformCount = 0;
static ListNav platformNav;

// Each field takes 2 lines (label + value), we can show 3 fields + footer
#define SETTINGS_VISIBLE_FIELDS 3

// Platform pages show an info line under the header
#define PLATFORM_PAGE_VISIBLE (UI_VISIBLE_ITEMS - 1)

void settings_init(Config *config) {
    currentConfig = config;
    settings_open();
}

void settings_open(void) {
    selectedField = FIELD_SERVER_URL;
    scrollOffset = 0;
    page = PAGE_MAIN;
    if (browsing != BROWSE_NONE) {
        browser_exit();
    }
    browsing = BROWSE_NONE;
    browsePlatformIndex = -1;
}

void settings_set_platforms(const Platform *platforms, int count) {
    platformList = platforms;
    platformCount = platforms ? count : 0;
}

static void open_platform_page(SettingsPage newPage) {
    page = newPage;
    listnav_set(&platformNav, platformCount, platformCount);
    platformNav.visibleItems = PLATFORM_PAGE_VISIBLE;
}

// Folder browser (ROM folder or a platform's folder)
static SettingsResult update_browser(u32 kDown, BottomAction action) {
    bool selected = browser_update(kDown);
    bottom_set_folder_name(browser_get_current_name());

    if (!selected && action == BOTTOM_ACTION_CREATE_FOLDER) {
        char newName[256];
        if (browser_prompt_folder_name(newName, sizeof(newName)) && browser_create_folder(newName)) {
            selected = browser_select_current();
        }
    } else if (!selected && action == BOTTOM_ACTION_SELECT_FOLDER) {
        selected = browser_select_current();
    }

    if (selected) {
        if (browsing == BROWSE_ROM_FOLDER) {
            snprintf(currentConfig->romFolder, sizeof(currentConfig->romFolder), "%s", browser_get_selected_path());
        } else if (browsing == BROWSE_PLATFORM_FOLDER && browsePlatformIndex >= 0 &&
                   browsePlatformIndex < platformCount) {
            config_set_platform_folder(currentConfig, platformList[browsePlatformIndex].slug,
                                       browser_get_selected_relative_path());
        }
    } else if (!browser_was_cancelled()) {
        return SETTINGS_NONE;
    }

    browser_exit();
    browsing = BROWSE_NONE;
    browsePlatformIndex = -1;
    return SETTINGS_BROWSER_CLOSED;
}

static SettingsResult update_main(u32 kDown) {
    // Navigation
    if (kDown & KEY_DOWN) {
        selectedField = (selectedField + 1) % FIELD_COUNT;
        // Adjust scroll to keep selection visible
        if (selectedField >= scrollOffset + SETTINGS_VISIBLE_FIELDS) {
            scrollOffset = selectedField - SETTINGS_VISIBLE_FIELDS + 1;
        }
        if (selectedField < scrollOffset) {
            scrollOffset = selectedField;
        }
    }
    if (kDown & KEY_UP) {
        selectedField = (selectedField - 1 + FIELD_COUNT) % FIELD_COUNT;
        // Adjust scroll to keep selection visible
        if (selectedField < scrollOffset) {
            scrollOffset = selectedField;
        }
        if (selectedField >= scrollOffset + SETTINGS_VISIBLE_FIELDS) {
            scrollOffset = selectedField - SETTINGS_VISIBLE_FIELDS + 1;
        }
    }

    // Select/Edit field
    if (kDown & KEY_A) {
        switch (selectedField) {
        case FIELD_SERVER_URL:
            ui_show_keyboard("Server URL", currentConfig->serverUrl, CONFIG_MAX_URL_LEN, false);
            break;
        case FIELD_USERNAME:
            ui_show_keyboard("Username", currentConfig->username, CONFIG_MAX_USER_LEN, false);
            break;
        case FIELD_PASSWORD:
            ui_show_keyboard("Password", currentConfig->password, CONFIG_MAX_PASS_LEN, true);
            break;
        case FIELD_ROM_FOLDER:
            browser_init(currentConfig->romFolder[0] ? currentConfig->romFolder : "sdmc:/");
            browsing = BROWSE_ROM_FOLDER;
            return SETTINGS_BROWSER_OPENED;
        case FIELD_PLATFORM_FOLDERS:
            open_platform_page(PAGE_PLATFORM_FOLDERS);
            return SETTINGS_NONE;
        case FIELD_HIDDEN_PLATFORMS:
            open_platform_page(PAGE_HIDDEN_PLATFORMS);
            return SETTINGS_NONE;
        default:
            break;
        }
    }

    // Cancel
    if (kDown & KEY_B) {
        return SETTINGS_CANCELLED;
    }

    return SETTINGS_NONE;
}

static SettingsResult update_platform_folders(u32 kDown) {
    listnav_update(&platformNav, kDown);

    if (kDown & KEY_B) {
        page = PAGE_MAIN;
        return SETTINGS_NONE;
    }
    if (platformCount == 0) return SETTINGS_NONE;

    const Platform *p = &platformList[platformNav.selectedIndex];
    if (kDown & KEY_A) {
        // The picker can't go above the ROM folder, so make sure it exists
        mkdir(currentConfig->romFolder, 0755);
        browser_init_rooted(currentConfig->romFolder, p->slug);
        char title[192];
        snprintf(title, sizeof(title), "Folder for %s", p->displayName);
        browser_set_title(title);
        browsing = BROWSE_PLATFORM_FOLDER;
        browsePlatformIndex = platformNav.selectedIndex;
        return SETTINGS_BROWSER_OPENED;
    }
    if (kDown & KEY_X) {
        config_clear_platform_folder(currentConfig, p->slug);
    }
    return SETTINGS_NONE;
}

static SettingsResult update_hidden_platforms(u32 kDown) {
    listnav_update(&platformNav, kDown);

    if (kDown & KEY_B) {
        page = PAGE_MAIN;
        return SETTINGS_NONE;
    }
    if (platformCount > 0 && (kDown & KEY_A)) {
        const Platform *p = &platformList[platformNav.selectedIndex];
        config_set_platform_hidden(currentConfig, p->slug, !config_is_platform_hidden(p->slug));
    }
    return SETTINGS_NONE;
}

SettingsResult settings_update(u32 kDown, BottomAction action) {
    if (!currentConfig) return SETTINGS_NONE;

    if (browsing != BROWSE_NONE) {
        return update_browser(kDown, action);
    }

    switch (page) {
    case PAGE_PLATFORM_FOLDERS:
        return update_platform_folders(kDown);
    case PAGE_HIDDEN_PLATFORMS:
        return update_hidden_platforms(kDown);
    default:
        return update_main(kDown);
    }
}

static void draw_main(void) {
    ui_draw_header("Settings");

    float y = UI_HEADER_HEIGHT + UI_PADDING;
    float fieldWidth = SCREEN_TOP_WIDTH - (UI_PADDING * 2) - 8; // Leave room for scrollbar

    // Draw visible fields
    int fieldsDrawn = 0;
    for (int field = scrollOffset; field < FIELD_COUNT && fieldsDrawn < SETTINGS_VISIBLE_FIELDS; field++) {
        switch (field) {
        case FIELD_SERVER_URL:
            ui_draw_text(UI_PADDING, y, "Server URL:", UI_COLOR_TEXT_DIM);
            y += UI_LINE_HEIGHT;
            ui_draw_list_item(UI_PADDING, y, fieldWidth,
                              currentConfig->serverUrl[0] ? currentConfig->serverUrl : "(not set)",
                              selectedField == FIELD_SERVER_URL);
            break;

        case FIELD_USERNAME:
            ui_draw_text(UI_PADDING, y, "Username:", UI_COLOR_TEXT_DIM);
            y += UI_LINE_HEIGHT;
            ui_draw_list_item(UI_PADDING, y, fieldWidth,
                              currentConfig->username[0] ? currentConfig->username : "(optional)",
                              selectedField == FIELD_USERNAME);
            break;

        case FIELD_PASSWORD: {
            ui_draw_text(UI_PADDING, y, "Password:", UI_COLOR_TEXT_DIM);
            y += UI_LINE_HEIGHT;
            char masked[64];
            if (currentConfig->password[0]) {
                size_t len = strlen(currentConfig->password);
                if (len > sizeof(masked) - 1) len = sizeof(masked) - 1;
                memset(masked, '*', len);
                masked[len] = '\0';
            } else {
                snprintf(masked, sizeof(masked), "(optional)");
            }
            ui_draw_list_item(UI_PADDING, y, fieldWidth, masked, selectedField == FIELD_PASSWORD);
            break;
        }

        case FIELD_ROM_FOLDER:
            ui_draw_text(UI_PADDING, y, "ROM Folder:", UI_COLOR_TEXT_DIM);
            y += UI_LINE_HEIGHT;
            ui_draw_list_item(UI_PADDING, y, fieldWidth,
                              currentConfig->romFolder[0] ? currentConfig->romFolder : "(not set)",
                              selectedField == FIELD_ROM_FOLDER);
            break;

        case FIELD_PLATFORM_FOLDERS: {
            ui_draw_text(UI_PADDING, y, "Platform Folders:", UI_COLOR_TEXT_DIM);
            y += UI_LINE_HEIGHT;
            char value[64];
            int n = config_get_platform_folder_count();
            if (n > 0) {
                snprintf(value, sizeof(value), "%d set", n);
            } else {
                snprintf(value, sizeof(value), "None set (asks on first download)");
            }
            ui_draw_list_item(UI_PADDING, y, fieldWidth, value, selectedField == FIELD_PLATFORM_FOLDERS);
            break;
        }

        case FIELD_HIDDEN_PLATFORMS: {
            ui_draw_text(UI_PADDING, y, "Hidden Platforms:", UI_COLOR_TEXT_DIM);
            y += UI_LINE_HEIGHT;
            char value[64];
            int n = config_get_hidden_platform_count();
            if (n > 0) {
                snprintf(value, sizeof(value), "%d hidden", n);
            } else {
                snprintf(value, sizeof(value), "None");
            }
            ui_draw_list_item(UI_PADDING, y, fieldWidth, value, selectedField == FIELD_HIDDEN_PLATFORMS);
            break;
        }
        }

        y += UI_LINE_HEIGHT + UI_PADDING;
        fieldsDrawn++;
    }

    // Draw thin scrollbar if content exceeds visible area
    if (FIELD_COUNT > SETTINGS_VISIBLE_FIELDS) {
        float scrollbarX = SCREEN_TOP_WIDTH - 6;
        float scrollbarY = UI_HEADER_HEIGHT + UI_PADDING;
        float scrollbarHeight = SCREEN_TOP_HEIGHT - UI_HEADER_HEIGHT - UI_LINE_HEIGHT - (UI_PADDING * 3);

        // Track (thin line)
        ui_draw_rect(scrollbarX, scrollbarY, 4, scrollbarHeight, UI_COLOR_SCROLLBAR_TRACK);

        // Thumb
        int maxScroll = FIELD_COUNT - SETTINGS_VISIBLE_FIELDS;
        float thumbHeight = (float)SETTINGS_VISIBLE_FIELDS / FIELD_COUNT * scrollbarHeight;
        if (thumbHeight < 10) thumbHeight = 10;
        float thumbY = scrollbarY + ((float)scrollOffset / maxScroll) * (scrollbarHeight - thumbHeight);
        ui_draw_rect(scrollbarX, thumbY, 4, thumbHeight, UI_COLOR_SCROLLBAR_THUMB);
    }

    // Help text at bottom
    ui_draw_text(UI_PADDING, SCREEN_TOP_HEIGHT - UI_LINE_HEIGHT - UI_PADDING, "A: Select \xC2\xB7 B: Cancel",
                 UI_COLOR_TEXT_DIM);
}

// Shared list for the platform pages: platform name on the left, its setting on the right
static void draw_platform_page(void) {
    bool folders = (page == PAGE_PLATFORM_FOLDERS);
    ui_draw_header(folders ? "Platform Folders" : "Hidden Platforms");

    float y = UI_HEADER_HEIGHT + UI_PADDING;
    char info[CONFIG_MAX_PATH_LEN + 16];
    if (folders) {
        snprintf(info, sizeof(info), "Inside %s", currentConfig->romFolder);
    } else {
        snprintf(info, sizeof(info), "Hidden platforms are left out of the list and search.");
    }
    ui_draw_text(UI_PADDING, y, info, UI_COLOR_TEXT_DIM);
    y += UI_LINE_HEIGHT + UI_PADDING;

    if (platformCount == 0) {
        ui_draw_text(UI_PADDING, y, "Connect to your server first to load platforms.", UI_COLOR_TEXT_DIM);
    } else {
        float itemWidth = SCREEN_TOP_WIDTH - (UI_PADDING * 2);
        int start, end;
        listnav_visible_range(&platformNav, &start, &end);

        for (int i = start; i < end; i++) {
            const Platform *p = &platformList[i];
            const char *value;
            u32 valueColor;
            if (folders) {
                const char *folder = config_get_platform_folder(p->slug);
                bool set = folder && folder[0];
                value = set ? folder : "ask";
                valueColor = set ? UI_COLOR_TEXT : UI_COLOR_TEXT_DIM;
            } else {
                bool hidden = config_is_platform_hidden(p->slug);
                value = hidden ? "Hidden" : "Shown";
                valueColor = hidden ? UI_COLOR_TEXT_DIM : UI_COLOR_TEXT;
            }

            ui_draw_list_item(UI_PADDING, y, itemWidth, p->displayName, i == platformNav.selectedIndex);
            float valueWidth = ui_get_text_width(value);
            ui_draw_text(UI_PADDING + itemWidth - UI_PADDING - valueWidth, y + 2, value, valueColor);
            y += UI_LINE_HEIGHT;
        }

        if (platformNav.count > PLATFORM_PAGE_VISIBLE) {
            listnav_draw_scroll_indicator(&platformNav);
        }
    }

    const char *help =
        folders ? "A: Choose folder \xC2\xB7 X: Clear (ask again) \xC2\xB7 B: Back" : "A: Show / hide \xC2\xB7 B: Back";
    ui_draw_text(UI_PADDING, SCREEN_TOP_HEIGHT - UI_LINE_HEIGHT - UI_PADDING, help, UI_COLOR_TEXT_DIM);
}

void settings_draw(void) {
    if (!currentConfig) return;

    // If browsing folders, draw browser instead
    if (browsing != BROWSE_NONE) {
        browser_draw();
        return;
    }

    if (page == PAGE_MAIN) {
        draw_main();
    } else {
        draw_platform_page();
    }
}
