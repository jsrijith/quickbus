#include "model/snapshot.h"

#include <string.h>

// The length of `s`, looking at no more than `max` bytes (strnlen isn't C99).
static size_t bounded_len(const char *s, size_t max) {
  size_t n = 0;
  while (n < max && s[n] != '\0') {
    n++;
  }
  return n;
}

size_t snapshot_pack(const StopGroup *g, time_t saved_at, uint8_t *out, size_t size) {
  size_t n = 0;
  if (size < 6) {
    return 0;
  }
  const uint32_t t = (uint32_t)saved_at;
  out[n++] = SNAPSHOT_VERSION;
  out[n++] = (uint8_t)t;
  out[n++] = (uint8_t)(t >> 8);
  out[n++] = (uint8_t)(t >> 16);
  out[n++] = (uint8_t)(t >> 24);
  out[n++] = (uint8_t)stop_group_count(g);

  for (int s = 0; s < stop_group_count(g); s++) {
    const StopArrivals *stop = stop_group_stop(g, s);
    const size_t name_len = bounded_len(stop->stop_name, sizeof stop->stop_name - 1);
    if (n + SNAPSHOT_CODE_BYTES + 1 + name_len > size) {
      return 0;
    }
    memset(out + n, 0, SNAPSHOT_CODE_BYTES);
    memcpy(out + n, stop->stop_code, bounded_len(stop->stop_code, SNAPSHOT_CODE_BYTES));
    n += SNAPSHOT_CODE_BYTES;
    out[n++] = (uint8_t)name_len;
    memcpy(out + n, stop->stop_name, name_len);
    n += name_len;

    const size_t rows = rows_pack(stop, out + n, size - n);
    if (rows == 0) {
      return 0;
    }
    n += rows;
  }
  return n;
}

bool snapshot_unpack(StopGroup *g, time_t *saved_at, const uint8_t *data, size_t len) {
  stop_group_init(g);
  if (data == NULL || len < 6 || data[0] != SNAPSHOT_VERSION || data[5] > MAX_STOPS) {
    return false;
  }
  const time_t when = (time_t)((uint32_t)data[1] | (uint32_t)data[2] << 8 |
                               (uint32_t)data[3] << 16 | (uint32_t)data[4] << 24);
  const int stops = data[5];
  size_t n = 6;

  for (int s = 0; s < stops; s++) {
    if (n + SNAPSHOT_CODE_BYTES + 1 > len) {
      break;
    }
    char code[SNAPSHOT_CODE_BYTES + 1];
    memcpy(code, data + n, SNAPSHOT_CODE_BYTES);
    code[SNAPSHOT_CODE_BYTES] = '\0';
    n += SNAPSHOT_CODE_BYTES;

    const size_t name_len = data[n++];
    char name[32];
    if (name_len >= sizeof name || n + name_len + 1 > len) {
      break;
    }
    memcpy(name, data + n, name_len);
    name[name_len] = '\0';
    n += name_len;

    // The rows block's length comes from its own row count.
    const size_t rows_len = 1 + (size_t)data[n] * ROW_BYTES;
    StopArrivals *stop = stop_group_add(g, code, name);
    if (stop == NULL || n + rows_len > len || !rows_unpack(stop, data + n, rows_len)) {
      break;
    }
    n += rows_len;
    if (s == stops - 1 && n == len) {
      *saved_at = when;
      return true;
    }
  }

  if (stops == 0 && n == len) {
    *saved_at = when;
    return true;
  }
  stop_group_init(g);
  return false;
}
