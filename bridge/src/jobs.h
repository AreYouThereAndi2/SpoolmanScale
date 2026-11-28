#pragma once

// ============================================================
//  PRINT JOBS WITH A MEDIA PROFILE
//
//  /api/print/bitmap, /api/print/document (and its preview),
//  the test label and the gap detection. Everything ends in
//  TsplSink -> jobWrite(). Rows stream wherever they can; a
//  label that has to be turned (rotation 90/180/270) is laid
//  down in the flash scratch first and read back a column at a
//  time, since the heap cannot hold it (scratch.h).
// ============================================================

#include <Arduino.h>
#include <ArduinoJson.h>

#include "media.h"
#include "printer.h"
#include "raster.h"

// What a job answers. code 200 = printed.
struct JobReply {
  int         code = 200;
  const char* error = "";
  JobResult   result = { JOB_OK, 0, 0 };
  int         pages = 0;
  // For "too large" / "does not fit": the sizes involved, -1 = not set.
  int         layoutW = -1, layoutH = -1, needH = -1;
  int         width = 0, height = 0;   // the image / document, in dots
  char        detail[48] = "";         // "item 3: barcode data" and the like
};

// Puts the reply into a JSON answer (ok, error, sizes or bytes/ms).
void jobReplyJson(const JobReply& r, const MediaProfile& m, JsonObject o);

// The profile for a job: requested id ("" = the loaded roll). 0, 404
// ("unknown media") or 409 ("media mismatch").
int jobMedia(const String& requested, MediaProfile* out);

// ---- /api/print/bitmap, fed from the HTTP body as it arrives
// rawW/rawH: X-Width / X-Height (0 = the body is a PBM P4).
void bitmapStart(const MediaProfile& m, int copies, int rawW, int rawH, int contentLength);
void bitmapData(const uint8_t* data, size_t len);
void bitmapEnd();
void bitmapAbort();
const JobReply& bitmapReply();

// ---- /api/print/document: the body goes to flash as it arrives
void docBodyStart(int contentLength);
void docBodyData(const uint8_t* data, size_t len);
// False when the body could not be stored (reply says why).
bool docBodyEnd();
void docBodyAbort();
const JobReply& docBodyReply();

// Parses and lays out the stored body. On success the preview size is in
// outW/outH and the document stays prepared until docFinish().
// mediaQuery: ?media= ("" = the body's "media" or the loaded roll).
JobReply docPrepare(const String& mediaQuery, MediaProfile* m, int* outW, int* outH);
// The rows in reading orientation (the preview).
bool     docPreview(RowSink& sink);
JobReply docPrint();
void     docFinish();

// ---- the test label for a roll (rendered with the bridge's font)
JobReply jobTestLabel(const MediaProfile& m, const String& ip, const String& host);

// ---- gap detection: SIZE/GAP of the roll, then GAPDETECT; the printer's
// answer (if any) is logged and returned as hex.
JobReply jobCalibrate(const MediaProfile& m, String* replyHex, String* replyText);
