#pragma once

#include "services/label_printer.h"
#include "services/label_raster.h"

// ============================================================
//  RENDERING A LABEL ON THE SCALE
//
//  The scale draws the label itself, on an LVGL canvas in PSRAM
//  that nothing ever shows, and packs it into the raster the
//  printer takes. Its size is the loaded stock's, or for a print
//  bridge with rolls the loaded roll's in reading orientation
//  (labelPrinterLayout); the layout grows with it, see
//  services/label_layout_rules.h. No server is asked: the data is what the
//  scale already knows. The layout is the one FilaMan's
//  standard label settled on, and it uses the whole label: the
//  maker's name large at the top, a black band with the
//  material in white, the filament's name as the title, the
//  facts in small lines on the left, the QR code on the right,
//  under the facts when the roll is narrow. The test label is
//  the same layout with sample data, so a print says at once
//  whether the head, the size and the alignment are right.
// ============================================================

#define LABEL_LINE_LEN 48
#define LABEL_QR_LEN  128    // an 80-character server address plus the spool path

struct SpoolLabelData {
  int   id;
  char  name[LABEL_LINE_LEN];       // the filament, as the backend names it
  char  vendor[LABEL_LINE_LEN];
  char  material[LABEL_LINE_LEN];
  char  color[16];                  // hex or a name, whatever the backend gave
  char  date[12];                   // dd.mm.yyyy, empty when the backend has none
  bool  date_first_used;            // the first use; else the day it was added
  // Shown where the label has room for more than four lines, 0 or empty
  // where the backend has none.
  int   nozzle_c, bed_c;            // what the filament prints at
  int   net_g;                      // the filament's net weight
  int   spool_g;                    // the empty spool
  char  article[24];
};

// The test label for the printer's loaded stock. The raster is allocated in
// PSRAM; labelRasterFree() gives it back. False when there is no PSRAM for
// the canvas or the printer has no usable stock.
bool labelRenderTest(const LabelPrinterConfig& printer, LabelRaster* out);

// The calibration page: a ruler across the whole print row, numbered in the
// offset that would put the label's left edge there, and a frame where the
// scale takes the label to be now. Read the number at the label's left edge,
// or check that the frame sits evenly.
bool labelRenderCalibration(const LabelPrinterConfig& printer, LabelRaster* out);

// A spool's label, with a QR code carrying what the active backend's own
// scanner reads.
bool labelRenderSpool(const LabelPrinterConfig& printer, const SpoolLabelData& spool,
                      LabelRaster* out);

// A label drawn elsewhere (filament_to_bambuddy's own layout, see
// f2bFetchLabel), w by h dots, rows of (w + 7) / 8 bytes, a 1 bit black,
// placed in the middle of the loaded stock where that runs in the
// printer's row. Wider or longer
// than the stock is cut to it. False when the printer has no usable stock.
bool labelRasterFromBits(const LabelPrinterConfig& printer, const uint8_t* bits,
                         uint16_t w, uint16_t h, LabelRaster* out);

// What the QR code on a spool label carries for the active backend: the
// spool's page on Spoolman, FilaMan and BamBuddy, so a phone opens it.
void labelQrForSpool(int spool_id, char* out, size_t n);
