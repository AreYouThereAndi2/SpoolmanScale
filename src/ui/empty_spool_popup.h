#pragma once

// The question after a weighing that leaves a spool empty: archive it and
// free its tag for the next spool, archive it only, or leave it.

// After a weight was written: `remaining_g` as it went to the server,
// `gross_g` what the pad read. Raises the question for the next loop pass
// when the loaded spool is empty; safe from anywhere.
void emptySpoolConsider(float remaining_g, float gross_g);

bool isEmptySpoolPopupOpen();
void closeEmptySpoolPopup();

// Shows the question and runs its answer. Called from appLoop().
void emptySpoolTick();
