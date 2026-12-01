#include "ui/arrivals_window.h"

#include <pebble.h>

#include "util/time_fmt.h"

#define HEADER_HEIGHT 28
#define ROW_HEIGHT 46
#define MORE_ROW_HEIGHT 52
#define MORE_GAP 8  // space above the More row
#define SERVICE_WIDTH 70
#define MARGIN 6
#define LOAD_BAR_HEIGHT 4

struct ArrivalsWindow {
  Window *window;
  StatusBarLayer *status_bar;
  MenuLayer *menu;
  const StopGroup *stops;
  ArrivalsMoreHandler on_more;
};

// The tick timer is one per app, so it serves whichever arrivals window is on
// top: the one that appeared last.
static ArrivalsWindow *s_ticking;

// The colour of the bar under a time, from how full that bus is.
static GColor load_color(uint8_t load) {
  switch (load) {
    case BUS_LOAD_SEATS:    return GColorIslamicGreen;
    case BUS_LOAD_STANDING: return GColorChromeYellow;
    case BUS_LOAD_LIMITED:  return GColorRed;
    default:                return GColorClear;
  }
}

// Sections: one per stop, then one for the More row if there is one.
static bool is_more_section(const ArrivalsWindow *w, uint16_t section) {
  return w->on_more != NULL && section == stop_group_count(w->stops);
}

// --- MenuLayer callbacks -----------------------------------------------------

static uint16_t get_num_sections(MenuLayer *menu, void *context) {
  ArrivalsWindow *w = context;
  return (uint16_t)(stop_group_count(w->stops) + (w->on_more ? 1 : 0));
}

static uint16_t get_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  ArrivalsWindow *w = context;
  if (is_more_section(w, section)) {
    return 1;
  }
  const StopArrivals *stop = stop_group_stop(w->stops, section);
  return stop ? (uint16_t)arrivals_count(stop) : 0;
}

static int16_t get_header_height(MenuLayer *menu, uint16_t section, void *context) {
  ArrivalsWindow *w = context;
  return is_more_section(w, section) ? MORE_GAP : HEADER_HEIGHT;
}

static int16_t get_cell_height(MenuLayer *menu, MenuIndex *index, void *context) {
  ArrivalsWindow *w = context;
  return is_more_section(w, index->section) ? MORE_ROW_HEIGHT : ROW_HEIGHT;
}

// "Name - Code": the stop's name on the left, its code on the right.
static void draw_header(GContext *ctx, const Layer *cell, uint16_t section, void *context) {
  ArrivalsWindow *w = context;
  const GRect bounds = layer_get_bounds(cell);
  if (is_more_section(w, section)) {
    return;  // just a gap
  }
  const StopArrivals *stop = stop_group_stop(w->stops, section);
  if (stop == NULL) {
    return;
  }

  graphics_context_set_fill_color(ctx, GColorOxfordBlue);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  graphics_context_set_text_color(ctx, GColorWhite);

  const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  const GRect code_box = GRect(bounds.size.w - 48 - MARGIN, 2, 48, 22);
  graphics_draw_text(ctx, stop->stop_code, font, code_box, GTextOverflowModeFill,
                     GTextAlignmentRight, NULL);

  const GRect name_box = GRect(MARGIN, 2, code_box.origin.x - 2 * MARGIN, 22);
  graphics_draw_text(ctx, stop->stop_name, font, name_box,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// One bus: its number on the left, then its next three arrivals. The first
// is larger, and a coloured bar under each time shows how full that bus is.
static void draw_bus_row(GContext *ctx, const Layer *cell, const BusRow *row) {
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

static void draw_row(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  ArrivalsWindow *w = context;
  if (is_more_section(w, index->section)) {
    menu_cell_basic_draw(ctx, cell, "More", "Nearby, bookmarks, search", NULL);
    return;
  }
  const BusRow *row = arrivals_row(stop_group_stop(w->stops, index->section), index->row);
  if (row != NULL) {
    draw_bus_row(ctx, cell, row);
  }
}

static void select_click(MenuLayer *menu, MenuIndex *index, void *context) {
  ArrivalsWindow *w = context;
  if (is_more_section(w, index->section)) {
    w->on_more();
  }
  // Select on a bus row will refresh, once there is live data (M5).
}

// --- Time ---------------------------------------------------------------------

// The minutes left change as the clock moves, so redraw once a minute.
static void tick_handler(struct tm *tick_time, TimeUnits changed) {
  if (s_ticking != NULL) {
    arrivals_window_refresh(s_ticking);
  }
}

// --- Window lifecycle ---------------------------------------------------------

static void window_load(Window *window) {
  ArrivalsWindow *w = window_get_user_data(window);
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);

  w->status_bar = status_bar_layer_create();
  status_bar_layer_set_colors(w->status_bar, GColorOxfordBlue, GColorWhite);
  layer_add_child(root, status_bar_layer_get_layer(w->status_bar));

  const GRect menu_bounds = GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                                  bounds.size.h - STATUS_BAR_LAYER_HEIGHT);
  w->menu = menu_layer_create(menu_bounds);
  menu_layer_set_callbacks(w->menu, w, (MenuLayerCallbacks){
    .get_num_sections = get_num_sections,
    .get_num_rows = get_num_rows,
    .get_header_height = get_header_height,
    .get_cell_height = get_cell_height,
    .draw_header = draw_header,
    .draw_row = draw_row,
    .select_click = select_click,
  });
  menu_layer_set_normal_colors(w->menu, GColorWhite, GColorBlack);
  menu_layer_set_highlight_colors(w->menu, GColorPictonBlue, GColorBlack);
  // Up and Down scroll, Select picks.
  menu_layer_set_click_config_onto_window(w->menu, window);
  layer_add_child(root, menu_layer_get_layer(w->menu));
}

static void window_appear(Window *window) {
  s_ticking = window_get_user_data(window);
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  arrivals_window_refresh(s_ticking);
}

static void window_disappear(Window *window) {
  tick_timer_service_unsubscribe();
  s_ticking = NULL;
}

static void window_unload(Window *window) {
  ArrivalsWindow *w = window_get_user_data(window);
  menu_layer_destroy(w->menu);
  status_bar_layer_destroy(w->status_bar);
  window_destroy(window);
  free(w);
}

// --- Public -------------------------------------------------------------------

ArrivalsWindow *arrivals_window_push(const StopGroup *stops, ArrivalsMoreHandler on_more) {
  ArrivalsWindow *w = calloc(1, sizeof *w);
  if (w == NULL) {
    return NULL;
  }
  w->stops = stops;
  w->on_more = on_more;
  w->window = window_create();
  window_set_user_data(w->window, w);
  window_set_window_handlers(w->window, (WindowHandlers){
    .load = window_load,
    .appear = window_appear,
    .disappear = window_disappear,
    .unload = window_unload,
  });
  window_stack_push(w->window, true);
  return w;
}

void arrivals_window_refresh(ArrivalsWindow *w) {
  if (w != NULL && w->menu != NULL) {
    menu_layer_reload_data(w->menu);
  }
}
