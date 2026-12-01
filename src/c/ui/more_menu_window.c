#include "ui/more_menu_window.h"

#include <pebble.h>

#define HEADER_HEIGHT 28
#define ROW_HEIGHT 52
#define MARGIN 6

typedef struct {
  const char *title;
  const char *subtitle;
} MoreItem;

enum { ITEM_NEARBY, ITEM_BOOKMARKS, ITEM_SEARCH, ITEM_COUNT };

static const MoreItem ITEMS[ITEM_COUNT] = {
  [ITEM_NEARBY] = {"Nearby", "Stops around you"},
  [ITEM_BOOKMARKS] = {"Bookmarks", "Your saved stops"},
  [ITEM_SEARCH] = {"Search by code", "Enter a stop's 5 digits"},
};

// Only one More menu can be open at a time, so its state is file-level.
static Window *s_window;
static StatusBarLayer *s_status_bar;
static MenuLayer *s_menu;
static MoreMenuHandlers s_handlers;

static uint16_t get_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  return ITEM_COUNT;
}

static int16_t get_header_height(MenuLayer *menu, uint16_t section, void *context) {
  return HEADER_HEIGHT;
}

static int16_t get_cell_height(MenuLayer *menu, MenuIndex *index, void *context) {
  return ROW_HEIGHT;
}

// The same dark blue title bar as every other screen.
static void draw_header(GContext *ctx, const Layer *cell, uint16_t section, void *context) {
  const GRect bounds = layer_get_bounds(cell);
  graphics_context_set_fill_color(ctx, GColorOxfordBlue);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_draw_text(ctx, "More", fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
                     GRect(MARGIN, 2, bounds.size.w - 2 * MARGIN, 22), GTextOverflowModeFill,
                     GTextAlignmentLeft, NULL);
}

static void draw_row(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  if (index->row < ITEM_COUNT) {
    menu_cell_basic_draw(ctx, cell, ITEMS[index->row].title, ITEMS[index->row].subtitle, NULL);
  }
}

static void select_click(MenuLayer *menu, MenuIndex *index, void *context) {
  switch (index->row) {
    case ITEM_NEARBY:    s_handlers.nearby(); break;
    case ITEM_BOOKMARKS: s_handlers.bookmarks(); break;
    case ITEM_SEARCH:    s_handlers.search(); break;
    default: break;
  }
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);

  s_status_bar = status_bar_layer_create();
  status_bar_layer_set_colors(s_status_bar, GColorOxfordBlue, GColorWhite);
  layer_add_child(root, status_bar_layer_get_layer(s_status_bar));

  s_menu = menu_layer_create(GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                                   bounds.size.h - STATUS_BAR_LAYER_HEIGHT));
  menu_layer_set_callbacks(s_menu, NULL, (MenuLayerCallbacks){
    .get_num_rows = get_num_rows,
    .get_header_height = get_header_height,
    .get_cell_height = get_cell_height,
    .draw_header = draw_header,
    .draw_row = draw_row,
    .select_click = select_click,
  });
  menu_layer_set_highlight_colors(s_menu, GColorPictonBlue, GColorBlack);
  menu_layer_set_click_config_onto_window(s_menu, window);
  layer_add_child(root, menu_layer_get_layer(s_menu));
}

static void window_unload(Window *window) {
  menu_layer_destroy(s_menu);
  status_bar_layer_destroy(s_status_bar);
  window_destroy(s_window);
  s_menu = NULL;
  s_status_bar = NULL;
  s_window = NULL;
}

void more_menu_window_push(MoreMenuHandlers handlers) {
  s_handlers = handlers;
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
}
