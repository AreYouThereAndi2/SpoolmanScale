#pragma once

#include <cstring>

#include "services/tag_format_rules.h"

// Whether a chip that read as Bambu belongs to another spool than the one the
// second tag question is about (ui/second_tag_popup.cpp, upstream 6b25c1b).
// Both chips of one Bambu spool carry the same tray uuid, so two of them
// settle it - two spools of the same filament side by side included. With
// only one (the spool's first tag was no Bambu tag, or the new chip's uuid
// did not read), the chip's material, colour and maker against the spool's
// decide: data_differs is tagSpoolCompare(). Upstream on 23.11.2026: a Bambu
// "PLA Tough+" chip set down within the 30 s was linked to a PETG spool
// because nothing asked.
inline bool tag2BambuOtherSpool(const char* first_tray, const char* second_tray,
                                bool data_differs) {
  if (strlen(first_tray) == TAG_HEX_LEN_TRAY_UUID &&
      strlen(second_tray) == TAG_HEX_LEN_TRAY_UUID)
    return strcmp(first_tray, second_tray) != 0;
  return data_differs;
}
