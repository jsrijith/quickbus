#include "model/stop_group.h"

#include <stddef.h>
#include <string.h>

void stop_group_init(StopGroup *g) {
  g->count = 0;
  g->note[0] = '\0';
  g->status[0] = '\0';
}

static void copy_text(char *dst, size_t size, const char *src) {
  strncpy(dst, src ? src : "", size - 1);
  dst[size - 1] = '\0';
}

void stop_group_set_status(StopGroup *g, const char *status) {
  copy_text(g->status, sizeof g->status, status);
}

const char *stop_group_status(const StopGroup *g) {
  return g->status;
}

void stop_group_set_loading(StopGroup *g, bool loading) {
  for (int i = 0; i < g->count; i++) {
    g->stops[i].loading = loading;
  }
}

bool stop_group_any_loading(const StopGroup *g) {
  for (int i = 0; i < g->count; i++) {
    if (g->stops[i].loading) {
      return true;
    }
  }
  return false;
}

void stop_group_set_note(StopGroup *g, const char *note) {
  copy_text(g->note, sizeof g->note, note);
}

const char *stop_group_note(const StopGroup *g) {
  return g->note;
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

bool stop_group_same_stop(const StopGroup *g, int index, const char *stop_code) {
  const StopArrivals *stop = stop_group_stop(g, index);
  return stop != NULL && stop_code != NULL && strcmp(stop->stop_code, stop_code) == 0;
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
