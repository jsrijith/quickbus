// The home screen kept in the watch's own storage between launches, so the
// last times show at once on the next launch. The bytes are model/snapshot's;
// this file only reads and writes them.

#pragma once

#include <stdbool.h>
#include <time.h>

#include "model/stop_group.h"

// Saves `g`, stamped with `saved_at`. Call it when the app closes: the
// watch's storage is flash, so writing on every refresh would wear it.
void home_cache_save(const StopGroup *g, time_t saved_at);

// Restores the last saved home screen into `g`. Returns false, leaving `g`
// empty, when there is none or it can't be read.
bool home_cache_load(StopGroup *g, time_t *saved_at);
