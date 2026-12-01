// The digit picker's logic: entering a 5-digit bus stop code with
// Up, Down, Select and Back.

#include "test.h"
#include "util/code_entry.h"

static const char *text(const CodeEntry *e) {
  static char buf[CODE_DIGITS + 1];
  code_entry_text(e, buf, sizeof buf);
  return buf;
}

static void test_starts_at_zeros_on_the_first_digit(void) {
  CodeEntry e;
  code_entry_init(&e);
  CHECK_STR(text(&e), "00000");
  CHECK_INT(e.cursor, 0);
}

static void test_up_and_down_wrap(void) {
  CodeEntry e;
  code_entry_init(&e);
  code_entry_down(&e);
  CHECK_STR(text(&e), "90000");
  code_entry_up(&e);
  CHECK_STR(text(&e), "00000");
  for (int i = 0; i < 9; i++) {
    code_entry_up(&e);
  }
  CHECK_STR(text(&e), "90000");
  code_entry_up(&e);
  CHECK_STR(text(&e), "00000");
}

static void test_select_moves_on_and_finishes_on_the_last_digit(void) {
  CodeEntry e;
  code_entry_init(&e);
  // 8 3 1 3 9: set a digit, then Select.
  const int digits[CODE_DIGITS] = {8, 3, 1, 3, 9};
  for (int d = 0; d < CODE_DIGITS; d++) {
    for (int i = 0; i < digits[d]; i++) {
      code_entry_up(&e);
    }
    const bool done = code_entry_next(&e);
    CHECK(done == (d == CODE_DIGITS - 1));
  }
  CHECK_STR(text(&e), "83139");
  CHECK_INT(e.cursor, CODE_DIGITS - 1);  // stays on the last digit
}

static void test_up_changes_only_the_current_digit(void) {
  CodeEntry e;
  code_entry_init(&e);
  code_entry_next(&e);
  code_entry_up(&e);
  CHECK_STR(text(&e), "01000");
}

static void test_back_steps_back_then_says_leave(void) {
  CodeEntry e;
  code_entry_init(&e);
  code_entry_next(&e);
  code_entry_next(&e);
  CHECK(code_entry_back(&e) == true);
  CHECK_INT(e.cursor, 1);
  CHECK(code_entry_back(&e) == true);
  CHECK_INT(e.cursor, 0);
  // On the first digit, Back means leave the picker.
  CHECK(code_entry_back(&e) == false);
  CHECK_INT(e.cursor, 0);
}

static void test_back_keeps_the_digits(void) {
  CodeEntry e;
  code_entry_init(&e);
  code_entry_up(&e);
  code_entry_next(&e);
  code_entry_back(&e);
  CHECK_STR(text(&e), "10000");
}

static void test_text_fits_a_small_buffer(void) {
  CodeEntry e;
  code_entry_init(&e);
  char small[3];
  code_entry_text(&e, small, sizeof small);
  CHECK_STR(small, "00");
}

int main(void) {
  test_starts_at_zeros_on_the_first_digit();
  test_up_and_down_wrap();
  test_select_moves_on_and_finishes_on_the_last_digit();
  test_up_changes_only_the_current_digit();
  test_back_steps_back_then_says_leave();
  test_back_keeps_the_digits();
  test_text_fits_a_small_buffer();
  return test_report();
}
