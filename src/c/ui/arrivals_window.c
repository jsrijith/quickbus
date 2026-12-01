#include "ui/arrivals_window.h"

#include <pebble.h>

#include "util/time_fmt.h"

#define HEADER_HEIGHT 34
#define ROW_HEIGHT 46
#define SERVICE_WIDTH 70
#define MARGIN 6
#define LOAD_BAR_HEIGHT 4

static Window *s_window;
static StatusBarLayer *s_status_bar;
static MenuLayer *s_menu;
static const StopArrivals *s_arrivals;

// The colour of the bar under a time, from how full that bus is.
static GColor load_color(uint8_t load) {
  switch (load) {
    case BUS_LOAD_SEATS:    return GColorIslamicGreen;
    case BUS_LOAD_STANDING: return GColorChromeYellow;
    case BUS_LOAD_LIMITED:  return GColorRed;
    default:                return GColorClear;
  }
}

// --- MenuLayer callbacks -----------------------------------------------------

static uint16_t get_num_sections(MenuLayer *menu, void *context) {
  return 1;
}

static uint16_t get_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  return (uint16_t)arrivals_count(s_arrivals);
}

static int16_t get_header_height(MenuLayer *menu, uint16_t section, void *context) {
  return HEADER_HEIGHT;
}

static int16_t get_cell_height(MenuLayer *menu, MenuIndex *index, void *context) {
  return ROW_HEIGHT;
}

// The stop name, with its code beside it.
static void draw_header(GContext *ctx, const Layer *cell, uint16_t section, void *context) {
  const GRect bounds = layer_get_bounds(cell);

  graphics_context_set_fill_color(ctx, GColorOxfordBlue);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  graphics_context_set_text_color(ctx, GColorWhite);

  const GRect code_box = GRect(bounds.size.w - 54 - MARGIN, 6, 54, 22);
  graphics_draw_text(ctx, s_arrivals->stop_code, fonts_get_system_font(FONT_KEY_GOTHIC_18),
                     code_box, GTextOverflowModeFill, GTextAlignmentRight, NULL);

  const GRect name_box = GRect(MARGIN, 3, code_box.origin.x - 2 * MARGIN, 26);
  graphics_draw_text(ctx, s_arrivals->stop_name, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     name_box, GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// One service: its number on the left, then its next three buses. The first
// bus is larger, and a coloured bar under each time shows how full it is.
static void draw_row(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  const BusRow *row = arrivals_row(s_arrivals, index->row);
  if (row == NULL) {
    return;
  }
  const GRect bounds = layer_get_bounds(cell);
  const time_t now = time(NULL);

  graphics_draw_text(ctx, row->service, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                     GRect(MARGIN, 4, SERVICE_WIDTH, 32), GTextOverflowModeFill,
                     GTextAlignmentLeft, NULL);

  const int times_x = MARGIN + SERVICE_WIDTH;
  const int column_w = (bounds.size.w - times_x - MARGIN) / ARRIVALS_PER_BUS;
  for (int i = 0; i < ARRIVALS_PER_BUS; i++) {
    char text[8];
    time_fmt_minutes(row->next[i], now, text, sizeof text);

    const bool first = (i == 0);
    const GRect box = GRect(times_x + i * column_w, first ? 4 : 9, column_w, 32);
    graphics_draw_text(ctx, text,
                       fonts_get_system_font(first ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_18_BOLD),
                       box, GTextOverflowModeFill, GTextAlignmentCenter, NULL);

    const GColor color = load_color(row->load[i]);
    if (!gcolor_equal(color, GColorClear)) {
      graphics_context_set_fill_color(ctx, color);
      graphics_fill_rect(ctx,
                         GRect(box.origin.x + 8, ROW_HEIGHT - LOAD_BAR_HEIGHT - 5,
                               column_w - 16, LOAD_BAR_HEIGHT),
                         1, GCornersAll);
    }
  }
}

// --- Time ---------------------------------------------------------------------

// The minutes left change as the clock moves, so redraw once a minute.
static void tick_handler(struct tm *tick_time, TimeUnits changed) {
  arrivals_window_refresh();
}

// --- Window lifecycle ---------------------------------------------------------

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);

  s_status_bar = status_bar_layer_create();
  status_bar_layer_set_colors(s_status_bar, GColorOxfordBlue, GColorWhite);
  layer_add_child(root, status_bar_layer_get_layer(s_status_bar));

  const GRect menu_bounds = GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                                  bounds.size.h - STATUS_BAR_LAYER_HEIGHT);
  s_menu = menu_layer_create(menu_bounds);
  menu_layer_set_callbacks(s_menu, NULL, (MenuLayerCallbacks){
    .get_num_sections = get_num_sections,
    .get_num_rows = get_num_rows,
    .get_header_height = get_header_height,
    .get_cell_height = get_cell_height,
    .draw_header = draw_header,
    .draw_row = draw_row,
  });
  menu_layer_set_normal_colors(s_menu, GColorWhite, GColorBlack);
  menu_layer_set_highlight_colors(s_menu, GColorPictonBlue, GColorBlack);
  // Up and Down scroll the rows.
  menu_layer_set_click_config_onto_window(s_menu, window);
  layer_add_child(root, menu_layer_get_layer(s_menu));
}

static void window_appear(Window *window) {
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  arrivals_window_refresh();
}

static void window_disappear(Window *window) {
  tick_timer_service_unsubscribe();
}

static void window_unload(Window *window) {
  menu_layer_destroy(s_menu);
  status_bar_layer_destroy(s_status_bar);
  window_destroy(s_window);
  s_menu = NULL;
  s_status_bar = NULL;
  s_window = NULL;
}

// --- Public -------------------------------------------------------------------

void arrivals_window_push(const StopArrivals *arrivals) {
  s_arrivals = arrivals;
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load,
    .appear = window_appear,
    .disappear = window_disappear,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
}

void arrivals_window_refresh(void) {
  if (s_menu != NULL) {
    menu_layer_reload_data(s_menu);
  }
}
