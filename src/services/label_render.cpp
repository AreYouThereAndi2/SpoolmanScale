#include "services/label_render.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "app_config.h"
#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/backend.h"
#include "services/label_layout_rules.h"
#include "services/text_util.h"
#include "src/extra/libs/qrcode/qrcodegen.h"

// The fonts, from src/fonts/: the large ones are compiled in by their own
// guard and were unused until now. Only the sizes up to 24 have the French
// supplement behind them; a line the big ones cannot spell drops to 24.
LV_FONT_DECLARE(lv_font_montserrat_ext_36);
LV_FONT_DECLARE(lv_font_montserrat_ext_28);
LV_FONT_DECLARE(lv_font_montserrat_ext_24);
LV_FONT_DECLARE(lv_font_montserrat_ext_22);
LV_FONT_DECLARE(lv_font_montserrat_ext_20);
LV_FONT_DECLARE(lv_font_montserrat_ext_16);
LV_FONT_DECLARE(lv_font_montserrat_ext_14);

// The label's geometry in dots (203 dpi, 8 dots to the millimetre).
#define LR_MARGIN_PX       8    // 1 mm: the stock is never cut exactly
#define LR_GAP_PX          4    // between the blocks
// The blocks grow with the roll. 40 x 30 is the base; from LABEL_TALL_PX in
// both directions, or on a flat label from LABEL_SIDE_TALL_PX up, the band,
// the fonts and the fact lines take the larger sizes (label_layout_rules.h).
#define LR_BAND_H_PX      30    // the material band on the base size
#define LR_BAND_H_TALL_PX 40
#define LR_FACT_LINE_PX   22    // one fact line in the 16 px font
#define LR_FACT_LINE_TALL_PX 28 // one in the 20 px font
#define LR_FACTS_MIN_W   130    // the facts keep this much next to a code
#define LR_QR_MAX_PX     200    // 25 mm: larger reads no better
#define LR_QR_MIN_PX      64
// Extra stroke width of the small lines and the band. The large ones, the
// maker and the title, print without it: with it everything read a touch
// heavy, without it the small lines came out thin (Nikolai, 25.09.2026).
#define LR_BOLD_DOTS       1
#define LR_WRAP_ROWS       4    // what a wrapped paragraph is sized for
// A thermal head bleeds each dot a little, so a module under 3 dots (0.375 mm)
// fills in. And a reader needs white around the code: the standard asks for
// 4 modules, 2 is what most phones still take. The first test labels had
// neither - the code sat next to the text with whatever the rounding left -
// and did not read (25.09.2026).
#define LR_QR_MODULE_MIN   3
#define LR_QR_QUIET        4
#define LR_QR_QUIET_TIGHT  2
#define LR_QR_MAX_VERSION 10    // 57 modules: far more than a spool URL needs
#define LR_QR_GOOD_PX     96    // under this, smaller fact lines buy code size
#define LR_BLACK_BELOW   128    // brightness under which a canvas pixel prints
// Four on 50 x 30; a larger label shows the optional ones too.
#define LR_MAX_FACTS       8
// Between the text column and the code in its own column on a flat label.
#define LR_SIDE_GAP_PX    12
// The calibration page's ruler, in dots from the top of the label.
#define LC_NUM_Y          12    // the numbers' row, and the top of their ticks
#define LC_NUM_EVERY       4    // a number every 4 mm
#define LC_NUM_GAP         2    // from a tick to its number
#define LC_NUM_W          28    // "-12" in 16 px: the rest of the 4 mm to the next
#define LC_NUM_EXTRA       3    // numbers past where the edge can be, each side
#define LC_BASE_Y         44    // the ruler's line; the ticks stand on it
#define LC_BASE_PX         2
#define LC_TICK_PX         2
#define LC_TICK_MM         6    // every millimetre
#define LC_TICK_2MM       12    // every second one
#define LC_BOX_GAP        12    // from the ruler to the frame
#define LC_FRAME_PX        3
#define LC_TEXT_GAP       14    // from the frame's top to the first line

void labelRasterFree(LabelRaster* image) {
  if (!image) return;
  free(image->pixels);
  *image = LabelRaster{};
}

// The canvas, `box` of the label, into the raster of the whole label: black is
// anything darker than mid grey, and the label starts at dot x0 of the print
// row, where the stock runs.
static bool packCanvas(lv_obj_t* canvas, const LabelBox& box, uint16_t content_w, uint16_t h,
                       uint16_t row_w, uint16_t x0, LabelRaster* out) {
  const uint16_t row_bytes = (row_w + 7) / 8;
  const size_t length = size_t(row_bytes) * h;
  uint8_t* px = (uint8_t*)heap_caps_calloc(length, 1, MALLOC_CAP_SPIRAM);
  if (!px) { logSD("Label: no PSRAM for the raster"); return false; }
  for (uint16_t y = 0; y < box.h; y++) {
    uint8_t* row = px + size_t(box.y + y) * row_bytes;
    for (uint16_t x = 0; x < box.w; x++) {
      if (lv_color_brightness(lv_canvas_get_px(canvas, x, y)) < LR_BLACK_BELOW) {
        const uint16_t rx = x0 + box.x + x;
        row[rx / 8] |= 0x80 >> (rx % 8);
      }
    }
  }
  out->width = row_w;
  out->height = h;
  out->row_bytes = row_bytes;
  out->pixels = px;
  out->length = length;
  out->content_width = content_w;
  return labelRasterValid(*out);
}

