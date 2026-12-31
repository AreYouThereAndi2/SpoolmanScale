#include "ams_dry_remind.h"

#include <Arduino.h>
#include <string.h>

#include "app/app_state.h"
#include "hardware/psram_new.h"
#include "hardware/sd_logger.h"
#include "services/ams_dry_rules.h"
#include "services/ams_slots.h"
#include "services/backend.h"
#include "services/backend_api.h"
#include "services/print_end_rules.h"
#include "ui/ui_common.h"

uint8_t g_ams_dry_at = ADR_50;

namespace {

struct Work {
  AmsPrinterList printers;
  AmsSlotState   state;
  AmsDryWatch    watch;
};
Work*         s_w = nullptr;      // PSRAM, taken at the first look and kept
uint8_t       s_next = 0;         // printer of the round, 0 starts one
unsigned long s_at_ms = ADR_FIRST_MS;
AmsDryDue     s_due = {};

void readUnits(const AmsPrinter& p) {
  const AmsSlotState& st = s_w->state;
  const int percent = amsDryPercent(g_ams_dry_at);
  for (int i = 0; i < st.unit_count; i++) {
    const AmsSlotUnit& u = st.unit[i];
    if (u.is_ext) continue;
    AmsDryLook l = {};
    l.printer_id = p.id;
    l.ams_id     = u.ams_id;
    l.humidity   = u.humidity_is_level ? -1 : u.humidity;
    l.can_dry    = u.is_ht || u.model == AMS_MODEL_AMS_2_PRO;
    l.drying     = u.drying;
    l.printer_free = st.connected && st.state[0] && !printStateActive(st.state);
    for (int t = 0; t < u.tray_count; t++) l.holds_spool |= u.tray[t].exists;

    const bool open = s_due.printer_id == p.id && s_due.ams_id == u.ams_id;
    const bool say = amsDryLook(s_w->watch, l, percent, millis());
    if (open) {
      if (!amsDryStillDue(l, percent)) s_due.printer_id = 0;   // settled at the printer
      continue;
    }
    if (!say || s_due.printer_id) continue;
    s_due.printer_id = p.id;
    s_due.ams_id     = u.ams_id;
    s_due.humidity   = u.humidity;
    strlcpy(s_due.printer, p.name, sizeof(s_due.printer));
    strlcpy(s_due.unit, u.label, sizeof(s_due.unit));
    logSDf("AmsDry: printer %d unit %d at %d %%, reminder due", p.id, (int)u.ams_id,
           (int)u.humidity);
  }
}

}  // namespace

void amsDryRemindTick() {
  if (!wifi_ok || !backendIsBamBuddy()) return;
  if (!amsDryPercent(g_ams_dry_at)) {
    s_due.printer_id = 0;
    return;
  }
  const unsigned long now = millis();
  if ((long)(now - s_at_ms) < 0) return;
  // A request holds the touch panel, so a question somebody reads comes first.
  // The reminder itself is looked after: it goes once drying has started.
  if (uiModalWaiting() && !s_due.printer_id) return;
  if (!s_w && !(s_w = psramNew<Work>())) {
    s_at_ms = now + ADR_ROUND_MS;
    return;
  }
  if (s_next == 0) {
    if (backendListPrinters(s_w->printers, 3000) != 200 || !s_w->printers.count) {
      s_at_ms = now + ADR_ROUND_MS;
      return;
    }
  }
  const AmsPrinter& p = s_w->printers.p[s_next];
  if (backendGetAmsState(p.id, s_w->state, 3000) == 200) readUnits(p);
  if (++s_next >= s_w->printers.count) s_next = 0;
  s_at_ms = millis() + (s_next ? ADR_STEP_MS : ADR_ROUND_MS);
}

const AmsDryDue& amsDryRemindDue() { return s_due; }

void amsDryRemindAnswer(bool until_dry) {
  if (s_w && s_due.printer_id) {
    AmsDryUnit* u = amsDryUnit(s_w->watch, s_due.printer_id, s_due.ams_id, true);
    if (u) amsDryQuiet(*u, until_dry, millis());
  }
  s_due.printer_id = 0;
}
