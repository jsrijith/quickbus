// Entering a 5-digit bus stop code with the watch buttons: the logic behind
// the digit picker, apart from any drawing.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_code_entry.c).

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CODE_DIGITS 5

typedef struct {
  uint8_t digits[CODE_DIGITS];
  int cursor;  // the digit being changed, 0..CODE_DIGITS-1
} CodeEntry;

// All zeros, on the first digit.
void code_entry_init(CodeEntry *e);

// Up and Down: change the current digit, wrapping 9 -> 0 and 0 -> 9.
void code_entry_up(CodeEntry *e);
void code_entry_down(CodeEntry *e);

// Select: move to the next digit. Returns true when the cursor was already on
// the last digit, meaning the code is complete. The cursor then stays there.
bool code_entry_next(CodeEntry *e);

// Back: move to the previous digit, keeping the digits. Returns false when the
// cursor was already on the first digit, meaning leave the picker.
bool code_entry_back(CodeEntry *e);

// Writes the code, such as "83139", cut to fit `size`, always ending in a NUL.
void code_entry_text(const CodeEntry *e, char *buf, size_t size);