// Whether the large fonts can spell a line: ASCII and the German letters they
// were generated with. Anything else has a glyph only in the sizes up to 24.
static bool bigFontCovers(const char* s) {
  for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
    if (*p < 0x80) continue;
    if (*p == 0xC3 && p[1]) {
      const unsigned char n = p[1];
      if (n == 0x84 || n == 0x96 || n == 0x9C || n == 0x9F || n == 0xA4 || n == 0xB6 || n == 0xBC) { p++; continue; }
    }
    return false;
  }
  return true;
}

static lv_coord_t boldFor(const lv_font_t* font) {
  return font->line_height > lv_font_montserrat_ext_24.line_height ? 0 : LR_BOLD_DOTS;
}

static lv_coord_t textWidth(const char* s, const lv_font_t* font) {
  return lv_txt_get_width(s, strlen(s), font, 0, LV_TEXT_FLAG_NONE);
}

// The largest of the fonts that fits the line into the width, the last one
// when none does; the line is then cut to it.
static const lv_font_t* fitFont(const char* text, lv_coord_t w,
                                const lv_font_t* const* fonts, int count) {
  const bool big_ok = bigFontCovers(text);
  for (int i = 0; i < count; i++) {
    if (!big_ok && fonts[i]->line_height > lv_font_montserrat_ext_24.line_height) continue;
    if (textWidth(text, fonts[i]) <= w) return fonts[i];
  }
  return fonts[count - 1];
}

// One line, cut to what the font really fits into the width, on a character
// boundary. Cut, never wrapped: a wrapped line would run into the next block.
static void drawLine(lv_obj_t* canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w,
                     const lv_font_t* font, lv_color_t color, lv_text_align_t align,
                     const char* text) {
  if (!text || !text[0]) return;
  const lv_coord_t bold = boldFor(font);
  char line[LABEL_LINE_LEN * 2 + 4];
  size_t budget = strlen(text);
  for (;;) {
    utf8Cut(text, budget, line, sizeof(line));
    const lv_coord_t used = textWidth(line, font) + bold;
    if (used <= w || budget == 0) break;
    const size_t next = (size_t)((uint32_t)budget * w / used);
    budget = next < budget ? next : budget - 1;
  }
  lv_draw_label_dsc_t dsc;
  lv_draw_label_dsc_init(&dsc);
  dsc.color = color;
  dsc.font = font;
  dsc.align = align;
  // Drawn once more a dot to the right: every stroke one dot wider. The
  // thermal head printed Montserrat's regular weight thin, and white text on
  // the material band came out grey because the black around it bled into
  // its strokes (Nikolai, 25.09.2026). The same pass widens those too.
  for (lv_coord_t dx = 0; dx <= bold; dx++)
    lv_canvas_draw_text(canvas, x + dx, y, w - bold, &dsc, line);
}

// A paragraph, wrapped by LVGL into the width. Returns its height.
static lv_coord_t paragraphHeight(const char* text, const lv_font_t* font, lv_coord_t w) {
  lv_point_t size;
  lv_txt_get_size(&size, text, font, 0, 0, w - boldFor(font), LV_TEXT_FLAG_NONE);
  return size.y;
}

static void drawParagraph(lv_obj_t* canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w,
                          const lv_font_t* font, const char* text) {
  const lv_coord_t bold = boldFor(font);
  lv_draw_label_dsc_t dsc;
  lv_draw_label_dsc_init(&dsc);
  dsc.color = lv_color_black();
  dsc.font = font;
  for (lv_coord_t dx = 0; dx <= bold; dx++)
    lv_canvas_draw_text(canvas, x + dx, y, w - bold, &dsc, text);
}

static void fillRect(lv_obj_t* canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w,
                     lv_coord_t h, lv_color_t color) {
  lv_draw_rect_dsc_t dsc;
  lv_draw_rect_dsc_init(&dsc);
  dsc.bg_color = color;
  dsc.bg_opa = LV_OPA_COVER;
  dsc.border_width = 0;
  dsc.radius = 0;
  lv_canvas_draw_rect(canvas, x, y, w, h, &dsc);
}

// How a code sits in its box: the quiet zone and the dots per module.
struct QrFit { int quiet; int scale; };

// Whole dots per module for a code of `size` modules in `box` dots: the full
// quiet zone where it fits, the tight one where not. False when even that
// leaves a module under the minimum.
static bool qrFit(int size, lv_coord_t box, QrFit* f) {
  f->quiet = LR_QR_QUIET;
  f->scale = box / (size + 2 * f->quiet);
  if (f->scale < LR_QR_MODULE_MIN) {
    f->quiet = LR_QR_QUIET_TIGHT;
    f->scale = box / (size + 2 * f->quiet);
  }
  return f->scale >= LR_QR_MODULE_MIN;
}

