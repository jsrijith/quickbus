#include "model/load_style.h"

LoadStyle load_style(uint8_t load) {
  switch (load) {
    case BUS_LOAD_STANDING: return LOAD_STYLE_OUTLINE;
    case BUS_LOAD_LIMITED:  return LOAD_STYLE_SOLID;
    default:                return LOAD_STYLE_NONE;
  }
}
