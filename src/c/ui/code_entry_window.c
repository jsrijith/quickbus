#include "ui/code_entry_window.h"

#include <pebble.h>

#include "ui/screen.h"
#include "ui/theme.h"
#include "util/code_entry.h"

#define ARROW_SIZE 6
#define REPEAT_MS 150  // how fast a held Up or Down steps

// Only one picker can be open at a time, so its state is file-level.
static Window *s_window;
static StatusBarLayer *s_status_bar;
static Layer *s_canvas;
static CodeEntry s_entry;
static CodeEntryDoneHandler s_on_done;

// A small filled triangle pointing up (dir = -1) or down (dir = 1).
static void draw_arrow(GContext *ctx, int center_x, int tip_y, int dir) {
  const GPoint points[3] = {
    {center_x, tip_y},
    {center_x - ARROW_SIZE, tip_y - dir * ARROW_SIZE},
    {center_x + ARROW_SIZE, tip_y - dir * ARROW_SIZE},
  };
  GPathInfo info = {.num_points = 3, .points = (GPoint *)points};
  GPath *path = gpath_create(&info);
  gpath_draw_filled(ctx, path);
  gpath_destroy(path);
}

// The whole picker: title, five digit boxes with arrows on the selected one,
// and a hint about the buttons.
static void canvas_update(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);
  const CodeEntryLayout c = layout_code_entry(screen_of(s_window), bounds.size.w, bounds.size.h);
  const GFont title_font =
      fonts_get_system_font(c.small_fonts ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_24_BOLD);
  const GFont digit_font =
      fonts_get_system_font(c.small_fonts ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_28_BOLD);

  graphics_context_set_text_color(ctx, GColorBlack);
  graphics_draw_text(ctx, "Bus stop code", title_font,
                     GRect(0, c.title_y, bounds.size.w, 30), GTextOverflowModeFill,
                     GTextAlignmentCenter, NULL);

  for (int i = 0; i < CODE_DIGITS; i++) {
    const GRect box = GRect(c.left + i * (c.box_w + c.box_gap), c.box_y, c.box_w, c.box_h);
    const bool selected = (i == s_entry.cursor);

    if (selected) {
      graphics_context_set_fill_color(ctx, THEME_PICKED_BG);
      graphics_fill_rect(ctx, box, 4, GCornersAll);
      graphics_context_set_fill_color(ctx, GColorBlack);
      const int cx = box.origin.x + c.box_w / 2;
      draw_arrow(ctx, cx, box.origin.y - 10, -1);
      draw_arrow(ctx, cx, box.origin.y + c.box_h + 10, 1);
    } else {
      graphics_context_set_stroke_color(ctx, THEME_HINT);
      graphics_draw_round_rect(ctx, box, 4);
    }

    char digit[2] = {(char)('0' + s_entry.digits[i]), '\0'};
    graphics_context_set_text_color(ctx, selected ? THEME_PICKED_FG : GColorBlack);
    graphics_draw_text(ctx, digit, digit_font,
                       GRect(box.origin.x, box.origin.y + c.digit_y, c.box_w, 34),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }

  const bool last = (s_entry.cursor == CODE_DIGITS - 1);
  graphics_context_set_text_color(ctx, THEME_HINT);
  graphics_draw_text(ctx, last ? "Select: show buses" : "Select: next digit",
                     fonts_get_system_font(FONT_KEY_GOTHIC_18),
                     GRect(0, c.hint_y, bounds.size.w, c.hint_h),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  graphics_draw_text(ctx, "Back: previous digit", fonts_get_system_font(FONT_KEY_GOTHIC_18),
                     GRect(0, c.hint_y + c.hint_h, bounds.size.w, c.hint_h), GTextOverflowModeFill,
                     GTextAlignmentCenter, NULL);
}

// --- Buttons ------------------------------------------------------------------

static void up_click(ClickRecognizerRef recognizer, void *context) {
  code_entry_up(&s_entry);
  layer_mark_dirty(s_canvas);
}

static void down_click(ClickRecognizerRef recognizer, void *context) {
  code_entry_down(&s_entry);
  layer_mark_dirty(s_canvas);
}

static void select_click(ClickRecognizerRef recognizer, void *context) {
  if (code_entry_next(&s_entry)) {
    char code[CODE_DIGITS + 1];
    code_entry_text(&s_entry, code, sizeof code);
    s_on_done(code);
  }
  layer_mark_dirty(s_canvas);
}

// Taking over Back: by default it would close the window at once.
static void back_click(ClickRecognizerRef recognizer, void *context) {
  if (code_entry_back(&s_entry)) {
    layer_mark_dirty(s_canvas);
  } else {
    window_stack_pop(true);
  }
}

static void click_config(void *context) {
  window_single_repeating_click_subscribe(BUTTON_ID_UP, REPEAT_MS, up_click);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, REPEAT_MS, down_click);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click);
}

// --- Window lifecycle ---------------------------------------------------------

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);

  s_status_bar = status_bar_layer_create();
  status_bar_layer_set_colors(s_status_bar, THEME_BAR_BG, THEME_BAR_FG);
  layer_add_child(root, status_bar_layer_get_layer(s_status_bar));

  s_canvas = layer_create(GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                                bounds.size.h - STATUS_BAR_LAYER_HEIGHT));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
  status_bar_layer_destroy(s_status_bar);
  window_destroy(s_window);
  s_canvas = NULL;
  s_status_bar = NULL;
  s_window = NULL;
}

void code_entry_window_push(CodeEntryDoneHandler on_done) {
  s_on_done = on_done;
  code_entry_init(&s_entry);
  s_window = window_create();
  window_set_click_config_provider(s_window, click_config);
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
}