// Encodes `text` into `qr` at `ecc` or above (qrcodegen raises it where the
// version has room) and fits it into `box`. False when it does not encode or
// fit; qr[0] is 0 when it did not even encode.
static bool qrEncodeFit(const char* text, qrcodegen_Ecc ecc, lv_coord_t box, uint8_t* qr,
                        QrFit* f) {
  uint8_t tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(LR_QR_MAX_VERSION)];
  if (!qrcodegen_encodeText(text, tmp, qr, ecc, 1, LR_QR_MAX_VERSION, qrcodegen_Mask_AUTO, true))
    return false;
  return qrFit(qrcodegen_getSize(qr), box, f);
}

// The code, drawn module by module into a box of box x box dots at x, y:
// whole dots per module, the quiet zone inside the box and white, the rest
// centred. Returns the edge length used, 0 when it does not fit readably.
// With no canvas it only measures.
//
// Medium error correction first, low where medium does not fit (upstream
// 711f3cb). A spool page on a public name, 44 characters, is two over what
// version 3 holds at medium, so it took version 4 at 111 dots where a label's
// text column left 110, and the code went missing from the label. At low the
// same address is version 3 again. The measuring call and the drawing call
// choose alike, because the drawing box is the measured edge.
static lv_coord_t drawQr(lv_obj_t* canvas, lv_coord_t x, lv_coord_t y,
                         lv_coord_t box, const char* text) {
  uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(LR_QR_MAX_VERSION)];
  qr[0] = 0;
  QrFit fit{};
  if (!qrEncodeFit(text, qrcodegen_Ecc_MEDIUM, box, qr, &fit) &&
      !qrEncodeFit(text, qrcodegen_Ecc_LOW, box, qr, &fit)) {
    if (qr[0] == 0) logSDf("Label: QR does not fit version %d: %s", LR_QR_MAX_VERSION, text);
    else logSDf("Label: QR of %d modules does not fit %d dots", qrcodegen_getSize(qr), (int)box);
    return 0;
  }
  const int size = qrcodegen_getSize(qr);
  const int quiet = fit.quiet;
  const int scale = fit.scale;
  const lv_coord_t total = (size + 2 * quiet) * scale;
  if (!canvas) return total;
  const lv_coord_t ox = x + (box - total) / 2;
  const lv_coord_t oy = y + (box - total) / 2;
  fillRect(canvas, ox, oy, total, total, lv_color_white());
  const lv_coord_t mx = ox + quiet * scale;
  const lv_coord_t my = oy + quiet * scale;
  for (int r = 0; r < size; r++) {
    // A run of dark modules is one rectangle rather than one each.
    for (int c = 0; c < size; ) {
      if (!qrcodegen_getModule(qr, c, r)) { c++; continue; }
      int run = 1;
      while (c + run < size && qrcodegen_getModule(qr, c + run, r)) run++;
      fillRect(canvas, mx + c * scale, my + r * scale, run * scale, scale, lv_color_black());
      c += run;
    }
  }
  logSDf("Label: QR %d modules, %d dots each, quiet %d, %d dots", size, scale, quiet, (int)total);
  return total;
}

// The header: the maker as large as the width carries, the material white
// on a black band, the filament's name as the title, all centred in the
// column at x, w wide. Returns the first row under it.
static lv_coord_t drawHeader(lv_obj_t* canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w,
                             const SpoolLabelData& d, const LabelShape& shape) {
  const bool tall = shape.tall;
  const int small = shape.small;
  const lv_color_t black = lv_color_black();
  const lv_color_t white = lv_color_white();
  if (d.vendor[0]) {
    static const lv_font_t* const base[] = { &lv_font_montserrat_ext_36, &lv_font_montserrat_ext_28, &lv_font_montserrat_ext_24 };
    // No 44 px on the larger sizes: that one line cost 85 KB of flash.
    const lv_font_t* f = fitFont(d.vendor, w, base + small, 3 - small);
    drawLine(canvas, x, y, w, f, black, LV_TEXT_ALIGN_CENTER, d.vendor);
    y += f->line_height + LR_GAP_PX;
  }
  if (d.material[0]) {
    const lv_coord_t band_h = tall ? LR_BAND_H_TALL_PX : LR_BAND_H_PX;
    fillRect(canvas, x, y, w, band_h, black);
    const lv_font_t* f = tall ? &lv_font_montserrat_ext_28 : &lv_font_montserrat_ext_22;
    drawLine(canvas, x, y + (band_h - f->line_height) / 2, w, f, white,
             LV_TEXT_ALIGN_CENTER, d.material);
    y += band_h + LR_GAP_PX;
  }
  if (d.name[0]) {
    static const lv_font_t* const base[] = { &lv_font_montserrat_ext_28, &lv_font_montserrat_ext_24, &lv_font_montserrat_ext_20 };
    static const lv_font_t* const big[]  = { &lv_font_montserrat_ext_36, &lv_font_montserrat_ext_28, &lv_font_montserrat_ext_24, &lv_font_montserrat_ext_20 };
    const lv_font_t* f = tall ? fitFont(d.name, w, big, 4) : fitFont(d.name, w, base + small, 3 - small);
    drawLine(canvas, x, y, w, f, black, LV_TEXT_ALIGN_CENTER, d.name);
    y += f->line_height + LR_GAP_PX;
  }
  return y;
}

// The fact lines a label shows: the ones it always has, and on a label with
// room (LabelShape.roomy) the optional ones, which go first, last one first,
// when the room runs out.
struct FactLines {
  const char* text[LR_MAX_FACTS];
  bool optional[LR_MAX_FACTS];
  int n;
};

