// The digit picker for Search by code. Up and Down change the selected
// digit (hold to repeat), Select moves on, and Back steps back a digit,
// leaving on the first one. Select on the last digit calls `on_done` with the
// code, such as "83139". The picker stays open underneath, so Back from the
// result comes back to it with the digits kept.

#pragma once

typedef void (*CodeEntryDoneHandler)(const char *code);

void code_entry_window_push(CodeEntryDoneHandler on_done);
