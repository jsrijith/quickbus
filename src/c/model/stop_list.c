#include "model/stop_list.h"

#include <string.h>

static void copy_text(char *dst, size_t size, const char *src, size_t src_len) {
  const size_t n = src_len < size - 1 ? src_len : size - 1;
  memcpy(dst, src, n);
  dst[n] = '\0';
}

static size_t bounded_len(const char *s, size_t max) {
  size_t n = 0;
  while (n < max && s[n] != '\0') {
    n++;
  }
  return n;
}

void stop_list_init(StopList *list) {
  memset(list, 0, sizeof *list);
}

bool stop_list_add(StopList *list, const char *code, const char *name, uint16_t meters) {
  if (list->count >= MAX_LIST_STOPS) {
    return false;
  }
  StopListEntry *e = &list->entries[list->count++];
  code = code ? code : "";
  name = name ? name : "";
  copy_text(e->code, sizeof e->code, code, bounded_len(code, sizeof e->code));
  copy_text(e->name, sizeof e->name, name, bounded_len(name, sizeof e->name));
  e->meters = meters;
  return true;
}

void stop_list_set_note(StopList *list, const char *note) {
  note = note ? note : "";
  copy_text(list->note, sizeof list->note, note, bounded_len(note, sizeof list->note));
}

// Checks the whole layout before changing anything.
static bool valid(const uint8_t *data, size_t len) {
  if (data == NULL || len < 1 || data[0] > MAX_LIST_STOPS) {
    return false;
  }
  size_t n = 1;
  for (int i = 0; i < data[0]; i++) {
    if (n + 8 > len || data[n + 7] > 31) {
      return false;
    }
    n += 8 + data[n + 7];
  }
  return n == len;
}

bool stop_list_unpack(StopList *list, const uint8_t *data, size_t len) {
  list->count = 0;
  if (!valid(data, len)) {
    return false;
  }
  size_t n = 1;
  for (int i = 0; i < data[0]; i++) {
    StopListEntry *e = &list->entries[list->count++];
    copy_text(e->code, sizeof e->code, (const char *)data + n, 5);
    e->meters = (uint16_t)(data[n + 5] | data[n + 6] << 8);
    const size_t name_len = data[n + 7];
    copy_text(e->name, sizeof e->name, (const char *)data + n + 8, name_len);
    n += 8 + name_len;
  }
  return true;
}