static int optionalCount(const FactLines& f) {
  int k = 0;
  for (int i = 0; i < f.n; i++) k += f.optional[i] ? 1 : 0;
  return k;
}

static bool dropLastOptional(FactLines* f) {
  for (int i = f->n - 1; i >= 0; i--) {
    if (!f->optional[i]) continue;
    for (int j = i; j + 1 < f->n; j++) {
      f->text[j] = f->text[j + 1];
      f->optional[j] = f->optional[j + 1];
    }
    f->n--;
    return true;
  }
  return false;
}

// Where the code goes in the stacked layout and how large it comes out,
// for `rows` fact lines under a header that ends at facts_top.
struct StackPlan {
  lv_coord_t qr;
  bool beside;
  const lv_font_t* font;
  lv_coord_t line;
};

static StackPlan planStack(lv_coord_t W, lv_coord_t avail_h, int rows, bool tall,
                           bool portrait) {
  StackPlan p{};
  p.font = tall ? &lv_font_montserrat_ext_20 : &lv_font_montserrat_ext_16;
  p.line = tall ? LR_FACT_LINE_TALL_PX : LR_FACT_LINE_PX;
  // The code goes where it comes out larger: next to the facts on a wide
  // label, under them on a tall one, and it takes all the height it gets.
  // When that leaves it small, the fact lines step down a size first. Where
  // both come out at the cap, a portrait label puts it under the lines,
  // which then get the whole width.
  for (int pass = 0; pass < 2; pass++) {
    lv_coord_t qr_beside = W - LR_FACTS_MIN_W - LR_GAP_PX;
    if (qr_beside > avail_h) qr_beside = avail_h;
    lv_coord_t qr_below = avail_h - rows * p.line - LR_GAP_PX;
    if (qr_below > W) qr_below = W;
    if (qr_beside > LR_QR_MAX_PX) qr_beside = LR_QR_MAX_PX;
    if (qr_below > LR_QR_MAX_PX) qr_below = LR_QR_MAX_PX;
    p.beside = qr_beside > qr_below || (qr_beside == qr_below && !portrait);
    p.qr = p.beside ? qr_beside : qr_below;
    if (p.qr >= LR_QR_GOOD_PX || p.font == &lv_font_montserrat_ext_16) break;
    p.font = &lv_font_montserrat_ext_16;
    p.line = LR_FACT_LINE_PX;
  }
  return p;
}

