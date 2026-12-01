// The arrivals at one bus stop: what the main screen shows.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_arrivals.c).
//
// Arrival times are absolute (seconds since the epoch, UTC), not "minutes
// left", so the watch works out the minutes from its own clock and the screen
// stays right between fetches. 0 means no bus in that slot.

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define ARRIVALS_PER_BUS 3  // LTA gives the next 3 buses of each service
#define MAX_BUS_ROWS 16     // more services than any one stop has

// How full a bus is (LTA's Load field).
typedef enum {
  BUS_LOAD_UNKNOWN = 0,
  BUS_LOAD_SEATS,     // SEA: seats available
  BUS_LOAD_STANDING,  // SDA: standing available
  BUS_LOAD_LIMITED,   // LSD: limited standing
} BusLoad;

// What kind of bus it is (LTA's Type field).
typedef enum {
  BUS_TYPE_UNKNOWN = 0,
  BUS_TYPE_SINGLE,  // SD: single deck
  BUS_TYPE_DOUBLE,  // DD: double deck
  BUS_TYPE_BENDY,   // BD: bendy
} BusType;

// One service at the stop, such as "960e", and its next buses.
typedef struct {
  char service[6];  // longest real ones are 4 characters ("CT18", "960e")
  time_t next[ARRIVALS_PER_BUS];
  uint8_t load[ARRIVALS_PER_BUS];  // BusLoad
  uint8_t type[ARRIVALS_PER_BUS];  // BusType
} BusRow;

typedef struct {
  char stop_code[6];   // five digits, such as "83139"
  char stop_name[32];  // the name chosen in the phone's settings
  char note[32];       // a problem with this stop, such as "LTA didn't answer"; "" for none
  bool loading;        // being fetched again; its rows stay on screen meanwhile
  bool bookmarked;     // saved in Bookmarks (the stop screen shows a ribbon)
  BusRow rows[MAX_BUS_ROWS];
  int count;
} StopArrivals;

// Empties `a` and sets its stop. NULL strings become empty, and strings too
// long are cut short.
void arrivals_init(StopArrivals *a, const char *stop_code, const char *stop_name);

// Adds an empty row for `service` and returns it to fill in, or NULL when
// all MAX_BUS_ROWS are used.
BusRow *arrivals_add(StopArrivals *a, const char *service);

// Renames the stop, keeping its rows. Cut to fit.
void arrivals_set_name(StopArrivals *a, const char *name);

// Sets the problem line shown above the buses. NULL or "" for none; cut to fit.
void arrivals_set_note(StopArrivals *a, const char *note);

// Removes every row, keeping the stop's code, name and note.
void arrivals_clear_rows(StopArrivals *a);

int arrivals_count(const StopArrivals *a);

// A bus more than this long past its arrival time has gone.
#define BUS_GONE_AFTER_S 60

// The buses in `row` still to come at `now`: writes their indexes into
// `index`, in order, and returns how many. Gone buses and empty slots are
// left out, so the later buses move up.
int arrivals_upcoming(const BusRow *row, time_t now, int index[ARRIVALS_PER_BUS]);

// The row at `index`, or NULL when there is none.
const BusRow *arrivals_row(const StopArrivals *a, int index);
