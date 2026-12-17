/*
 * Folder browser - Navigate and select folders on SD card
 */

#ifndef BROWSER_H
#define BROWSER_H

#include <stdbool.h>
#include <3ds.h>

// Initialize the browser at a starting path
void browser_init(const char *startPath);

// Initialize browser rooted in a specific directory (can't navigate above it)
// defaultNewFolder: if provided, used as default name when creating new folder
void browser_init_rooted(const char *rootPath, const char *defaultNewFolder);

// Set the header text (call after browser_init / browser_init_rooted)
void browser_set_title(const char *title);

// Cleanup browser resources
void browser_exit(void);

// Update browser state, returns true if a folder was selected
// (X picks the highlighted folder, Y picks the folder being shown)
bool browser_update(u32 kDown);

// Select the currently highlighted folder
bool browser_select_current(void);

// Prompt user for a new folder name via keyboard
// Returns true if user confirmed with a non-empty name
bool browser_prompt_folder_name(char *outName, size_t nameSize);

// Create a new folder in current directory and select it in the list
// Returns true if folder was created
bool browser_create_folder(const char *name);

// Get the name of the currently highlighted entry
const char *browser_get_current_name(void);

// Check if browser was cancelled
bool browser_was_cancelled(void);

// Get the selected folder path
const char *browser_get_selected_path(void);

// Get the selected path relative to the root of a rooted browser (e.g. "handheld/3ds").
// Falls back to the last component when the browser isn't rooted.
const char *browser_get_selected_relative_path(void);

// Get just the folder name (last component of selected path)
const char *browser_get_selected_folder_name(void);

// Draw the browser UI
void browser_draw(void);

#endif // BROWSER_H