// The one layout every label uses, at the size of the loaded stock or roll
// (labelPrinterLayout). The header is the maker, the material and the name
// from `d`; under it the fact lines in small type next to the code, or, with
// `wrap`, the first line as one paragraph wrapped into that column. On a
// long flat label (a Dymo 99012 read landscape) the code stands in its own
// column on the right at full height and everything else beside it.
//
// Drawn in `box` of the label. *coded says whether the code is on it.
static bool renderLabelIn(const LabelLayout& L, const LabelBox& box, const SpoolLabelData& d,
                          const FactLines& lines_in, bool wrap,
                          const char* qr_text, const char* what, LabelRaster* out, bool* coded) {
  const uint16_t content_w = box.w;
  const uint16_t h = box.h;
  const uint16_t row_w = L.row_w;
  const LabelShape shape = box.shape;
  FactLines lines = lines_in;
  if (!shape.roomy) while (dropLastOptional(&lines)) {}

  const size_t buf_bytes = LV_CANVAS_BUF_SIZE_TRUE_COLOR(content_w, h);
  void* buf = heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM);
  if (!buf) { logSD("Label: no PSRAM for the canvas"); return false; }

  // An unloaded screen as the parent: the canvas and the QR code exist only
  // to be read back; nothing draws them, and the delete at the end takes
  // both. lv_scr_load() is never called.
  lv_obj_t* parent = lv_obj_create(NULL);
  lv_obj_t* canvas = lv_canvas_create(parent);
  lv_canvas_set_buffer(canvas, buf, content_w, h, LV_IMG_CF_TRUE_COLOR);
  lv_canvas_fill_bg(canvas, lv_color_white(), LV_OPA_COVER);

  const lv_color_t black = lv_color_black();
  const lv_coord_t M = LR_MARGIN_PX;
  const lv_coord_t W = content_w - 2 * M;
  // The larger sizes need room both ways: a 30 x 40 is tall but narrow, and
  // there the header blocks would eat what the code needs.
  const bool tall = shape.tall;
  const bool has_qr = qr_text && qr_text[0];
  lv_coord_t qr = 0, code = 0;
  bool beside = true;

  if (shape.side) {
    // The code first: it takes the height, the rest takes what is left.
    qr = h - 2 * M;
    if (qr > LR_QR_MAX_PX) qr = LR_QR_MAX_PX;
    if (qr > W / 3) qr = W / 3;
    code = has_qr && qr >= LR_QR_MIN_PX ? drawQr(nullptr, 0, 0, qr, qr_text) : 0;
    const lv_coord_t TW = code ? W - code - LR_SIDE_GAP_PX : W;
    const lv_coord_t top = drawHeader(canvas, M, M, TW, d, shape);
    const lv_coord_t avail_h = h - M - top;
    const lv_font_t* fact_font = tall ? &lv_font_montserrat_ext_20 : &lv_font_montserrat_ext_16;
    const lv_coord_t fact_line = tall ? LR_FACT_LINE_TALL_PX : LR_FACT_LINE_PX;
    if (wrap && lines.n > 0) {
      lv_coord_t text_h = paragraphHeight(lines.text[0], fact_font, TW);
      if (text_h > avail_h) {
        fact_font = &lv_font_montserrat_ext_14;
        text_h = paragraphHeight(lines.text[0], fact_font, TW);
      }
      const lv_coord_t py = text_h < avail_h ? top + (avail_h - text_h) / 2 : top;
      drawParagraph(canvas, M, py, TW, fact_font, lines.text[0]);
    } else {
      while (lines.n * fact_line > avail_h && dropLastOptional(&lines)) {}
      int rows = lines.n;
      while (rows > 0 && rows * fact_line > avail_h) rows--;
      const lv_coord_t block = rows * fact_line;
      const lv_coord_t fy = top + (avail_h - block) / 2;
      for (int i = 0; i < rows; i++)
        drawLine(canvas, M, fy + i * fact_line, TW, fact_font, black, LV_TEXT_ALIGN_LEFT,
                 lines.text[i]);
    }
    if (code) drawQr(canvas, content_w - M - code, (h - code) / 2, code, qr_text);
  } else {
    const lv_coord_t facts_top = drawHeader(canvas, M, M, W, d, shape);
    const lv_coord_t avail_h = h - M - facts_top;
    const bool portrait = h > content_w;
    StackPlan plan = planStack(W, avail_h, wrap ? LR_WRAP_ROWS : lines.n, tall, portrait);
    if (!wrap && optionalCount(lines)) {
      // The extra lines never cost the code size it has without them, and
      // they have to fit.
      FactLines core = lines;
      while (dropLastOptional(&core)) {}
      const StackPlan base = planStack(W, avail_h, core.n, tall, portrait);
      while ((plan.qr < base.qr || lines.n * plan.line > avail_h) && dropLastOptional(&lines))
        plan = planStack(W, avail_h, lines.n, tall, portrait);
    }
    const int rows = wrap ? LR_WRAP_ROWS : lines.n;
    qr = plan.qr;
    beside = plan.beside;
    const lv_font_t* fact_font = plan.font;
    const lv_coord_t fact_line = plan.line;
    bool with_qr = qr >= LR_QR_MIN_PX && has_qr;
    // The code comes out in whole dots per module and is mostly smaller than its
    // box: the text column reaches to the code, not to the box, which gave a
    // date line on 40 x 30 the room it was cut short of.
    code = with_qr ? drawQr(nullptr, 0, 0, qr, qr_text) : 0;
    if (!code) with_qr = false;
    const lv_coord_t facts_w = (beside && with_qr) ? W - code - LR_GAP_PX : W;
    lv_coord_t text_h = rows * fact_line;
    if (wrap && lines.n > 0) {
      // One size down when the paragraph does not fit the height next to the code.
      text_h = paragraphHeight(lines.text[0], fact_font, facts_w);
      if (text_h > avail_h) {
        fact_font = &lv_font_montserrat_ext_14;
        text_h = paragraphHeight(lines.text[0], fact_font, facts_w);
      }
      const lv_coord_t py = beside && text_h < avail_h ? facts_top + (avail_h - text_h) / 2 : facts_top;
      drawParagraph(canvas, M, py, facts_w, fact_font, lines.text[0]);
    } else {
      // Next to the code the lines stand in the middle of the height they share.
      const lv_coord_t block = lines.n * fact_line;
      const lv_coord_t fy = beside && block < avail_h ? facts_top + (avail_h - block) / 2 : facts_top;
      for (int i = 0; i < lines.n; i++)
        drawLine(canvas, M, fy + i * fact_line, facts_w, fact_font,
                 black, LV_TEXT_ALIGN_LEFT, lines.text[i]);
    }
    if (with_qr) {
      const lv_coord_t qx = beside ? content_w - M - code : M + (W - code) / 2;
      const lv_coord_t qy = beside ? facts_top + (avail_h - code) / 2 : facts_top + text_h + LR_GAP_PX;
      drawQr(canvas, qx, qy, code, qr_text);
    } else {
      code = 0;
    }
  }

  const uint16_t x0 = L.x0;
  const bool ok = packCanvas(canvas, box, L.content_w, L.height, row_w, x0, out);
  lv_obj_del(parent);
  heap_caps_free(buf);
  *coded = code > 0;
  logSDf("Label: %s %ux%u at dot %u of a %u dot row, qr=%d %s, %d lines%s, %s", what,
         (unsigned)content_w, (unsigned)h, (unsigned)x0, (unsigned)row_w, (int)code,
         shape.side ? "side" : beside ? "beside" : "below", lines.n, tall ? ", large" : "",
         ok ? "ok" : "failed");
  return ok;
}

