#include "ui/code_entry_window.h"

#include <pebble.h>

#include "util/code_entry.h"

#define BOX_W 32
#define BOX_H 46
#define BOX_GAP 6
#define BOX_Y 82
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
  const int row_w = CODE_DIGITS * BOX_W + (CODE_DIGITS - 1) * BOX_GAP;
  const int left = (bounds.size.w - row_w) / 2;

  graphics_context_set_text_color(ctx, GColorBlack);
  graphics_draw_text(ctx, "Bus stop code", fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     GRect(0, 18, bounds.size.w, 30), GTextOverflowModeFill,
                     GTextAlignmentCenter, NULL);

  for (int i = 0; i < CODE_DIGITS; i++) {
    const GRect box = GRect(left + i * (BOX_W + BOX_GAP), BOX_Y, BOX_W, BOX_H);
    const bool selected = (i == s_entry.cursor);

    if (selected) {
      graphics_context_set_fill_color(ctx, GColorPictonBlue);
      graphics_fill_rect(ctx, box, 4, GCornersAll);
      graphics_context_set_fill_color(ctx, GColorBlack);
      const int cx = box.origin.x + BOX_W / 2;
      draw_arrow(ctx, cx, box.origin.y - 10, -1);
      draw_arrow(ctx, cx, box.origin.y + BOX_H + 10, 1);
    } else {
      graphics_context_set_stroke_color(ctx, GColorDarkGray);
      graphics_draw_round_rect(ctx, box, 4);
    }

    char digit[2] = {(char)('0' + s_entry.digits[i]), '\0'};
    graphics_draw_text(ctx, digit, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                       GRect(box.origin.x, box.origin.y + 5, BOX_W, 34),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }

  const bool last = (s_entry.cursor == CODE_DIGITS - 1);
  graphics_context_set_text_color(ctx, GColorDarkGray);
  graphics_draw_text(ctx, last ? "Select: show buses" : "Select: next digit",
                     fonts_get_system_font(FONT_KEY_GOTHIC_18), GRect(0, 152, bounds.size.w, 22),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  graphics_draw_text(ctx, "Back: previous digit", fonts_get_system_font(FONT_KEY_GOTHIC_18),
                     GRect(0, 174, bounds.size.w, 22), GTextOverflowModeFill,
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
  status_bar_layer_set_colors(s_status_bar, GColorOxfordBlue, GColorWhite);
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
