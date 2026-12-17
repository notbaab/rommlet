/*
 * Settings screen - Configure server connection, folders and hidden platforms
 */

#ifndef SETTINGS_H
#define SETTINGS_H

#include <3ds.h>
#include "../config.h"
#include "../api.h"
#include "bottom.h"

typedef enum {
    SETTINGS_NONE,
    SETTINGS_CANCELLED,
    SETTINGS_BROWSER_OPENED, // A folder picker opened: show the folder buttons on the bottom screen
    SETTINGS_BROWSER_CLOSED  // The folder picker closed: restore the settings buttons
} SettingsResult;

// Initialize settings screen
void settings_init(Config *config);

// Reset to the main settings page (call each time Settings is opened)
void settings_open(void);

// Platforms for the platform folder / hidden platform pages (NULL if not connected)
void settings_set_platforms(const Platform *platforms, int count);

// Update settings screen, returns result.
// action is the bottom screen action this frame (folder picker buttons).
SettingsResult settings_update(u32 kDown, BottomAction action);

// Draw settings screen
void settings_draw(void);

#endif // SETTINGS_H
