#include "model/stop_group.h"

#include <stddef.h>
#include <string.h>

void stop_group_init(StopGroup *g) {
  g->count = 0;
  g->note[0] = '\0';
}

void stop_group_set_note(StopGroup *g, const char *note) {
  if (note == NULL) {
    note = "";
  }
  strncpy(g->note, note, sizeof g->note - 1);
  g->note[sizeof g->note - 1] = '\0';
}

const char *stop_group_note(const StopGroup *g) {
  return g->note;
}

void stop_group_set_stop_notes(StopGroup *g, const char *note) {
  for (int i = 0; i < g->count; i++) {
    arrivals_set_note(&g->stops[i], note);
  }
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
