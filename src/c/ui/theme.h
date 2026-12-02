// The app's colours, in one place. Colour watches (emery) get the blues;
// black-and-white ones (flint) get black bars and a black rounded bar for the
// selected row, since the blues would round to white and the selection would
// vanish. (Grey is drawn as a checkerboard there, which makes text hard to
// read, so it isn't used behind text.)

#pragma once

#include <pebble.h>

// Status bars, the status line and section headers.
#define THEME_BAR_BG PBL_IF_COLOR_ELSE(GColorOxfordBlue, GColorBlack)
#define THEME_BAR_FG GColorWhite

// The selected menu row. On black and white the menu fills it white and
// theme_draw_selection() draws a black rounded bar behind the white text,
// which looks different from the square, full-width black headers.
#define THEME_HIGHLIGHT_BG PBL_IF_COLOR_ELSE(GColorPictonBlue, GColorWhite)
#define THEME_HIGHLIGHT_FG PBL_IF_COLOR_ELSE(GColorBlack, GColorWhite)

// The picked digit in the stop-code picker.
#define THEME_PICKED_BG PBL_IF_COLOR_ELSE(GColorPictonBlue, GColorBlack)
#define THEME_PICKED_FG PBL_IF_COLOR_ELSE(GColorBlack, GColorWhite)

// Secondary text, such as the code entry's button hints.
#define THEME_HINT PBL_IF_COLOR_ELSE(GColorDarkGray, GColorBlack)

// The bookmark ribbon in a stop's header.
#define THEME_RIBBON PBL_IF_COLOR_ELSE(GColorChromeYellow, GColorWhite)

// Call first when drawing a menu row: on black and white, draws the rounded
// bar behind a selected row. Nothing on colour watches, where the
// menu's highlight colour does it.
static inline void theme_draw_selection(GContext *ctx, const Layer *cell) {
#ifndef PBL_COLOR
  if (!menu_cell_layer_is_highlighted(cell)) {
    return;
  }
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, grect_inset(layer_get_bounds(cell), GEdgeInsets(2, 3)), 6, GCornersAll);
#endif
}

// A section header's background. On black and white, a white line along its
// bottom keeps it apart from a dark row just below.
static inline void theme_fill_header(GContext *ctx, GRect bounds) {
  graphics_context_set_fill_color(ctx, THEME_BAR_BG);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
#ifndef PBL_COLOR
  graphics_context_set_stroke_color(ctx, GColorWhite);
  const int y = bounds.origin.y + bounds.size.h - 1;
  graphics_draw_line(ctx, GPoint(bounds.origin.x, y),
                     GPoint(bounds.origin.x + bounds.size.w - 1, y));
#endif
}