static bool renderLabel(const LabelPrinterConfig& printer, const SpoolLabelData& d,
                        const FactLines& lines, bool wrap,
                        const char* qr_text, const char* what, LabelRaster* out) {
  if (!out) return false;
  *out = LabelRaster{};
  LabelLayout L;
  if (!labelPrinterLayout(printer, &L)) return false;
  const LabelBox box = labelFitBox(L.content_w, L.height, printer.fit);
  const LabelBox full = labelFitBox(L.content_w, L.height, LABEL_FIT_FILL);
  bool coded = false;
  bool ok = renderLabelIn(L, box, d, lines, wrap, qr_text, what, out, &coded);
  // A long address makes a large code. Where it does not fit the smaller
  // print, the whole label is worth more than a label without a code.
  if (ok && !coded && qr_text && qr_text[0] && (box.w < full.w || box.h < full.h)) {
    labelRasterFree(out);
    ok = renderLabelIn(L, full, d, lines, wrap, qr_text, what, out, &coded);
  }
  return ok;
}

bool labelRenderTest(const LabelPrinterConfig& printer, LabelRaster* out) {
  // Says what it is at a glance: the project on top, "test print" in the
  // band, the printer, the stock and the build as the title, and next to the
  // code to Ko-fi one sentence about it (Nikolai, 25.09.2026).
  SpoolLabelData d{};
  snprintf(d.vendor, sizeof(d.vendor), "SpoolmanScale");
  copyT(d.material, sizeof(d.material), STR_LBL_TEST_BAND);
  // The build, as short as it can be said: "beta.79" of a pre-release, the
  // whole version of a release.
  const char* dash = strrchr(FW_VERSION, '-');
  snprintf(d.name, sizeof(d.name), "%s  %ux%u  %s", labelPrinterProfile(printer.model).name,
           (unsigned)printer.media_width_mm, (unsigned)printer.media_length_mm,
           dash ? dash + 1 : FW_VERSION);
  // The size in effect: the bridge's roll by name, else the stock.
  if (printer.layout_w)
    snprintf(d.name, sizeof(d.name), "%s  %ux%u mm  %s", labelPrinterProfile(printer.model).name,
             (unsigned)(printer.layout_w / LABEL_DOTS_PER_MM),
             (unsigned)(printer.layout_h / LABEL_DOTS_PER_MM), dash ? dash + 1 : FW_VERSION);
  FactLines lines{};
  lines.text[lines.n++] = T(STR_LBL_TEST_DONATE);
  return renderLabel(printer, d, lines, true, "https://" DONATION_URL, "test", out);
}

