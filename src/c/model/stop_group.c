#include "model/stop_group.h"

#include <stddef.h>

void stop_group_init(StopGroup *g) {
  g->count = 0;
}

StopArrivals *stop_group_add(StopGroup *g, const char *stop_code, const char *stop_name) {
  if (g->count >= MAX_STOPS) {
    return NULL;
  }
  StopArrivals *stop = &g->stops[g->count++];
  arrivals_init(stop, stop_code, stop_name);
  return stop;
}

int stop_group_count(const StopGroup *g) {
  return g->count;
}

const StopArrivals *stop_group_stop(const StopGroup *g, int index) {
  if (index < 0 || index >= g->count) {
    return NULL;
  }
  return &g->stops[index];
}
