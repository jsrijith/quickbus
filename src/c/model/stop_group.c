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

StopArrivals *stop_group_set(StopGroup *g, int index, const char *stop_code,
                             const char *stop_name) {
  if (index < 0 || index >= MAX_STOPS) {
    return NULL;
  }
  while (g->count < index) {
    arrivals_init(&g->stops[g->count++], NULL, NULL);
  }
  if (g->count == index) {
    g->count++;
  }
  StopArrivals *stop = &g->stops[index];
  arrivals_init(stop, stop_code, stop_name);
  return stop;
}

void stop_group_truncate(StopGroup *g, int count) {
  if (count >= 0 && count < g->count) {
    g->count = count;
  }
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
