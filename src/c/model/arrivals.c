#include "model/arrivals.h"

#include <stddef.h>
#include <string.h>

// Copies as much of `src` as fits, always ending in a NUL.
static void copy_text(char *dst, size_t size, const char *src) {
  if (src == NULL) {
    src = "";
  }
  strncpy(dst, src, size - 1);
  dst[size - 1] = '\0';
}

void arrivals_init(StopArrivals *a, const char *stop_code, const char *stop_name) {
  memset(a, 0, sizeof *a);
  copy_text(a->stop_code, sizeof a->stop_code, stop_code);
  copy_text(a->stop_name, sizeof a->stop_name, stop_name);
}

BusRow *arrivals_add(StopArrivals *a, const char *service) {
  if (a->count >= MAX_BUS_ROWS) {
    return NULL;
  }
  BusRow *row = &a->rows[a->count++];
  memset(row, 0, sizeof *row);
  copy_text(row->service, sizeof row->service, service);
  return row;
}

void arrivals_set_name(StopArrivals *a, const char *name) {
  copy_text(a->stop_name, sizeof a->stop_name, name);
}

void arrivals_set_note(StopArrivals *a, const char *note) {
  copy_text(a->note, sizeof a->note, note);
}

void arrivals_clear_rows(StopArrivals *a) {
  memset(a->rows, 0, sizeof a->rows);
  a->count = 0;
}

int arrivals_upcoming(const BusRow *row, time_t now, int index[ARRIVALS_PER_BUS]) {
  int n = 0;
  for (int i = 0; i < ARRIVALS_PER_BUS; i++) {
    if (row->next[i] != 0 && row->next[i] >= now - BUS_GONE_AFTER_S) {
      index[n++] = i;
    }
  }
  return n;
}

int arrivals_count(const StopArrivals *a) {
  return a->count;
}

const BusRow *arrivals_row(const StopArrivals *a, int index) {
  if (index < 0 || index >= a->count) {
    return NULL;
  }
  return &a->rows[index];
}
