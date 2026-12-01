#include "util/code_entry.h"

#include <string.h>

void code_entry_init(CodeEntry *e) {
  memset(e, 0, sizeof *e);
}

void code_entry_up(CodeEntry *e) {
  e->digits[e->cursor] = (uint8_t)((e->digits[e->cursor] + 1) % 10);
}

void code_entry_down(CodeEntry *e) {
  e->digits[e->cursor] = (uint8_t)((e->digits[e->cursor] + 9) % 10);
}

bool code_entry_next(CodeEntry *e) {
  if (e->cursor >= CODE_DIGITS - 1) {
    return true;
  }
  e->cursor++;
  return false;
}

bool code_entry_back(CodeEntry *e) {
  if (e->cursor == 0) {
    return false;
  }
  e->cursor--;
  return true;
}

void code_entry_text(const CodeEntry *e, char *buf, size_t size) {
  if (size == 0) {
    return;
  }
  size_t n = 0;
  for (; n < CODE_DIGITS && n + 1 < size; n++) {
    buf[n] = (char)('0' + e->digits[n]);
  }
  buf[n] = '\0';
}
