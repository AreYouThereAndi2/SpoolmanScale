#include "empty_spool_popup.h"

#include <Arduino.h>
#include <lvgl.h>

#include "app/app_loop.h"
#include "app/app_state.h"
#include "hardware/sd_logger.h"
#include "services/auto_weight_state.h"
#include "services/backend_api.h"
#include "services/empty_spool_rules.h"
#include "services/server_reach.h"
#include "services/spool_cache.h"
#include "services/spoolman_actions.h"
#include "services/user_options.h"
#include "ui/main_screen_helpers.h"
#include "ui/more_info_screen.h"
#include "ui/question_box.h"
#include "ui/theme.h"
#include "ui_common.h"
#include "lang.h"

static lv_obj_t*        s_scr       = nullptr;
static volatile uint8_t s_answer    = QB_NONE;
static bool             s_due       = false;
static int              s_spool_id  = 0;
static float            s_remaining = 0.0f;
static float            s_gross     = 0.0f;

// What "not now" was said to.
static int   s_refused_id    = 0;
static float s_refused_gross = 0.0f;

void emptySpoolConsider(float remaining_g, float gross_g) {
  if (!g_empty_spool_ask || s_scr) return;
  if (!sm_found || sm_archived || sm_id <= 0) return;
  // A tag held to the reader without its spool is not an empty spool.
  if (autoWeightPadTooLight(gross_g, (float)sm_spool_weight)) return;
  if (!emptySpoolIsEmpty(remaining_g, (float)sm_spool_weight)) return;
  if (emptySpoolRefused(sm_id, gross_g, s_refused_id, s_refused_gross)) return;
  s_spool_id  = sm_id;
  s_remaining = remaining_g;
  s_gross     = gross_g;
  s_due       = true;
}

bool isEmptySpoolPopupOpen() { return s_scr != nullptr; }

void closeEmptySpoolPopup() {
  s_due    = false;
  s_answer = QB_NONE;
  releaseScreen(&s_scr);
}

static void show() {
  // Lifted or swapped in the pass between the weighing and now.
  if (!sm_found || sm_archived || sm_id != s_spool_id) return;
  char title[48], question[96];
  snprintf(title, sizeof(title), T(STR_EMPTY_TITLE), s_spool_id);
  snprintf(question, sizeof(question), T(STR_EMPTY_QUESTION), s_remaining);
  logSDf("Empty spool: asking about spool %d, %.0f g left", s_spool_id, s_remaining);
  s_scr = questionBoxCreate(title, question, T(STR_EMPTY_HINT), STR_EMPTY_ARCHIVE_FREE,
                            STR_EMPTY_ARCHIVE_ONLY, STR_EMPTY_NOT_NOW, &s_answer);
}

static void note(bool ok, int spool_id) {
  char buf[64];
  snprintf(buf, sizeof(buf), T(ok ? STR_EMPTY_DONE : STR_EMPTY_FAILED), spool_id);
  statusMessageShow(buf, ok ? UI_COL_GOOD : UI_COL_BAD_TEXT);
}

// The answer belongs to the spool that was asked about, whatever lies on the
// pad by now. The tag is freed only while that spool is still the loaded one
// and only once it is archived, so a failure never leaves an active spool
// without its tag. The tag itself is never locked: runUnlink() ends with the
// question whether to erase what is written on it.
static void archive(bool free_tag) {
  const int  spool_id = s_spool_id;
  const bool loaded   = sm_found && sm_id == spool_id;
  bool ok;
  if (loaded) {
    patchArchiveSpool();
    ok = sm_archived;
  } else {
    const int code = wifi_ok
      ? serverReachNote(backendPatchArchiveSpool(cfg_spoolman_base, spool_id), true) : -1;
    ok = backendWriteOk(code);
    logSDf("Empty spool: spool %d had left the screen, archived by id, HTTP %d", spool_id, code);
    if (ok) spoolCacheForget("empty spool archived");
  }
  if (ok) {
    appDropRemovalQuestions(spool_id);
    if (free_tag && loaded) requestSpoolUnlink(spool_id);
  }
  note(ok, spool_id);
}

void emptySpoolTick() {
  if (s_scr && s_answer != QB_NONE) {
    const uint8_t a = s_answer;
    closeEmptySpoolPopup();
    logSDf("Empty spool: answer %d for spool %d", (int)a, s_spool_id);
    if (a == QB_RIGHT) {
      s_refused_id    = s_spool_id;
      s_refused_gross = s_gross;
    } else {
      archive(a == QB_LEFT);
    }
    return;
  }
  // Waits for its turn behind any other question.
  if (s_due && !uiModalWaiting()) {
    s_due = false;
    show();
  }
}
