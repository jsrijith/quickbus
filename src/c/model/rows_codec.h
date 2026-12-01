// Unpacking a stop's buses from the bytes the phone sends (the Rows message
// key). The phone's side is packRows() in src/pkjs/protocol.js, and both are
// tested against tests/fixtures/rows_golden.hex, which documents the layout.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_rows_codec.c).

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "model/arrivals.h"

#define SERVICE_BYTES 5
#define BUS_BYTES 6  // 4-byte arrival time, 1-byte load, 1-byte type
#define ROW_BYTES (SERVICE_BYTES + ARRIVALS_PER_BUS * BUS_BYTES)
#define ROWS_MAX_BYTES (1 + MAX_BUS_ROWS * ROW_BYTES)

// Replaces `stop`'s rows with those in `data`, keeping its code and name.
// Returns false, leaving the stop with no rows, if `data` is malformed: the
// wrong length, too many rows, or a load or type out of range.
bool rows_unpack(StopArrivals *stop, const uint8_t *data, size_t len);

// Packs `stop`'s rows in the same layout. Returns the number of bytes written,
// or 0 if they don't fit in `size`.
size_t rows_pack(const StopArrivals *stop, uint8_t *out, size_t size);
