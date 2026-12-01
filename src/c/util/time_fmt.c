#include "util/time_fmt.h"

#include <stdio.h>

void time_fmt_minutes(time_t arrival, time_t now, char *buf, size_t size) {
  if (size == 0) {
    return;
  }
  if (arrival == 0) {
    snprintf(buf, size, "-");
    return;
  }

  const long minutes = (long)((arrival - now) / 60);
  if (minutes < 1) {
    snprintf(buf, size, "Arr");
  } else if (minutes >= 60) {
    snprintf(buf, size, "60+");
  } else {
    snprintf(buf, size, "%ld", minutes);
  }
}
