#include "ui/arrivals_window.h"

#include <pebble.h>

#include "ui/screen.h"
#include "ui/theme.h"
#include "model/load_style.h"
#include "util/time_fmt.h"

#define HEADER_HEIGHT 22
#define ROW_HEIGHT 32
#define NOTE_PADDING 8  // above and below a note's text
#define MESSAGE_ROW_HEIGHT 96
#define MORE_ROW_HEIGHT 52
#define MORE_GAP 8  // space above the More row
#define MARGIN 6
#define LOAD_BAR_HEIGHT 3
#define STATUS_LINE_HEIGHT 18
#define RIBBON_W 9
#define HOLD_MS 500  // how long a press of Select counts as holding it

struct ArrivalsWindow {
  Window *window;
  StatusBarLayer *status_bar;
  TextLayer *status_line;  // "Updated 20:41", just under the time
  MenuLayer *menu;
  const StopGroup *stops;
  ArrivalsHandlers handlers;
  LayoutScreen screen;
};

// The tick timer is one per app, so it serves whichever arrivals window is on
// top: the one that appeared last.
static ArrivalsWindow *s_ticking;

// --- What each section and row is ---------------------------------------------
//
// Sections, in order: one per stop; then, only when there are no stops and the
// group has a note, a message section; then the More section, if any.

typedef enum { SECTION_STOP, SECTION_MESSAGE, SECTION_MORE, SECTION_NONE } SectionKind;

static bool has_message(const ArrivalsWindow *w) {
  return stop_group_count(w->stops) == 0 && stop_group_note(w->stops)[0] != '\0';
}

static SectionKind section_kind(const ArrivalsWindow *w, uint16_t section) {
  int index = section;
  if (index < stop_group_count(w->stops)) {
    return SECTION_STOP;
  }
  index -= stop_group_count(w->stops);
  if (has_message(w)) {
    if (index == 0) {
      return SECTION_MESSAGE;
    }
    index--;
  }
  return (w->handlers.more != NULL && index == 0) ? SECTION_MORE : SECTION_NONE;
}

// In a stop's section, the note (if any) is the first row, then the buses.
static int note_rows(const StopArrivals *stop) {
  return (stop != NULL && stop->note[0] != '\0') ? 1 : 0;
}

// The bus row at menu row `row`, or NULL when it's the note row.
static const BusRow *bus_at(const StopArrivals *stop, uint16_t row) {
  return arrivals_row(stop, (int)row - note_rows(stop));
}

// --- Drawing ------------------------------------------------------------------

#ifdef PBL_COLOR
// The colour of the bar under a time, from how full that bus is (LTA's
// suggested green, amber and red).
static GColor load_color(uint8_t load) {
  switch (load) {
    case BUS_LOAD_SEATS:    return GColorIslamicGreen;
    case BUS_LOAD_STANDING: return GColorChromeYellow;
    case BUS_LOAD_LIMITED:  return GColorRed;
    default:                return GColorClear;
  }
}
#endif

// The bar under one time, showing how full that bus is: LTA's colours on
// colour watches; on black and white, nothing for seats, an outline for
// standing room and a solid bar for limited standing, drawn in the row's
// text colour so it shows on the selected row too.
static void draw_load_bar(GContext *ctx, const Layer *cell, GRect box, uint8_t load) {
  const GRect bar = GRect(box.origin.x + 8, ROW_HEIGHT - LOAD_BAR_HEIGHT - 3,
                          box.size.w - 16, LOAD_BAR_HEIGHT);
#ifdef PBL_COLOR
  const GColor color = load_color(load);
  if (!gcolor_equal(color, GColorClear)) {
    graphics_context_set_fill_color(ctx, color);
    graphics_fill_rect(ctx, bar, 1, GCornersAll);
  }
#else
  const GColor ink = menu_cell_layer_is_highlighted(cell) ? THEME_HIGHLIGHT_FG : GColorBlack;
  switch (load_style(load)) {
    case LOAD_STYLE_OUTLINE:
      graphics_context_set_stroke_color(ctx, ink);
      graphics_draw_rect(ctx, GRect(bar.origin.x, bar.origin.y - 1, bar.size.w, bar.size.h + 1));
      break;
    case LOAD_STYLE_SOLID:
      graphics_context_set_fill_color(ctx, ink);
      graphics_fill_rect(ctx, GRect(bar.origin.x, bar.origin.y - 1, bar.size.w, bar.size.h + 1),
                         0, GCornerNone);
      break;
    default:
      break;
  }
#endif
}

