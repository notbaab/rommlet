/*
 * Platforms screen - Display list of platforms from RomM
 */

#ifndef PLATFORMS_H
#define PLATFORMS_H

#include <3ds.h>
#include "../api.h"

typedef enum { PLATFORMS_NONE, PLATFORMS_SELECTED } PlatformsResult;

// Initialize platforms screen
void platforms_init(void);

// Set platform data (hidden platforms are left out of the list)
void platforms_set_data(Platform *platforms, int count);

// Re-apply the hidden-platform setting to the current data
void platforms_refresh(void);

// Update platforms screen, returns result and selected index (into the full platform array)
PlatformsResult platforms_update(u32 kDown, int *selectedIndex);

// Draw platforms screen
void platforms_draw(void);

#endif // PLATFORMS_H
