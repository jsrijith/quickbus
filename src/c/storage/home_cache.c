#include "storage/home_cache.h"

#include <pebble.h>

#include "model/snapshot.h"

// The watch stores at most PERSIST_DATA_MAX_LENGTH (256) bytes per key, so the
// snapshot is split into chunks: KEY_LENGTH holds its total length, and
// KEY_FIRST_CHUNK onwards hold the bytes.
#define KEY_LENGTH 100
#define KEY_FIRST_CHUNK 101
#define CHUNK_BYTES PERSIST_DATA_MAX_LENGTH
#define MAX_CHUNKS ((SNAPSHOT_MAX_BYTES + CHUNK_BYTES - 1) / CHUNK_BYTES)

void home_cache_save(const StopGroup *g, time_t saved_at) {
  uint8_t *data = malloc(SNAPSHOT_MAX_BYTES);
  if (data == NULL) {
    return;
  }
  const size_t len = snapshot_pack(g, saved_at, data, SNAPSHOT_MAX_BYTES);
  if (len > 0) {
    // Remove the length first, so a save cut short reads as no save.
    persist_delete(KEY_LENGTH);
    for (size_t offset = 0, key = KEY_FIRST_CHUNK; offset < len; offset += CHUNK_BYTES, key++) {
      const size_t n = (len - offset < CHUNK_BYTES) ? len - offset : CHUNK_BYTES;
      persist_write_data(key, data + offset, n);
    }
    persist_write_int(KEY_LENGTH, (int32_t)len);
  }
  free(data);
}

bool home_cache_load(StopGroup *g, time_t *saved_at) {
  stop_group_init(g);
  const int32_t len = persist_exists(KEY_LENGTH) ? persist_read_int(KEY_LENGTH) : 0;
  if (len <= 0 || len > SNAPSHOT_MAX_BYTES) {
    return false;
  }
  uint8_t *data = malloc(SNAPSHOT_MAX_BYTES);
  if (data == NULL) {
    return false;
  }
  bool ok = true;
  for (int32_t offset = 0, key = KEY_FIRST_CHUNK; ok && offset < len; offset += CHUNK_BYTES, key++) {
    const int32_t n = (len - offset < CHUNK_BYTES) ? len - offset : CHUNK_BYTES;
    ok = persist_read_data(key, data + offset, n) == n;
  }
  ok = ok && snapshot_unpack(g, saved_at, data, (size_t)len);
  free(data);
  return ok;
}
