#include "util/distance_fmt.h"

#include <stdio.h>

void distance_fmt(uint16_t meters, char *buf, size_t size) {
  if (size == 0) {
    return;
  }
  if (meters == DISTANCE_UNKNOWN) {
    buf[0] = '\0';
  } else if (meters < 1000) {
    snprintf(buf, size, "%u m", (unsigned)meters);
  } else {
    snprintf(buf, size, "%u.%u km", (unsigned)(meters / 1000), (unsigned)(meters % 1000 / 100));
  }
}
