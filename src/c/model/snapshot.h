// The home screen saved as bytes, so the last times show at once on the next
// launch, before the phone answers. Pure: no <pebble.h>, so it is tested on
// the PC (tests/c/test_snapshot.c). storage/home_cache.c writes the bytes to
// the watch's storage.
//
// Layout (numbers little-endian):
//   1 byte    SNAPSHOT_VERSION
//   4 bytes   when it was saved, epoch seconds
//   1 byte    number of stops, 0..MAX_STOPS
//   then for each stop:
//     5 bytes   stop code, padded with zeros
//     1 byte    name length, then the name's bytes
//     the rows, as in rows_codec.h
// Notes aren't saved.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "model/rows_codec.h"
#include "model/stop_group.h"

#define SNAPSHOT_VERSION 1
#define SNAPSHOT_CODE_BYTES 5
#define SNAPSHOT_STOP_MAX_BYTES (SNAPSHOT_CODE_BYTES + 1 + 31 + ROWS_MAX_BYTES)
#define SNAPSHOT_MAX_BYTES (1 + 4 + 1 + MAX_STOPS * SNAPSHOT_STOP_MAX_BYTES)

// Packs `g` and when it was saved. Returns the number of bytes written, or 0
// if they don't fit in `size`.
size_t snapshot_pack(const StopGroup *g, time_t saved_at, uint8_t *out, size_t size);

// Restores `g` and `*saved_at`. Returns false, leaving `g` empty, if `data`
// is malformed or from another version.
bool snapshot_unpack(StopGroup *g, time_t *saved_at, const uint8_t *data, size_t len);