// "Name - Code": the stop's name on the left, its code on the right.
static void draw_stop_header(GContext *ctx, const Layer *cell, const StopArrivals *stop) {
  const GRect bounds = layer_get_bounds(cell);
  theme_fill_header(ctx, bounds);
  graphics_context_set_text_color(ctx, THEME_BAR_FG);

  const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  const GRect code_box = GRect(bounds.size.w - 48 - MARGIN, -1, 48, 22);
  graphics_draw_text(ctx, stop->stop_code, font, code_box, GTextOverflowModeFill,
                     GTextAlignmentRight, NULL);

  // A saved stop has a bookmark ribbon just left of its code.
  int name_right = code_box.origin.x - MARGIN;
  if (stop->bookmarked) {
    const int x = code_box.origin.x - RIBBON_W - 4;
    const GPoint ribbon[5] = {
      {x, 3}, {x + RIBBON_W, 3}, {x + RIBBON_W, 17}, {x + RIBBON_W / 2, 12}, {x, 17},
    };
    GPathInfo info = {.num_points = 5, .points = (GPoint *)ribbon};
    GPath *path = gpath_create(&info);
    graphics_context_set_fill_color(ctx, THEME_RIBBON);
    gpath_draw_filled(ctx, path);
    gpath_destroy(path);
    name_right = x - MARGIN;
  }

  const GRect name_box = GRect(MARGIN, -1, name_right - MARGIN, 22);
  graphics_draw_text(ctx, stop->stop_name, font, name_box,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// One bus: its number on the left, then its next three arrivals, all the same
// size so a row stays short; a coloured bar under each time shows how full
// that bus is.
// Buses that have gone are skipped, so the later ones move left.
static void draw_bus_row(GContext *ctx, const Layer *cell, LayoutScreen screen,
                         const BusRow *row) {
  const GRect bounds = layer_get_bounds(cell);
  const BusRowLayout layout = layout_bus_row(screen, bounds.size.w);
  const time_t now = time(NULL);
  int upcoming[ARRIVALS_PER_BUS];
  const int count = arrivals_upcoming(row, now, upcoming);

  const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  graphics_draw_text(ctx, row->service, font,
                     GRect(layout.service_x, -1, layout.service_w, 28), GTextOverflowModeFill,
                     GTextAlignmentLeft, NULL);

  const int times_x = layout.times_x;
  const int column_w = layout.column_w;
  for (int i = 0; i < ARRIVALS_PER_BUS; i++) {
    const int bus = (i < count) ? upcoming[i] : -1;
    char text[8];
    time_fmt_minutes(bus >= 0 ? row->next[bus] : 0, now, text, sizeof text);

    const GRect box = GRect(times_x + i * column_w, -1, column_w, 28);
    graphics_draw_text(ctx, text, font, box, GTextOverflowModeFill, GTextAlignmentCenter, NULL);

    draw_load_bar(ctx, cell, box, bus >= 0 ? row->load[bus] : BUS_LOAD_UNKNOWN);
  }
}

// Notes and messages can't be picked, so they never look picked: the menu's
// highlight is painted over in the normal colours.
static void draw_unselectable(GContext *ctx, const Layer *cell, GColor text) {
  if (menu_cell_layer_is_highlighted(cell)) {
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_rect(ctx, layer_get_bounds(cell), 0, GCornerNone);
  }
  graphics_context_set_text_color(ctx, text);
}

// A stop's problem, such as "Unknown stop code": large black text that wraps
// onto a second line when it must.
#define NOTE_FONT FONT_KEY_GOTHIC_24_BOLD

static GRect note_text_box(int width) {
  return GRect(MARGIN, NOTE_PADDING / 2, width - 2 * MARGIN, 60);
}

// How tall a note's row is: its wrapped text, plus padding.
static int16_t note_row_height(const char *note, int width) {
  const GSize size = graphics_text_layout_get_content_size(
      note, fonts_get_system_font(NOTE_FONT), note_text_box(width),
      GTextOverflowModeWordWrap, GTextAlignmentLeft);
  return (int16_t)(size.h + 2 * NOTE_PADDING);
}

static void draw_note_row(GContext *ctx, const Layer *cell, const char *note) {
  const GRect bounds = layer_get_bounds(cell);
  draw_unselectable(ctx, cell, GColorBlack);
  graphics_draw_text(ctx, note, fonts_get_system_font(NOTE_FONT), note_text_box(bounds.size.w),
                     GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
}

// The group's note when there are no stops, such as "No phone connection".
static void draw_message_row(GContext *ctx, const Layer *cell, const char *note) {
  const GRect bounds = layer_get_bounds(cell);
  draw_unselectable(ctx, cell, GColorBlack);
  graphics_draw_text(ctx, note, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     GRect(MARGIN * 2, 8, bounds.size.w - 4 * MARGIN, bounds.size.h - 12),
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

// --- MenuLayer callbacks -----------------------------------------------------

static uint16_t get_num_sections(MenuLayer *menu, void *context) {
  ArrivalsWindow *w = context;
  return (uint16_t)(stop_group_count(w->stops) + (has_message(w) ? 1 : 0) +
                    (w->handlers.more ? 1 : 0));
}

static uint16_t get_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  ArrivalsWindow *w = context;
  switch (section_kind(w, section)) {
    case SECTION_STOP: {
      const StopArrivals *stop = stop_group_stop(w->stops, section);
      return (uint16_t)(note_rows(stop) + arrivals_count(stop));
    }
    case SECTION_MESSAGE:
    case SECTION_MORE:
      return 1;
    default:
      return 0;
  }
}

static int16_t get_header_height(MenuLayer *menu, uint16_t section, void *context) {
  ArrivalsWindow *w = context;
  switch (section_kind(w, section)) {
    case SECTION_STOP: return HEADER_HEIGHT;
    case SECTION_MORE: return MORE_GAP;
    default:           return 0;
  }
}

static int16_t get_cell_height(MenuLayer *menu, MenuIndex *index, void *context) {
  ArrivalsWindow *w = context;
  switch (section_kind(w, index->section)) {
    case SECTION_STOP: {
      const StopArrivals *stop = stop_group_stop(w->stops, index->section);
      if (bus_at(stop, index->row) != NULL) {
        return ROW_HEIGHT;
      }
      return note_row_height(stop->note, layer_get_bounds(menu_layer_get_layer(menu)).size.w);
    }
    case SECTION_MESSAGE: return MESSAGE_ROW_HEIGHT;
    case SECTION_MORE:    return MORE_ROW_HEIGHT;
    default:              return 0;
  }
}

static void draw_header(GContext *ctx, const Layer *cell, uint16_t section, void *context) {
  ArrivalsWindow *w = context;
  if (section_kind(w, section) == SECTION_STOP) {
    draw_stop_header(ctx, cell, stop_group_stop(w->stops, section));
  }
}

static void draw_row(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  ArrivalsWindow *w = context;
  switch (section_kind(w, index->section)) {
    case SECTION_STOP: {
      const StopArrivals *stop = stop_group_stop(w->stops, index->section);
      const BusRow *row = bus_at(stop, index->row);
      if (row != NULL) {
        theme_draw_selection(ctx, cell);
        draw_bus_row(ctx, cell, w->screen, row);
      } else {
        draw_note_row(ctx, cell, stop->note);
      }
      break;
    }
    case SECTION_MESSAGE:
      draw_message_row(ctx, cell, stop_group_note(w->stops));
      break;
    case SECTION_MORE:
      theme_draw_selection(ctx, cell);
      menu_cell_basic_draw(ctx, cell, "More", "Nearby, bookmarks, search", NULL);
      break;
    default:
      break;
  }
}

static void select_click(MenuLayer *menu, MenuIndex *index, void *context) {
  ArrivalsWindow *w = context;
  switch (section_kind(w, index->section)) {
    case SECTION_MORE:
      w->handlers.more();
      break;
    case SECTION_STOP:
      // Only a bus refreshes; a note has nothing to pick.
      if (w->handlers.refresh != NULL &&
          bus_at(stop_group_stop(w->stops, index->section), index->row) != NULL) {
        w->handlers.refresh();
      }
      break;
    default:
      break;
  }
}

// --- Time ---------------------------------------------------------------------

// The minutes left change as the clock moves, so redraw once a minute.
static void tick_handler(struct tm *tick_time, TimeUnits changed) {
  if (s_ticking != NULL) {
    arrivals_window_refresh(s_ticking);
  }
}

// --- Buttons ------------------------------------------------------------------
//
// The menu's own Up and Down stop at the ends. These wrap instead: Up on the
// first row goes to the last (on home, More), and Down on the last row goes
// back to the first. Holding a button scrolls but never wraps, so a long
// press can't spin round the list.

#define SCROLL_REPEAT_MS 100

static MenuIndex first_row(ArrivalsWindow *w) {
  const uint16_t sections = get_num_sections(w->menu, w);
  for (uint16_t s = 0; s < sections; s++) {
    if (get_num_rows(w->menu, s, w) > 0) {
      return (MenuIndex){.section = s, .row = 0};
    }
  }
  return (MenuIndex){0, 0};
}

static MenuIndex last_row(ArrivalsWindow *w) {
  for (int s = (int)get_num_sections(w->menu, w) - 1; s >= 0; s--) {
    const uint16_t rows = get_num_rows(w->menu, (uint16_t)s, w);
    if (rows > 0) {
      return (MenuIndex){.section = (uint16_t)s, .row = rows - 1};
    }
  }
  return (MenuIndex){0, 0};
}

static void move(ArrivalsWindow *w, bool up, bool may_wrap) {
  const MenuIndex before = menu_layer_get_selected_index(w->menu);
  menu_layer_set_selected_next(w->menu, up, MenuRowAlignCenter, true);
  const MenuIndex after = menu_layer_get_selected_index(w->menu);
  if (may_wrap && menu_index_compare(&before, &after) == 0) {
    menu_layer_set_selected_index(w->menu, up ? last_row(w) : first_row(w),
                                  MenuRowAlignCenter, true);
  }
}

static void up_click(ClickRecognizerRef recognizer, void *context) {
  move(context, true, !click_recognizer_is_repeating(recognizer));
}

static void down_click(ClickRecognizerRef recognizer, void *context) {
  move(context, false, !click_recognizer_is_repeating(recognizer));
}

static void select_button(ClickRecognizerRef recognizer, void *context) {
  ArrivalsWindow *w = context;
  MenuIndex index = menu_layer_get_selected_index(w->menu);
  select_click(w->menu, &index, w);
}

static void hold_select(ClickRecognizerRef recognizer, void *context) {
  ArrivalsWindow *w = context;
  w->handlers.hold();
}

static void click_config(void *context) {
  ArrivalsWindow *w = context;
  window_single_repeating_click_subscribe(BUTTON_ID_UP, SCROLL_REPEAT_MS, up_click);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, SCROLL_REPEAT_MS, down_click);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_button);
  if (w->handlers.hold != NULL) {
    window_long_click_subscribe(BUTTON_ID_SELECT, HOLD_MS, hold_select, NULL);
  }
}

// --- Window lifecycle ---------------------------------------------------------

static void window_load(Window *window) {
  ArrivalsWindow *w = window_get_user_data(window);
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);
  w->screen = screen_of(window);

  w->status_bar = status_bar_layer_create();
  status_bar_layer_set_colors(w->status_bar, THEME_BAR_BG, THEME_BAR_FG);
  layer_add_child(root, status_bar_layer_get_layer(w->status_bar));

  // A thin line under the time for "Loading...", "Updated 20:41" and the like,
  // in the status bar's colours so it reads as part of it.
  w->status_line = text_layer_create(GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                                           STATUS_LINE_HEIGHT));
  text_layer_set_background_color(w->status_line, THEME_BAR_BG);
  text_layer_set_text_color(w->status_line, THEME_BAR_FG);
  text_layer_set_font(w->status_line, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text_alignment(w->status_line, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(w->status_line));

  w->menu = menu_layer_create(GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                                    bounds.size.h - STATUS_BAR_LAYER_HEIGHT));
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
  menu_layer_set_highlight_colors(w->menu, THEME_HIGHLIGHT_BG, THEME_HIGHLIGHT_FG);
  // Up and Down scroll (wrapping at the ends), Select picks: see Buttons.
  window_set_click_config_provider_with_context(window, click_config, w);
  layer_add_child(root, menu_layer_get_layer(w->menu));
}

