"""Compile the bridge's pure drawing code (bridge/src: raster, media_calc,
text, barcode, doc, tspl, qrcodegen) with the host compiler and check it:
media sizes of the built-in rolls, PBM headers, the four rotations, UTF-8
and the font (umlauts, euro sign), word wrap, Code 128 and EAN-13 (decoded
here in Python against the standard tables), a document laid out and drawn
band by band, the TSPL a label and a long receipt turn into.

With an argument (a directory), the rendered receipt is also written there
as receipt.pbm to look at."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
src = root / "bridge" / "src"

source = r"""
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "media_calc.h"
#include "raster.h"
#include "text.h"
#include "barcode.h"
#include "doc.h"
#include "tspl.h"
#include "font_data.h"

static void bitsOut(const char* tag, const uint8_t* m, int n) {
  printf("%s ", tag);
  for (int i = 0; i < n; i++) putchar(dotGet(m, i) ? '1' : '0');
  putchar('\n');
}

struct Capture : RowSink {
  int w; std::vector<std::vector<uint8_t>> rows;
  explicit Capture(int w_) : w(w_) {}
  bool row(const uint8_t* b) override { rows.emplace_back(b, b + rowBytes(w)); return true; }
  bool at(int x, int y) const { return dotGet(rows[y].data(), x); }
};

static bool writeStr(const uint8_t* d, size_t n, void* ctx) {
  ((std::string*)ctx)->append((const char*)d, n);
  return true;
}

struct RamImage : DocImage {
  std::vector<uint8_t> px; int y = 0;
  bool rewind() override { y = 0; return true; }
  bool nextRow(uint8_t* r) override { memcpy(r, px.data() + (size_t)y++ * rowBytes(w), rowBytes(w)); return true; }
};

