#pragma once

#include <cctype>
#include <cstring>

// Whether "always write" may write the NTAG on the reader without asking
// (ui/spool_flow.cpp, upstream 21beab8 and 16d19c3). "Always" is about the
// scale's own records. A maker's record (Anycubic ACE, an OpenSpool record of
// eSun or Elegoo), one the scale cannot read, or one not read yet is asked
// about all the same; the question says the old content is lost. Only the
// decision before a write: nothing here touches the tag.

// What buildAce() writes as the SKU: "SM" and the spool id.
#define TAG_OWN_ACE_SKU "SM"

// Whether the scale wrote this record for a spool: an ACE record with the SKU
// "SM" and digits, an OpenSpool or FilaMan record with a spool id.
inline bool tagRecordIsOwn(const char* fmt, const char* sku, int spool_id) {
  if (fmt && strcmp(fmt, "ACE") == 0) {
    const size_t n = strlen(TAG_OWN_ACE_SKU);
    if (!sku || strncmp(sku, TAG_OWN_ACE_SKU, n) != 0 || !sku[n]) return false;
    for (const char* p = sku + n; *p; p++)
      if (!isdigit((unsigned char)*p)) return false;
    return true;
  }
  return spool_id > 0;
}

// has_uid: the reader still names the tag. is_ntag: a 7 byte UID, the only
// kind written. cache_is_this_tag: the cached read is of that very tag.
// fmt, sku, spool_id: what the cached read found ("blank", "unknown", "ACE",
// "OpenSpool", ...; "" when nothing was read).
inline bool tagAlwaysWriteAsks(bool has_uid, bool is_ntag, bool cache_is_this_tag,
                               const char* fmt, const char* sku, int spool_id) {
  // No UID any more (a weak tag, an unlink on the way): nothing says what
  // the tag holds.
  if (!has_uid) return true;
  if (!is_ntag) return false;
  if (!cache_is_this_tag || !fmt || !fmt[0]) return true;
  if (strcmp(fmt, "blank") == 0) return false;
  return !tagRecordIsOwn(fmt, sku, spool_id);
}