static void window_appear(Window *window) {
  ArrivalsWindow *w = window_get_user_data(window);
  s_ticking = w;
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  arrivals_window_refresh(w);
  if (w->handlers.shown != NULL) {
    w->handlers.shown(w->stops, true);
  }
}

static void window_disappear(Window *window) {
  ArrivalsWindow *w = window_get_user_data(window);
  tick_timer_service_unsubscribe();
  s_ticking = NULL;
  if (w->handlers.shown != NULL) {
    w->handlers.shown(w->stops, false);
  }
}

static void window_unload(Window *window) {
  ArrivalsWindow *w = window_get_user_data(window);
  menu_layer_destroy(w->menu);
  text_layer_destroy(w->status_line);
  status_bar_layer_destroy(w->status_bar);
  window_destroy(window);
  free(w);
}

// --- Public -------------------------------------------------------------------

ArrivalsWindow *arrivals_window_push(const StopGroup *stops, ArrivalsHandlers handlers) {
  ArrivalsWindow *w = calloc(1, sizeof *w);
  if (w == NULL) {
    return NULL;
  }
  w->stops = stops;
  w->handlers = handlers;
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

// Shows the status line when there is one, with the list just below it.
static void layout_status_line(ArrivalsWindow *w) {
  const char *status = stop_group_status(w->stops);
  const bool shown = status[0] != '\0';
  text_layer_set_text(w->status_line, status);
  layer_set_hidden(text_layer_get_layer(w->status_line), !shown);

  const GRect bounds = layer_get_bounds(window_get_root_layer(w->window));
  const int top = STATUS_BAR_LAYER_HEIGHT + (shown ? STATUS_LINE_HEIGHT : 0);
  const GRect frame = GRect(0, top, bounds.size.w, bounds.size.h - top);
  Layer *menu = menu_layer_get_layer(w->menu);
  const GRect current = layer_get_frame(menu);
  if (!grect_equal(&frame, &current)) {
    layer_set_frame(menu, frame);
  }
}

void arrivals_window_refresh(ArrivalsWindow *w) {
  if (w != NULL && w->menu != NULL) {
    layout_status_line(w);
    menu_layer_reload_data(w->menu);
  }
}
