#include "model/rows_codec.h"

#include <string.h>

static uint32_t read_u32_le(const uint8_t *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

// Checks everything before changing anything, so a bad message never leaves
// a stop half-filled.
static bool valid(const uint8_t *data, size_t len) {
  if (data == NULL || len < 1) {
    return false;
  }
  const size_t rows = data[0];
  if (rows > MAX_BUS_ROWS || len != 1 + rows * ROW_BYTES) {
    return false;
  }
  for (size_t r = 0; r < rows; r++) {
    const uint8_t *bus = data + 1 + r * ROW_BYTES + SERVICE_BYTES;
    for (int i = 0; i < ARRIVALS_PER_BUS; i++, bus += BUS_BYTES) {
      if (bus[4] > BUS_LOAD_LIMITED || bus[5] > BUS_TYPE_BENDY) {
        return false;
      }
    }
  }
  return true;
}

// The length of `s`, looking at no more than `max` bytes (strnlen isn't C99).
static size_t bounded_len(const char *s, size_t max) {
  size_t n = 0;
  while (n < max && s[n] != '\0') {
    n++;
  }
  return n;
}

static void write_u32_le(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
  p[2] = (uint8_t)(v >> 16);
  p[3] = (uint8_t)(v >> 24);
}

size_t rows_pack(const StopArrivals *stop, uint8_t *out, size_t size) {
  const int rows = arrivals_count(stop);
  const size_t len = 1 + (size_t)rows * ROW_BYTES;
  if (len > size) {
    return 0;
  }
  memset(out, 0, len);
  out[0] = (uint8_t)rows;
  for (int r = 0; r < rows; r++) {
    const BusRow *row = arrivals_row(stop, r);
    uint8_t *p = out + 1 + (size_t)r * ROW_BYTES;
    memcpy(p, row->service, bounded_len(row->service, SERVICE_BYTES));
    p += SERVICE_BYTES;
    for (int i = 0; i < ARRIVALS_PER_BUS; i++, p += BUS_BYTES) {
      write_u32_le(p, (uint32_t)row->next[i]);
      p[4] = row->load[i];
      p[5] = row->type[i];
    }
  }
  return len;
}

bool rows_unpack(StopArrivals *stop, const uint8_t *data, size_t len) {
  arrivals_clear_rows(stop);
  if (!valid(data, len)) {
    return false;
  }

  for (size_t r = 0; r < data[0]; r++) {
    const uint8_t *p = data + 1 + r * ROW_BYTES;

    char service[SERVICE_BYTES + 1];
    memcpy(service, p, SERVICE_BYTES);
    service[SERVICE_BYTES] = '\0';
    BusRow *row = arrivals_add(stop, service);

    p += SERVICE_BYTES;
    for (int i = 0; i < ARRIVALS_PER_BUS; i++, p += BUS_BYTES) {
      row->next[i] = (time_t)read_u32_le(p);
      row->load[i] = p[4];
      row->type[i] = p[5];
    }
  }
  return true;
}
