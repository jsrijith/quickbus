#include "ui/stop_list_window.h"

#include <pebble.h>

#define HEADER_HEIGHT 28
#define ROW_HEIGHT 52
#define MARGIN 6

typedef struct {
  Window *window;
  StatusBarLayer *status_bar;
  MenuLayer *menu;
  const char *title;
  const StopListEntry *entries;
  int count;
  StopListSelectHandler on_select;
} StopListWindow;

static uint16_t get_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  StopListWindow *w = context;
  return (uint16_t)w->count;
}

static int16_t get_header_height(MenuLayer *menu, uint16_t section, void *context) {
  return HEADER_HEIGHT;
}

static int16_t get_cell_height(MenuLayer *menu, MenuIndex *index, void *context) {
  return ROW_HEIGHT;
}

static void draw_header(GContext *ctx, const Layer *cell, uint16_t section, void *context) {
  StopListWindow *w = context;
  const GRect bounds = layer_get_bounds(cell);
  graphics_context_set_fill_color(ctx, GColorOxfordBlue);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_draw_text(ctx, w->title, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
                     GRect(MARGIN, 2, bounds.size.w - 2 * MARGIN, 22),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// The name on top; the code and detail, such as "83139   120 m", below.
static void draw_row(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  StopListWindow *w = context;
  if (index->row >= w->count) {
    return;
  }
  const StopListEntry *entry = &w->entries[index->row];
  char subtitle[40];
  if (entry->detail != NULL) {
    snprintf(subtitle, sizeof subtitle, "%s   %s", entry->code, entry->detail);
  } else {
    snprintf(subtitle, sizeof subtitle, "%s", entry->code);
  }
  menu_cell_basic_draw(ctx, cell, entry->name, subtitle, NULL);
}

static void select_click(MenuLayer *menu, MenuIndex *index, void *context) {
  StopListWindow *w = context;
  if (index->row < w->count) {
    w->on_select(index->row);
  }
}

static void window_load(Window *window) {
  StopListWindow *w = window_get_user_data(window);
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);

  w->status_bar = status_bar_layer_create();
  status_bar_layer_set_colors(w->status_bar, GColorOxfordBlue, GColorWhite);
  layer_add_child(root, status_bar_layer_get_layer(w->status_bar));

  w->menu = menu_layer_create(GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                                    bounds.size.h - STATUS_BAR_LAYER_HEIGHT));
  menu_layer_set_callbacks(w->menu, w, (MenuLayerCallbacks){
    .get_num_rows = get_num_rows,
    .get_header_height = get_header_height,
    .get_cell_height = get_cell_height,
    .draw_header = draw_header,
    .draw_row = draw_row,
    .select_click = select_click,
  });
  menu_layer_set_highlight_colors(w->menu, GColorPictonBlue, GColorBlack);
  menu_layer_set_click_config_onto_window(w->menu, window);
  layer_add_child(root, menu_layer_get_layer(w->menu));
}

static void window_unload(Window *window) {
  StopListWindow *w = window_get_user_data(window);
  menu_layer_destroy(w->menu);
  status_bar_layer_destroy(w->status_bar);
  window_destroy(window);
  free(w);
}

void stop_list_window_push(const char *title, const StopListEntry *entries, int count,
                           StopListSelectHandler on_select) {
  StopListWindow *w = calloc(1, sizeof *w);
  if (w == NULL) {
    return;
  }
  w->title = title;
  w->entries = entries;
  w->count = count;
  w->on_select = on_select;
  w->window = window_create();
  window_set_user_data(w->window, w);
  window_set_window_handlers(w->window, (WindowHandlers){
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(w->window, true);
}
