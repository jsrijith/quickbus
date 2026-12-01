// The More menu, opened from the home screen's More row: Nearby, Bookmarks
// and Search by code. It only says which was picked; the caller decides what
// opens.

#pragma once

typedef struct {
  void (*nearby)(void);
  void (*bookmarks)(void);
  void (*search)(void);
} MoreMenuHandlers;

void more_menu_window_push(MoreMenuHandlers handlers);
