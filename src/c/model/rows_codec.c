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
