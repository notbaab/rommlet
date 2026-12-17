/*
 * Platforms screen - Display list of platforms from RomM
 */

#include "platforms.h"
#include "../ui.h"
#include "../listnav.h"
#include "../config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Platform *platformList = NULL;
static int platformTotal = 0;
static int *visibleIndex = NULL; // Indexes into platformList of the platforms that aren't hidden
static ListNav nav;

// Rebuild the list of shown platforms from the hidden-platform setting
static void rebuild_visible(void) {
    free(visibleIndex);
    visibleIndex = NULL;
    int visibleCount = 0;
    if (platformList && platformTotal > 0) {
        visibleIndex = malloc(platformTotal * sizeof(int));
        if (visibleIndex) {
            for (int i = 0; i < platformTotal; i++) {
                if (!config_is_platform_hidden(platformList[i].slug)) {
                    visibleIndex[visibleCount++] = i;
                }
            }
        }
    }
    listnav_set(&nav, visibleCount, visibleCount);
}

void platforms_init(void) {
    platformList = NULL;
    platformTotal = 0;
    listnav_reset(&nav);
}

void platforms_set_data(Platform *platforms, int count) {
    platformList = platforms;
    platformTotal = count;
    rebuild_visible();
}

void platforms_refresh(void) {
    rebuild_visible();
}

PlatformsResult platforms_update(u32 kDown, int *outSelectedIndex) {
    if (!platformList || nav.count == 0) {
        return PLATFORMS_NONE;
    }

    listnav_update(&nav, kDown);

    if (kDown & KEY_A) {
        if (outSelectedIndex) *outSelectedIndex = visibleIndex[nav.selectedIndex];
        return PLATFORMS_SELECTED;
    }

    return PLATFORMS_NONE;
}

void platforms_draw(void) {
    ui_draw_header("Platforms");

    if (!platformList || platformTotal == 0) {
        ui_draw_text(UI_PADDING, SCREEN_TOP_HEIGHT / 2, "No platforms found.", UI_COLOR_TEXT_DIM);
        return;
    }
    if (nav.count == 0) {
        ui_draw_text(UI_PADDING, SCREEN_TOP_HEIGHT / 2, "All platforms are hidden. Show some in Settings.",
                     UI_COLOR_TEXT_DIM);
        return;
    }

    float y = UI_HEADER_HEIGHT + UI_PADDING;
    float itemWidth = SCREEN_TOP_WIDTH - (UI_PADDING * 2);

    int start, end;
    listnav_visible_range(&nav, &start, &end);

    for (int i = start; i < end; i++) {
        const Platform *p = &platformList[visibleIndex[i]];
        char itemText[192];
        snprintf(itemText, sizeof(itemText), "%s (%d ROMs)", p->displayName, p->romCount);

        ui_draw_list_item(UI_PADDING, y, itemWidth, itemText, i == nav.selectedIndex);
        y += UI_LINE_HEIGHT;
    }

    if (nav.count > UI_VISIBLE_ITEMS) {
        listnav_draw_scroll_indicator(&nav);
    }

    int hidden = platformTotal - nav.count;
    char help[64];
    if (hidden > 0) {
        snprintf(help, sizeof(help), "A: Select \xC2\xB7 %d hidden (see Settings)", hidden);
    } else {
        snprintf(help, sizeof(help), "A: Select");
    }
    ui_draw_text(UI_PADDING, SCREEN_TOP_HEIGHT - UI_LINE_HEIGHT - UI_PADDING, help, UI_COLOR_TEXT_DIM);
}