bool labelRenderCalibration(const LabelPrinterConfig& printer, LabelRaster* out) {
  if (!out) return false;
  *out = LabelRaster{};
  LabelLayout L;
  if (!labelPrinterLayout(printer, &L)) return false;
  const uint16_t content_w = L.content_w;
  const uint16_t h = L.height;
  const uint16_t row_w = L.row_w;

  // The whole row, not just the label: the ruler has to run under the roll
  // wherever it sits.
  const size_t buf_bytes = LV_CANVAS_BUF_SIZE_TRUE_COLOR(row_w, h);
  void* buf = heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM);
  if (!buf) { logSD("Label: no PSRAM for the canvas"); return false; }
  lv_obj_t* parent = lv_obj_create(NULL);
  lv_obj_t* canvas = lv_canvas_create(parent);
  lv_canvas_set_buffer(canvas, buf, row_w, h, LV_IMG_CF_TRUE_COLOR);
  lv_canvas_fill_bg(canvas, lv_color_white(), LV_OPA_COVER);
  const lv_color_t black = lv_color_black();

  int16_t lo;
  labelPrinterOffsetRange(printer, &lo, nullptr);
  const lv_coord_t centre = -lo;          // the label's first dot at offset 0
  const lv_coord_t x = labelPrinterContentX(printer);
  const int16_t offset = labelPrinterOffset(printer);

  // The ruler across the row, in millimetres of offset, read like any
  // ruler: a tick every millimetre, a longer one every second, and every
  // fourth a number right of a tick that reaches up to it. So the number
  // at the label's left edge is still whole: that is the offset. Numbers
  // where the left edge can be and three more each side, in case a roll sits
  // further out than the head suggests (Nikolai, 30.09.2026); past that the
  // row has ticks alone, and "+48" would not fit the 4 mm anyway.
  int16_t lo_n, hi;
  labelPrinterOffsetRange(printer, &lo_n, &hi);
  const lv_coord_t extra = LC_NUM_EXTRA * LC_NUM_EVERY * labelPrinterDotsForMm(1);
  const lv_coord_t per_mm = labelPrinterDotsForMm(1);
  const lv_font_t* num_font = &lv_font_montserrat_ext_16;
  fillRect(canvas, 0, LC_BASE_Y, row_w, LC_BASE_PX, black);
  for (lv_coord_t d = centre % per_mm; d < row_w; d += per_mm) {
    const int v = (d - centre) / per_mm;
    if (v % LC_NUM_EVERY || d - centre > hi + extra || d - centre < lo_n - extra) {
      const lv_coord_t len = v % 2 ? LC_TICK_MM : LC_TICK_2MM;
      fillRect(canvas, d, LC_BASE_Y - len, LC_TICK_PX, len, black);
      continue;
    }
    fillRect(canvas, d, LC_NUM_Y, LC_TICK_PX, LC_BASE_Y - LC_NUM_Y, black);
    // No plus sign, as on any ruler: "+20" did not fit the 4 mm in 16 px.
    char num[8];
    snprintf(num, sizeof(num), "%d", v);
    drawLine(canvas, d + LC_TICK_PX + LC_NUM_GAP, LC_NUM_Y, LC_NUM_W, num_font, black,
             LV_TEXT_ALIGN_LEFT, num);
  }

  // The frame, under the ruler and 1 mm inside where the scale takes the
  // label to be: with the offset right, the same white shows left and right.
  const lv_coord_t M = LR_MARGIN_PX;
  const lv_coord_t F = LC_FRAME_PX;
  const lv_coord_t box_y = LC_BASE_Y + LC_BASE_PX + LC_BOX_GAP;
  const lv_coord_t box_h = h - M - box_y;
  if (box_h > 2 * F) {
    fillRect(canvas, x + M, box_y, content_w - 2 * M, F, black);
    fillRect(canvas, x + M, h - M - F, content_w - 2 * M, F, black);
    fillRect(canvas, x + M, box_y, F, box_h, black);
    fillRect(canvas, x + content_w - M - F, box_y, F, box_h, black);
  }

  // What to read off, and what was set when this was printed: the photo of
  // a calibration page says both.
  const lv_coord_t tx = x + M + F + LR_GAP_PX;
  const lv_coord_t tw = content_w - 2 * (M + F + LR_GAP_PX);
  const lv_coord_t ty = box_y + F + LC_TEXT_GAP;
  const lv_font_t* big = &lv_font_montserrat_ext_16;
  const lv_font_t* small = &lv_font_montserrat_ext_14;
  const int off_mm = (offset + (offset < 0 ? -per_mm / 2 : per_mm / 2)) / per_mm;
  // Each line only where it fits, so a flatter label keeps ruler and frame.
  const lv_coord_t bottom = h - M - F;
  lv_coord_t ly = ty;
  if (ly + big->line_height < bottom) {
    drawLine(canvas, tx, ly, tw, big, black, LV_TEXT_ALIGN_CENTER, T(STR_LBL_CAL_EDGE));
    ly += big->line_height + LR_GAP_PX;
  }
  if (ly + small->line_height < bottom) {
    drawLine(canvas, tx, ly, tw, small, black, LV_TEXT_ALIGN_CENTER, "SpoolmanScale");
    ly += small->line_height + LR_GAP_PX;
  }
  if (ly + small->line_height < bottom) {
    const char* dash = strrchr(FW_VERSION, '-');
    char info[LABEL_LINE_LEN];
    snprintf(info, sizeof(info), "%s  %ux%u  %s %s%d mm  %s",
             labelPrinterProfile(printer.model).name,
             (unsigned)(printer.layout_w ? printer.layout_w / LABEL_DOTS_PER_MM : printer.media_width_mm),
             (unsigned)(printer.layout_h ? printer.layout_h / LABEL_DOTS_PER_MM : printer.media_length_mm),
             T(STR_W_P_CAL_OFFSET), off_mm > 0 ? "+" : "",
             off_mm, dash ? dash + 1 : FW_VERSION);
    drawLine(canvas, tx, ly, tw, small, black, LV_TEXT_ALIGN_CENTER, info);
  }

  const bool ok = packCanvas(canvas, LabelBox{row_w, h, 0, 0, {}}, row_w, h, row_w, 0, out);
  // The label's width, for the check against the loaded stock; the rest of
  // the row carries the ruler on purpose.
  out->content_width = content_w;
  lv_obj_del(parent);
  heap_caps_free(buf);
  logSDf("Label: calibration %ux%u, label at dot %u, offset %d, %s", (unsigned)row_w,
         (unsigned)h, (unsigned)x, (int)offset, ok ? "ok" : "failed");
  return ok;
}

void labelQrForSpool(int spool_id, char* out, size_t n) {
  if (!out || !n) return;
  // FilaMan's label designer defaults its code to /spools/{id}; BamBuddy's
  // labels carry the inventory page. Spoolman's label dialog offers its tag
  // format or the spool page, and its scanner reads both; only the page
  // opens on a phone - "WEB+SPOOLMAN:S-239" left the iPhone with plain text
  // (Nikolai, 30.09.2026). The tag format stays for a scale with no address.
  const char* base = backendBaseUrl();
  if (backendIsFilaMan())       snprintf(out, n, "%s/spools/%d", base, spool_id);
  else if (backendIsBamBuddy()) snprintf(out, n, "%s/inventory?spool=%d", base, spool_id);
  else if (base[0] && strcmp(base, "http://") != 0) snprintf(out, n, "%s/spool/show/%d", base, spool_id);
  else                          snprintf(out, n, "WEB+SPOOLMAN:S-%d", spool_id);
}

// Whether a colour is six hex digits, which the label writes with its '#'.
static bool isHex6(const char* s) {
  if (strlen(s) != 6) return false;
  for (int i = 0; i < 6; i++)
    if (!isxdigit((unsigned char)s[i])) return false;
  return true;
}

// Takes the trademark, registered and copyright signs out of `s`, in place
// (upstream 9dce21e). No label font has them and they say nothing on a spool:
// "Panchroma(TM) Marble", with the sign, printed a box after the first word.
static void labelDropMarks(char* s) {
  if (!s) return;
  static const char* const MARKS[] = { "\xE2\x84\xA2", "\xC2\xAE", "\xC2\xA9" };
  char* out = s;
  for (const char* p = s; *p; ) {
    bool mark = false;
    for (const char* m : MARKS) {
      const size_t len = strlen(m);
      if (strncmp(p, m, len) == 0) { p += len; mark = true; break; }
    }
    if (!mark) *out++ = *p++;
  }
  *out = '\0';
}

