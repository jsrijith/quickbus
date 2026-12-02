// How full a bus is, as the black-and-white watches draw it: no bar when
// there are seats, an outlined bar for standing room, a solid one when it's
// nearly full.

#include "test.h"
#include "model/load_style.h"

int main(void) {
  CHECK_INT(load_style(BUS_LOAD_SEATS), LOAD_STYLE_NONE);
  CHECK_INT(load_style(BUS_LOAD_STANDING), LOAD_STYLE_OUTLINE);
  CHECK_INT(load_style(BUS_LOAD_LIMITED), LOAD_STYLE_SOLID);

  // Unknown, or a value LTA might add later: nothing drawn.
  CHECK_INT(load_style(BUS_LOAD_UNKNOWN), LOAD_STYLE_NONE);
  CHECK_INT(load_style(200), LOAD_STYLE_NONE);

  return test_report();
}
