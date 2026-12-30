#pragma once

#include <lvgl.h>
#include <stdint.h>

// ============================================================
//  QUESTION BOX
//
//  A modal box over the whole screen: a title line, a question, an optional
//  hint, and up to three answers - green on the left, neutral in the middle,
//  red on the right. The same shape as the AMS question, for the printer and
//  new-spool questions that do not need a countdown.
//
//  A tap only writes the answer into the caller's byte; the caller reads it
//  on its next loop pass and closes the box from there. Nothing is deleted
//  inside the event.
// ============================================================

enum QbAnswer : uint8_t { QB_NONE = 0, QB_LEFT, QB_MID, QB_RIGHT, QB_CLOSE };

// No button in that place. Not 0: that is a table string, STR_CANCEL.
#define QB_NO_BUTTON  (-1)

// Table strings for the buttons, or QB_NO_BUTTON. hint may be null. close adds
// a small cross in the corner that answers QB_CLOSE.
// The returned object is the full-screen scrim; free it with releaseScreen().
lv_obj_t* questionBoxCreate(const char* title, const char* question, const char* hint,
                            int left_str, int mid_str, int right_str,
                            volatile uint8_t* answer_out, bool close = false);