bool labelRenderSpool(const LabelPrinterConfig& printer, const SpoolLabelData& in,
                      LabelRaster* out) {
  // The spool's texts as the label prints them: see labelDropMarks().
  SpoolLabelData spool = in;
  labelDropMarks(spool.vendor);
  labelDropMarks(spool.material);
  labelDropMarks(spool.name);
  char qr[LABEL_QR_LEN];
  labelQrForSpool(spool.id, qr, sizeof(qr));
  // What stays true for the spool's whole life: where it is kept, the colour
  // and when it came into use. The rest and the place change, and a label
  // that shows them is wrong a week later (Nikolai, 25.09.2026).
  // A larger label adds what stays as true: the temperatures to print at,
  // the filament's net weight, the empty spool's weight for the tare and
  // the article number, in that order, as far as the room goes.
  char facts[LR_MAX_FACTS][LABEL_LINE_LEN + 16];
  FactLines lines{};
  int n = 0;
  auto add = [&](bool optional) {
    lines.text[lines.n] = facts[n++];
    lines.optional[lines.n++] = optional;
  };
  snprintf(facts[n], sizeof(facts[0]), "%s  #%d", backendName(), spool.id);
  add(false);
  if (spool.color[0]) {
    snprintf(facts[n], sizeof(facts[0]), isHex6(spool.color) ? "%s  #%s" : "%s  %s",
             T(STR_LBL_L_COLOR), spool.color);
    add(false);
  }
  if (spool.date[0]) {
    snprintf(facts[n], sizeof(facts[0]), "%s  %s",
             T(spool.date_first_used ? STR_LBL_L_FIRST : STR_LBL_L_ADDED), spool.date);
    add(false);
  }
  if (spool.nozzle_c > 0) {
    if (spool.bed_c > 0)
      snprintf(facts[n], sizeof(facts[0]), "%s %d \xC2\xB0" "C  %s %d \xC2\xB0" "C",
               T(STR_LBL_L_NOZZLE), spool.nozzle_c, T(STR_LBL_L_BED), spool.bed_c);
    else
      snprintf(facts[n], sizeof(facts[0]), "%s %d \xC2\xB0" "C", T(STR_LBL_L_NOZZLE),
               spool.nozzle_c);
    add(true);
  }
  if (spool.net_g > 0) {
    snprintf(facts[n], sizeof(facts[0]), "%s  %d g", T(STR_LBL_L_NET), spool.net_g);
    add(true);
  }
  if (spool.spool_g > 0) {
    snprintf(facts[n], sizeof(facts[0]), "%s  %d g", T(STR_LBL_L_EMPTY), spool.spool_g);
    add(true);
  }
  if (spool.article[0]) {
    snprintf(facts[n], sizeof(facts[0]), "%s  %s", T(STR_LBL_ARTICLE_NO_SHORT), spool.article);
    add(true);
  }
  snprintf(facts[n], sizeof(facts[0]), "SpoolmanScale");
  add(false);
  return renderLabel(printer, spool, lines, false, qr, "spool", out);
}

bool labelRasterFromBits(const LabelPrinterConfig& printer, const uint8_t* bits,
                         uint16_t w, uint16_t h, LabelRaster* out) {
  if (!out || !bits) return false;
  *out = LabelRaster{};
  LabelLayout L;
  if (!labelPrinterLayout(printer, &L)) return false;
  const uint16_t content_w = L.content_w;
  const uint16_t label_h = L.height;
  const uint16_t row_w = L.row_w;
  const uint16_t cw = w < content_w ? w : content_w;
  const uint16_t ch = h < label_h ? h : label_h;
  const uint16_t row_bytes = (row_w + 7) / 8, src_bytes = (w + 7) / 8;
  const size_t length = size_t(row_bytes) * label_h;
  uint8_t* px = (uint8_t*)heap_caps_calloc(length, 1, MALLOC_CAP_SPIRAM);
  if (!px) { logSD("Label: no PSRAM for the raster"); return false; }
  const uint16_t x0 = L.x0 + (content_w - cw) / 2;
  const uint16_t y0 = (label_h - ch) / 2;
  for (uint16_t y = 0; y < ch; y++) {
    const uint8_t* src = bits + size_t(y) * src_bytes;
    uint8_t* row = px + size_t(y0 + y) * row_bytes;
    for (uint16_t x = 0; x < cw; x++) {
      if (src[x / 8] & (0x80 >> (x % 8))) {
        const uint16_t rx = x0 + x;
        if (rx < row_w) row[rx / 8] |= 0x80 >> (rx % 8);
      }
    }
  }
  out->width = row_w;
  out->height = label_h;
  out->row_bytes = row_bytes;
  out->pixels = px;
  out->length = length;
  out->content_width = content_w;
  logSDf("Label: drawn by filament_to_bambuddy, %ux%u at dot %u of a %u dot row",
         (unsigned)w, (unsigned)h, (unsigned)x0, (unsigned)row_w);
  return labelRasterValid(*out);
}