int main(int argc, char** argv) {
  // ---- media sizes (the spec's table)
  MediaGeom g = mediaGeom(MEDIA_LABEL, 500, 300, 0, -1);
  assert(g.printable_w == 384 && g.printable_h == 240 && g.layout_w == 384 && g.layout_h == 240 && g.x_offset == 0);
  g = mediaGeom(MEDIA_LABEL, 360, 890, 90, -1);
  assert(g.printable_w == 288 && g.printable_h == 712 && g.layout_w == 712 && g.layout_h == 288 && g.x_offset == 48);
  g = mediaGeom(MEDIA_LABEL, 540, 700, 0, -1);
  assert(g.printable_w == 384 && g.printable_h == 560 && g.x_offset == 0);
  g = mediaGeom(MEDIA_CONTINUOUS, 500, 0, 0, -1);
  assert(g.printable_w == 384 && g.printable_h == -1 && g.layout_w == 384 && g.layout_h == -1);
  g = mediaGeom(MEDIA_LABEL, 250, 150, 270, 16);
  assert(g.printable_w == 200 && g.layout_w == 120 && g.layout_h == 200 && g.x_offset == 16);
  g = mediaGeom(MEDIA_LABEL, 405, 100, 0, -1);     // 40.5 mm: 324 dots -> 320, offset 32
  assert(g.printable_w == 320 && g.x_offset == 32);
  assert(mediaRotationValid(MEDIA_CONTINUOUS, 180) && !mediaRotationValid(MEDIA_CONTINUOUS, 90));
  assert(mediaIdValid("dymo-99012") && !mediaIdValid("Dymo") && !mediaIdValid("") &&
         !mediaIdValid("abcdefghijklmnopqrstuvwxy"));
  char slug[25];
  mediaSlug("Dymo Größe 36 × 89", slug);  assert(!strcmp(slug, "dymo-groesse-36-89"));
  mediaSlug("  Übergröße!! ", slug);      assert(!strcmp(slug, "uebergroesse"));
  mediaSlug("€€€", slug);                 assert(!strcmp(slug, "rolle"));
  mediaSlug("A very long roll name that goes on and on", slug);
  assert(strlen(slug) <= 24 && slug[strlen(slug) - 1] != '-');

  // ---- PBM headers
  int w = 0, h = 0;
  const char* p1 = "P4\n# made by hand\n10 3\nxxxx";
  assert(pbmParseHeader((const uint8_t*)p1, strlen(p1), &w, &h) == 23 && w == 10 && h == 3);
  assert(pbmParseHeader((const uint8_t*)"P4 712", 6, &w, &h) == 0);        // more bytes needed
  assert(pbmParseHeader((const uint8_t*)"P5\n1 1\n", 7, &w, &h) == -1);
  assert(pbmParseHeader((const uint8_t*)"P4\n0 5\n", 7, &w, &h) == -1);
  char hb[24];
  assert(pbmWriteHeader(hb, 384, 1200) == 12 && !strcmp(hb, "P4\n384 1200\n"));

  // ---- rotations: every dot where the formula says
  const int LW = 13, LH = 7;
  std::vector<uint8_t> frame(rowBytes(LW) * LH, 0);
  srand(7);
  for (int y = 0; y < LH; y++)
    for (int x = 0; x < LW; x++)
      if (rand() % 3 == 0) dotSet(frame.data() + y * rowBytes(LW), x);
  auto lget = [&](int x, int y) { return dotGet(frame.data() + y * rowBytes(LW), x); };
  for (int rot : {0, 90, 180, 270}) {
    int pw, ph;
    rotatedSize(LW, LH, rot, &pw, &ph);
    Capture c(pw);
    std::vector<uint8_t> rb(rowBytes(pw));
    assert(frameEmit(frame.data(), LW, LH, rot, c, rb.data()));
    assert((int)c.rows.size() == ph);
    for (int ly = 0; ly < LH; ly++)
      for (int lx = 0; lx < LW; lx++) {
        int px = lx, py = ly;
        if (rot == 90) { px = pw - 1 - ly; py = lx; }
        if (rot == 180) { px = pw - 1 - lx; py = ph - 1 - ly; }
        if (rot == 270) { px = ly; py = ph - 1 - lx; }
        assert(c.at(px, py) == lget(lx, ly));
      }
  }
  // bitsOr at odd offsets, clipped.
  uint8_t dst[3] = {0, 0, 0}, s2[2] = {0xFF, 0xC0};
  bitsOr(dst, 20, 5, s2, 10);
  assert(dst[0] == 0x07 && dst[1] == 0xFE && dst[2] == 0x00);
  uint8_t d2[2] = {0, 0};
  bitsOr(d2, 12, 8, s2, 10);
  assert(d2[0] == 0 && d2[1] == 0xF0);

  // ---- UTF-8 and the font
  const char* de = "\xC3\xA4\xC3\xB6\xC3\xBC\xC3\x84\xC3\x96\xC3\x9C\xC3\x9F\xE2\x82\xAC";
  const uint32_t want[] = {0xE4, 0xF6, 0xFC, 0xC4, 0xD6, 0xDC, 0xDF, 0x20AC};
  const int q = fontGlyphIndex('?');
  size_t i = 0;
  for (uint32_t cp : want) {
    uint32_t got;
    i += utf8Next(de + i, strlen(de) - i, &got);
    assert(got == cp);
    const int gi = fontGlyphIndex(got);
    assert(gi >= 0 && gi != q && FONT_TABLE[gi].cp == cp && FONT_TABLE[gi].w > 0);
  }
  uint32_t cp;
  assert(utf8Next("\xC3", 1, &cp) == 1 && cp == 0xFFFD);
  assert(utf8Next("\xC0\xAF", 2, &cp) == 2 && cp == 0xFFFD);          // overlong
  assert(utf8Next("\xE4\xB8\xAD", 3, &cp) == 3 && cp == 0x4E2D);
  assert(fontGlyphIndex(0x4E2D) == q);                                 // not in the font
  assert(fontGlyphIndex(0x0308) == -1);                                // combining mark
  assert(fontGlyphIndex(0x2013) != q);                                 // en dash
  assert(textWidth("ab", 2, 2, false) == 2 * textWidth("ab", 2, 1, false));
  assert(textWidth("ab", 2, 1, true) == textWidth("ab", 2, 1, false) + 2);

  // The two dots of an umlaut stay apart, bold and scaled too: in the dot
  // rows, between the first and the last inked column, some column is white
  // (a large bold "ü" printed its dots as one bar up to 0.2.5).
  for (const char* u : {"\xC3\xBC", "\xC3\xA4", "\xC3\xB6", "\xC3\x84", "\xC3\x96", "\xC3\x9C"}) {
    for (int size = 1; size <= 3; size++) {
      for (int bold = 0; bold <= 1; bold++) {
        const int W = 160, H = textLineHeight(size);
        std::vector<uint8_t> band((size_t)rowBytes(W) * H, 0);
        textDraw(band.data(), W, 0, H, 0, 0, u, strlen(u), size, bold != 0);
        uint32_t ucp;
        utf8Next(u, strlen(u), &ucp);
        const FontGlyph& g = FONT_TABLE[fontGlyphIndex(ucp)];
        const int y = (g.y + 1) * size;   // second row of the dots
        const uint8_t* r = band.data() + (size_t)y * rowBytes(W);
        int first = -1, last = -1;
        for (int x = 0; x < W; x++)
          if (dotGet(r, x)) { if (first < 0) first = x; last = x; }
        assert(first >= 0);
        bool white = false;
        for (int x = first; x <= last; x++) white = white || !dotGet(r, x);
        assert(white);
      }
    }
  }

  // ---- word wrap
  const char* t = "Spule PLA Matte Schwarz";
  size_t ll;
  const int wSpule = textWidth("Spule PLA", 9, 1, false);
  size_t next = textBreak(t, strlen(t), wSpule + 3, 1, false, true, &ll);
  assert(ll == 9 && next == 10);
  next = textBreak("abc\ndef", 7, 1000, 1, false, true, &ll);
  assert(ll == 3 && next == 4);
  next = textBreak("Donaudampfschiff", 16, 40, 1, false, true, &ll);  // one long word: cut
  assert(ll > 0 && ll < 16 && next == ll);
  next = textBreak("eins zwei drei", 14, 10, 1, false, false, &ll);   // no wrap
  assert(ll == 14 && next == 14);

  // ---- barcodes (decoded by the Python side)
  uint8_t mods[BARCODE_MAX_MODULES / 8 + 1];
  const char* c128[] = {"PJJ123C", "4711", "12345678", "ABC123456789", "Spule-00042", "A1B2C3",
                        "0", "123456789", "x 99999999 y"};
  for (const char* d : c128) {
    const int n = code128Encode(d, mods, sizeof(mods));
    assert(n > 0 && (n - 13) % 11 == 0);
    printf("C128 %s\n", d);
    bitsOut("M", mods, n);
  }
  assert(code128Encode("", mods, sizeof(mods)) == 0);
  assert(code128Encode("\xC3\xA4", mods, sizeof(mods)) == 0);
  char digits[14];
  assert(ean13Encode("400638133393", mods, sizeof(mods), digits) == 95 && !strcmp(digits, "4006381333931"));
  bitsOut("EAN", mods, 95);
  assert(ean13Encode("4006381333931", mods, sizeof(mods), digits) == 95);
  assert(ean13Encode("4006381333932", mods, sizeof(mods), digits) == 0);  // wrong check digit
  assert(ean13Encode("40063813339", mods, sizeof(mods), digits) == 0);
  assert(ean13Check("590123412345") == 7);

  // ---- a receipt
  RamImage img;
  img.w = 20; img.h = 10; img.px.assign(rowBytes(20) * 10, 0xFF);
  DocItem it[12];
  int n = 0;
  it[n].type = DOC_TEXT; it[n].text = "Auftrag 4711"; it[n].size = 2; it[n].bold = true; it[n].align = DOC_CENTER; n++;
  it[n].type = DOC_TEXT; it[n].text = "Spule PLA Matte Schwarz \xE2\x80\x93 19,99 \xE2\x82\xAC und noch mehr Text, der umbrechen muss"; n++;
  it[n].type = DOC_COLUMNS; it[n].text = "Summe"; it[n].right = "19,99 \xE2\x82\xAC"; it[n].bold = true; n++;
  it[n].type = DOC_LINE; n++;
  it[n].type = DOC_FEED; it[n].dots = 24; n++;
  it[n].type = DOC_QR; it[n].text = "https://example.com/spool/42"; it[n].dots = 160; it[n].align = DOC_CENTER; n++;
  it[n].type = DOC_BARCODE; it[n].format = DOC_CODE128; it[n].text = "Spule-00042"; it[n].dots = 80; it[n].hrText = true; it[n].align = DOC_CENTER; n++;
  it[n].type = DOC_BARCODE; it[n].format = DOC_EAN13; it[n].text = "400638133393"; it[n].dots = 80; it[n].hrText = true; it[n].align = DOC_CENTER; n++;
  it[n].type = DOC_IMAGE; it[n].image = &img; it[n].align = DOC_RIGHT; n++;
  it[n].type = DOC_TEXT; it[n].text = "Gr\xC3\xBC\xC3\x9F" "e \xC3\x84\xC3\x96\xC3\x9C \xE4\xB8\xAD"; it[n].size = 3; n++;
  char err[64];
  const int W = 384;
  const int H = docLayout(it, n, W, err, sizeof(err));
  if (H < 0) { printf("layout: %s\n", err); return 1; }
  assert(it[0].h == 48 && it[1].h == 48 && it[2].h == 24 && it[3].h == 10 && it[4].h == 24);
  assert(it[5].mod >= 1 && it[5].boxW <= 160 && it[9].h == 72);
  std::vector<uint8_t> band(rowBytes(W) * 16), imgRow(rowBytes(W)), shr(rowBytes(W));
  Capture rec(W);
  assert(docEmit(it, n, W, H, 0, DOC_TOP, false, rec, band.data(), 16, imgRow.data(), shr.data()));
  assert((int)rec.rows.size() == H);
  // The "Summe" line: the price ends near the right edge.
  int right = -1;
  for (int y = it[2].y; y < it[2].y + 24; y++)
    for (int x = 0; x < W; x++) if (rec.at(x, y) && x > right) right = x;
  assert(right > W - 8);
  // The image sits at the right edge.
  assert(rec.at(W - 1, it[8].y) && !rec.at(W - 21, it[8].y));
  // The line is black across.
  assert(rec.at(0, it[3].y + 4) && rec.at(W - 1, it[3].y + 5));
  if (argc > 1) {
    std::string path = std::string(argv[1]) + "/receipt.pbm";
    FILE* f = fopen(path.c_str(), "wb");
    fprintf(f, "P4\n%d %d\n", W, H);
    for (auto& r : rec.rows) fwrite(r.data(), 1, r.size(), f);
    fclose(f);
  }
  // Rendering again gives the same rows (copies of a long receipt).
  Capture rec2(W);
  assert(docEmit(it, n, W, H, 0, DOC_TOP, false, rec2, band.data(), 7, imgRow.data(), shr.data()));
  assert(rec2.rows == rec.rows);
  // On a label: too tall without shrink, shrunk to exactly the label with it.
  Capture lab(W);
  assert(!docEmit(it, n, W, H, 240, DOC_TOP, false, lab, band.data(), 16, imgRow.data(), shr.data()));
  Capture lab2(W);
  assert(docEmit(it, n, W, H, 240, DOC_MIDDLE, true, lab2, band.data(), 16, imgRow.data(), shr.data()));
  assert(lab2.rows.size() == 240);
  docFree(it, n);
  // Too wide for the roll.
  DocItem bad[1];
  bad[0].type = DOC_BARCODE; bad[0].format = DOC_CODE128; bad[0].text = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghij";
  assert(docLayout(bad, 1, 200, err, sizeof(err)) < 0 && strstr(err, "too wide"));
  bad[0].type = DOC_TEXT; bad[0].size = 4;
  assert(docLayout(bad, 1, 200, err, sizeof(err)) < 0);

  // ---- base64 PBM image
  // "P4\n3 2\n" + 0xA0 0x40  ->  base64
  DocPbmBase64 pb("UDQKMyAyCqBA", 12);
  assert(pb.open() && pb.w == 3 && pb.h == 2);
  uint8_t r8[1];
  assert(pb.nextRow(r8) && r8[0] == 0xA0 && pb.nextRow(r8) && r8[0] == 0x40);
  assert(pb.rewind() && pb.nextRow(r8) && r8[0] == 0xA0);
  DocPbmBase64 pb2("UDQK\\/MyAyCqBA", 14);   // an escaped slash is skipped
  DocPbmBase64 pb3("UDQKMyAy\nCqBA", 13);
  assert(pb3.open() && pb3.w == 3);
  (void)pb2;

  // ---- TSPL: a label
  {
    TsplParams tp;
    tp.width10 = 360; tp.length10 = 890; tp.gap10 = 50; tp.density = 10; tp.xOffset = 48;
    tp.printableW = 288; tp.copies = 2;
    std::string out;
    TsplSink ts(tp, 712, writeStr, &out);
    uint8_t row[36]; memset(row, 0, 36); row[0] = 0x80;
    for (int k = 0; k < 700; k++) ts.row(row);
    assert(ts.finish());
    const std::string head = "SIZE 36.0 mm,89.0 mm\r\nGAP 5.0 mm,0 mm\r\nDIRECTION 0,0\r\nDENSITY 10\r\nCLS\r\nBITMAP 48,0,36,712,1,";
    assert(out.compare(0, head.size(), head) == 0);
    assert(out.size() == head.size() + 36 * 712 + strlen("\r\nPRINT 2\r\n\r\n"));
    assert((uint8_t)out[head.size()] == 0x7F && (uint8_t)out[head.size() + 1] == 0xFF);  // 0 = black
    assert(out.substr(out.size() - 13) == "\r\nPRINT 2\r\n\r\n");
    assert(ts.pages() == 1);
  }
  // ---- TSPL: the job the vendor app (Labelife) sent for a 50 x 30 mm label,
  // byte for byte apart from the rows (captured 2026-11, density 15).
  {
    TsplParams tp;
    tp.width10 = 500; tp.length10 = 300; tp.gap10 = 60; tp.density = 15;
    std::string out;
    TsplSink ts(tp, 240, writeStr, &out);
    assert(ts.finish());
    const std::string head = "SIZE 50.0 mm,30.0 mm\r\nGAP 6.0 mm,0 mm\r\nDIRECTION 0,0\r\nDENSITY 15\r\nCLS\r\nBITMAP 0,0,48,240,1,";
    assert(out.compare(0, head.size(), head) == 0);
    assert(out.size() == head.size() + 11520 + strlen("\r\nPRINT 1\r\n\r\n"));
    assert(out.substr(out.size() - 13) == "\r\nPRINT 1\r\n\r\n");
  }
  // ---- TSPL: a label roll with black marks: BLINE instead of GAP
  {
    TsplParams tp;
    tp.width10 = 540; tp.length10 = 700; tp.gap10 = 50; tp.density = 10;
    tp.mark = true; tp.mark10 = 30; tp.markOffset10 = 15;
    std::string out;
    TsplSink ts(tp, 560, writeStr, &out);
    assert(ts.finish());
    const std::string head = "SIZE 54.0 mm,70.0 mm\r\nBLINE 3.0 mm,1.5 mm\r\nDIRECTION 0,0\r\nDENSITY 10\r\nCLS\r\nBITMAP 0,0,48,560,1,";
    assert(out.compare(0, head.size(), head) == 0);
    assert(out.find("GAP") == std::string::npos);
  }
  // ---- TSPL: a long receipt in pages, feed at the end
  {
    TsplParams tp;
    tp.continuous = true; tp.width10 = 500; tp.density = 12; tp.speed = 3;
    tp.printableW = 384; tp.feedDots = 40; tp.segRows = 800;
    std::string out;
    TsplSink ts(tp, 2001, writeStr, &out);
    uint8_t row[48]; memset(row, 0, 48);
    for (int k = 0; k < 2001; k++) ts.row(row);
    assert(ts.finish() && ts.pages() == 3);
    assert(out.find("SIZE 50.0 mm,100.0 mm\r\nGAP 0.0 mm,0 mm\r\nDIRECTION 0,0\r\nDENSITY 12\r\nSPEED 3\r\nCLS\r\nBITMAP 0,0,48,800,1,") == 0);
    assert(out.find("SIZE 50.0 mm,50.2 mm") != std::string::npos);   // 401 rows
    assert(out.find("BITMAP 0,0,48,401,1,") != std::string::npos);
    assert(out.substr(out.size() - 22) == "\r\nPRINT 1\r\n\r\nFEED 40\r\n");
  }
  // ---- a receipt of several pages turned by 180: its last row comes out
  // first and every dot is mirrored, across the page breaks too. Turned page
  // by page, the pages came out in the wrong order (up to 0.2.8).
  {
    const int RW = 384, RH = 2001, RB = rowBytes(RW);
    std::vector<uint8_t> f((size_t)RB * RH, 0);
    for (int y = 0; y < RH; y++) for (int k = 0; k < 11; k++) if (y >> k & 1) dotSet(f.data() + (size_t)y * RB, k);
    TsplParams tp;
    tp.continuous = true; tp.printableW = RW; tp.segRows = 800;
    std::string out;
    TsplSink ts(tp, RH, writeStr, &out);
    std::vector<uint8_t> rb(RB);
    assert(frameEmit(f.data(), RW, RH, 180, ts, rb.data()) && ts.finish() && ts.pages() == 3);
    size_t at = 0;
    int seen = 0;
    while ((at = out.find("BITMAP 0,0,48,", at)) != std::string::npos) {
      const int rows = atoi(out.c_str() + at + 14);
      at = out.find(",1,", at) + 3;
      for (int y = 0; y < rows; y++, seen++, at += RB) {
        int v = 0;
        for (int k = 0; k < 11; k++) if (!dotGet((const uint8_t*)out.data() + at, RW - 1 - k)) v |= 1 << k;
        assert(v == RH - 1 - seen);
      }
    }
    assert(seen == RH);
  }
  puts("OK");
  return 0;
}
"""

# Standard Code 128 symbol widths (bar, space, bar, space, bar, space), 0..105.
C128 = ("212222 222122 222221 121223 121322 131222 122213 122312 132212 221213 221312 231212 "
        "112232 122132 122231 113222 123122 123221 223211 221132 221231 213212 223112 312131 "
        "311222 321122 321221 312212 322112 322211 212123 212321 232121 111323 131123 131321 "
        "112313 132113 132311 211313 231113 231311 112133 112331 132131 113123 113321 133121 "
        "313121 211331 231131 213113 213311 213131 311123 311321 331121 312113 312311 332111 "
        "314111 221411 431111 111224 111422 121124 121421 141122 141221 112214 112412 122114 "
        "122411 142112 142211 241211 221114 413111 241112 134111 111242 121142 121241 114212 "
        "124112 124211 411212 421112 421211 212141 214121 412121 111143 111341 131141 114113 "
        "114311 411113 411311 113141 114131 311141 411131 211412 211214 211232").split()


def modules(widths):
    out, bar = "", True
    for c in widths:
        out += ("1" if bar else "0") * int(c)
        bar = not bar
    return out


TABLE = {modules(w): i for i, w in enumerate(C128)}
STOP = modules("2331112")


def decode128(m):
    assert m.endswith(STOP), "stop"
    body = m[:-len(STOP)]
    syms = [TABLE[body[i:i + 11]] for i in range(0, len(body), 11)]
    start, data, check = syms[0], syms[1:-1], syms[-1]
    assert check == (start + sum(i * v for i, v in enumerate(data, 1))) % 103, "check"
    mode = {103: "A", 104: "B", 105: "C"}[start]
    text = ""
    for v in data:
        if mode == "C":
            if v < 100:
                text += "%02d" % v
            elif v == 100:
                mode = "B"
            else:
                raise AssertionError("unexpected symbol %d in set C" % v)
        elif v == 99:
            mode = "C"
        elif v < 95:
            text += chr(v + 32)
        else:
            raise AssertionError("unexpected symbol %d in set B" % v)
    return text, len(syms)


with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    files = [str(src / f) for f in ("raster.cpp", "text.cpp", "barcode.cpp", "doc.cpp", "tspl.cpp")]
    san = ["-g", "-fsanitize=address,undefined"]
    qr = Path(tmp) / "qrcodegen.o"
    subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-Werror", *san, "-c", str(src / "qrcodegen.c"),
                    "-o", str(qr)], check=True)
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", *san, "-I", str(src), str(cpp),
                    *files, str(qr), "-o", str(binary)], check=True)
    args = [str(binary)] + sys.argv[1:2]
    res = subprocess.run(args, capture_output=True, text=True)
    if res.returncode != 0:
        sys.exit(res.stdout[-2000:] + res.stderr[-4000:])
    out = res.stdout

lines = out.splitlines()
assert lines[-1] == "OK", out
pending = None
checked = 0
for line in lines:
    if line.startswith("C128 "):
        pending = line[5:]
    elif line.startswith("M "):
        text, nsyms = decode128(line[2:])
        assert text == pending, (text, pending)
        checked += 1
    elif line.startswith("EAN "):
        # python-barcode's EAN-13 for 400638133393(1)
        assert line[4:] == ("10100011010100111010111101111010001001011001101010100001010000101"
                            "000010111010010000101100110101"), line
# Set C for digit runs: "12345678" is start C, four pairs, check, stop.
assert checked == 9
print("bridge raster/text/barcode/doc/tspl: OK")
