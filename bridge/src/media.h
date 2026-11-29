#pragma once

// ============================================================
//  MEDIA PROFILES ("Rollen") AND THE LOADED ROLL
//
//  Four built-ins (editable in part, resettable) and up to 16
//  custom profiles, each an NVS blob of its own. In RAM: the
//  built-ins and the ids of the custom ones; a custom profile is
//  read from NVS when it is needed (the heap is short).
// ============================================================

#include <Arduino.h>
#include <ArduinoJson.h>

#include "media_calc.h"

#define MEDIA_BUILTINS   4
#define MEDIA_CUSTOM_MAX 16
#define MEDIA_NAME_MAX   64     // bytes of UTF-8, at most 32 characters
#define MEDIA_DEFAULT_ID "typonos-50x30"

struct MediaProfile {
  char     id[25];
  char     name[MEDIA_NAME_MAX + 1];
  uint8_t  kind;          // MediaKind
  uint16_t width10;       // tenths of a mm
  uint16_t length10;      // label only
  uint16_t gap10;         // label only
  uint8_t  density;       // 0..15
  uint8_t  speed;         // 0 = printer default
  uint16_t rotation;      // 0, 90, 180, 270
  int16_t  xOffset;       // -1 = centered
  uint16_t feed10;        // continuous only
  bool     builtin;
  // How the printer finds the next label (label only): the gap between
  // labels, or a black mark on the back. Up to 0.2.5 this byte was unused
  // ("handshake" up to 0.2.1).
  uint8_t  sensor;        // MediaSensor
  uint16_t mark10;        // black mark height, sensor "mark" only
  uint16_t markOffset10;  // extra feed after the mark, sensor "mark" only
};

enum MediaSensor : uint8_t { SENSOR_GAP = 0, SENSOR_MARK = 1 };
#define MEDIA_MARK_DEFAULT10 30

void mediaBegin();

bool mediaFind(const char* id, MediaProfile* out);
// All profiles in list order: built-ins first. False past the end.
bool mediaAt(int index, MediaProfile* out);

const char* mediaLoadedId();
bool        mediaLoaded(MediaProfile* out);
bool        mediaSetLoaded(const char* id);

MediaGeom mediaGeomOf(const MediaProfile& p);

void mediaToJson(const MediaProfile& p, JsonObject o);

// Applies the fields in "in" to p (create: a new custom profile). Returns
// 0, or an HTTP status with "error" and "field" set for the answer.
int mediaApplyJson(MediaProfile& p, JsonObjectConst in, bool create, const char** error, const char** field);

// Stores a new custom profile (id empty: derived from the name). 0, 409
// ("exists", "too many") or 507 (NVS full).
int  mediaCreate(MediaProfile& p, const char** error);
bool mediaUpdate(const MediaProfile& p);
// 0, 404, or 409 for a built-in.
int  mediaDelete(const char* id);
// 0, 404, or 409 for a custom profile.
int  mediaReset(const char* id, MediaProfile* out);
