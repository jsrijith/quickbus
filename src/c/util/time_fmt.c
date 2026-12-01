#include "util/time_fmt.h"

#include <stdio.h>

void time_fmt_age(time_t then, time_t now, char *buf, size_t size) {
  if (size == 0) {
    return;
  }
  const long minutes = (long)((now - then) / 60);
  if (minutes < 1) {
    snprintf(buf, size, "just now");
  } else if (minutes < 60) {
    snprintf(buf, size, "%ld min ago", minutes);
  } else if (minutes < 24 * 60) {
    snprintf(buf, size, "%ld h ago", minutes / 60);
  } else {
    const long days = minutes / (24 * 60);
    snprintf(buf, size, "%ld %s ago", days, days == 1 ? "day" : "days");
  }
}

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
