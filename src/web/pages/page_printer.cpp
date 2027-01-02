// Printer: the label printer, set up from the desk. The same things the
// touchscreen offers under Connection > Bluetooth, on one page: the master
// switch, the devices the last scan saw with the one that is the printer,
// model and label stock, a test print, and the way to drop the printer.
//
// A scan and a print are the scale's business: both start the BLE stack and
// block the loop for seconds, so a route only parks the flag the touchscreen
// sets too, and the page polls for the outcome. The overlay stands on the
// device meanwhile, whichever screen is showing.
//
// The page is always in the tab strip, switch on or off: it is also where a
// visitor learns which printers the scale can drive, and where the print
// bridge of a PM240 is set up, which needs no Bluetooth at all. Its address
// is typed here because the scale has no keyboard fit for a host name.
#include "web/web_pages.h"

#include <Arduino.h>
#include <WebServer.h>

#include "app/deferred_actions.h"
#include "hardware/sd_logger.h"
#include "app/status_light.h"
#include "services/ble_service.h"
#include "services/bridge_wire.h"
#include "services/label_printer.h"
#include "services/print_bridge.h"
#include "ui/ble_devices_screen.h"
#include "ui/printer_screen.h"
#include "web/web_access.h"
#include "web/web_jobs.h"
#include "web/web_shell.h"
// Last on purpose: T() is a macro and ArduinoJson uses T as a template
// parameter, so lang.h has to come after anything that pulls it in.
#include "lang.h"

static const char* label() { return T(STR_W_NAV_PRINTER); }

// A device name is whatever the device advertised: quoted for JSON here, and
// only ever set as textContent on the other side.
static String jsonText(const char* s) {
  String out;
  for (; s && *s; s++) {
    const char c = *s;
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if ((unsigned char)c < 0x20) { out += ' '; }
    else out += c;
  }
  return out;
}

static String stateJson() {
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  String j;
  j.reserve(1200);
  j += F("{\"ble\":");
  j += bleEnabled() ? F("true") : F("false");
  j += F(",\"stuck\":");
  j += bleStackStuck() ? F("true") : F("false");
  j += F(",\"scanning\":");
  j += bleDevicesScanning() ? F("true") : F("false");
  j += F(",\"scanned\":");
  j += bleDevicesScanned() ? F("true") : F("false");
  j += F(",\"devices\":[");
  for (int i = 0; i < bleDevicesCount(); i++) {
    const BleDevice* d = bleDevicesAt(i);
    if (!d) break;
    if (i) j += ',';
    j += F("{\"name\":\"");
    j += jsonText(d->name);
    j += F("\",\"address\":\"");
    j += d->address;
    j += F("\",\"rssi\":");
    j += String((int)d->rssi);
    j += F(",\"printer\":");
    j += labelPrinterIsDevice(d->address) ? F("true") : F("false");
    j += '}';
  }
  j += F("],\"printer\":{\"configured\":");
  j += labelPrinterConfigured(c) ? F("true") : F("false");
  j += F(",\"model\":");
  j += String((int)c.model);
  j += F(",\"name\":\"");
  j += jsonText(c.name);
  j += F("\",\"address\":\"");
  j += c.address;
  // The key itself never leaves the scale again, only whether one is set.
  j += F("\",\"bridge\":");
  j += labelPrinterViaBridge(c.model) ? F("true") : F("false");
  j += F(",\"host\":\"");
  j += jsonText(c.bridge_host);
  j += F("\",\"key\":");
  j += c.bridge_key[0] ? F("true") : F("false");
  // The bridge's version when it answers on the cable.
  j += F(",\"cable\":\"");
  j += jsonText(bridgeWireVersion());
  j += F("\",\"light\":");
  j += String((int)statusLightLevel());
  j += F(",\"fit\":");
  j += String((int)c.fit);
  j += F(",\"w\":");
  j += String((unsigned)c.media_width_mm);
  j += F(",\"h\":");
  j += String((unsigned)c.media_length_mm);
  // Where the label runs in the print row, for the strip on the page.
  int16_t lo, hi;
  labelPrinterOffsetRange(c, &lo, &hi);
  j += F("},\"pos\":{\"off\":");
  j += String((int)labelPrinterOffset(c));
  j += F(",\"min\":");
  j += String((int)lo);
  j += F(",\"max\":");
  j += String((int)hi);
  j += F(",\"row\":");
  j += String((unsigned)labelPrinterRasterWidth(c.model, c.media_width_mm));
  j += F(",\"cx\":");
  j += String((unsigned)labelPrinterContentX(c));
  j += F(",\"cw\":");
  j += String((unsigned)labelPrinterDotsForMm(c.media_width_mm));
  // The bridge's rolls as the last check or print found them.
  j += F("},\"media\":");
  if (labelPrinterViaBridge(c.model) && c.bridge_host[0]) printBridgeMediaJson(c.bridge_host, j);
  else j += F("null");
  j += F(",\"lastTest\":");
  const char* last = printerLastTestText();
  if (!last[0]) j += F("null");
  else { j += '"'; j += jsonText(last); j += '"'; }
  j += '}';
  return j;
}

static String body() {
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  String h;
  h.reserve(9000);

  // ---- the master switch ---------------------------------------------------
  h += F("<div class='grid'><div class='card'><h2>");
  h += T(STR_BT_TITLE);
  h += F("</h2><div class='field'>"
         "<label class='check'><span class='switch'>"
         "<input id='bl' type='checkbox'");
  if (bleEnabled()) h += F(" checked");
  h += F("><i></i></span>");
  h += T(STR_BT_SWITCH);
  h += F("</label><span class='hint'>");
  h += T(STR_W_P_BLE_HINT);
  h += F("</span><span class='msg' id='bl-s'></span></div></div>");

  // ---- which printers the scale can drive --------------------------------
  h += F("<div class='card'><h2>");
  h += T(STR_W_P_SUPPORTED);
  h += F("</h2><div class='row'><span class='k'>Phomemo M220</span><span class='v'>");
  h += T(STR_W_P_TESTED);
  h += F("</span></div><div class='row'><span class='k'>Phomemo M110, M100</span><span class='v'>");
  h += T(STR_W_P_TESTED);
  h += F("</span></div><div class='row'><span class='k'>TYPONOS PM240</span><span class='v'>");
  h += T(STR_W_P_VIA_BRIDGE);
  h += F("</span></div><span class='hint'>");
  h += T(STR_W_P_SUPPORTED_HINT);
  h += ' ';
  h += T(STR_PRN_HEAT_SHORT);
  h += F("</span></div>");

  // ---- the printer ---------------------------------------------------------
  h += F("<div class='card wide'><h2>");
  h += T(STR_PRN_TITLE);
  h += F("</h2>");
  // The model first: it decides whether a BLE device or the bridge follows.
  h += F("<div class='field'><label>");
  h += T(STR_PRN_MODEL);
  h += F("</label><select id='pm'>");
  for (int i = 0; i < LABEL_PRINTER_MODEL_COUNT; i++) {
    const LabelPrinterModel m = LABEL_PRINTER_MODELS[i];
    const LabelPrinterProfile& p = labelPrinterProfile(m);
    char name[48];
    labelPrinterModelLabel(m, name, sizeof(name));
    h += F("<option value='");
    h += String((int)m);
    h += F("'");
    if (c.model == m) h += F(" selected");
    h += '>';
    h += p.vendor;
    h += ' ';
    h += name;
    if (p.experimental) { h += ' '; h += T(STR_PRN_EXPERIMENTAL); }
    h += F("</option>");
  }
  h += F("</select><span class='hint' id='pm-h'>");
  h += T(STR_W_P_PM240_HINT);
  h += F("</span><span class='msg' id='pm-s'></span></div>");

  // ---- the print bridge, for a model that prints through it ---------------
  h += F("<div id='bb'><div class='row'><span class='k'>");
  h += T(STR_W_P_CABLE);
  h += F("</span><span class='v' id='cw'></span></div>"
         "<div class='field' id='sl-f'><label for='sl'>");
  h += T(STR_W_P_LIGHT);
  h += F("</label><select id='sl'>");
  for (int i = 0; i < LIGHT_LEVEL_COUNT; i++) {
    h += F("<option value='");
    h += String(i);
    h += F("'>");
    h += T(STR_W_P_LIGHT_OFF + i);
    h += F("</option>");
  }
  h += F("</select><span class='hint'>");
  h += T(STR_W_P_LIGHT_HINT);
  h += F("</span><span class='msg' id='sl-s'></span></div><div class='field'><label for='bh'>");
  h += T(STR_W_P_BRIDGE_HOST);
  h += F("</label><input id='bh' maxlength='");
  h += String(LP_BRIDGE_HOST_LEN - 1);
  h += F("' placeholder='printbridge.local' autocomplete='off' spellcheck='false'>"
         "<span class='hint'>");
  h += T(STR_W_P_BRIDGE_HOST_HINT);
  h += F("</span></div><div class='field'><label for='bk'>");
  h += T(STR_W_P_BRIDGE_KEY);
  h += F("</label><input id='bk' type='password' maxlength='");
  h += String(LP_BRIDGE_KEY_LEN - 1);
  h += F("' autocomplete='new-password'><span class='hint'>");
  h += T(STR_W_P_BRIDGE_KEY_HINT);
  h += F("</span></div><div class='field'><div class='inrow'><button id='bs'>");
  h += T(STR_W_SAVE);
  h += F("</button><button id='bc' class='quiet'>");
  h += T(STR_W_P_BRIDGE_CHECK);
  h += F("</button></div><span class='msg' id='bb-s'></span></div>");
  // The loaded roll of a bridge with rolls: the list is filled by the script
  // from the check's answer; a pick loads it on the bridge.
  h += F("<div class='field' id='mr-f' style='display:none'><label for='mr'>");
  h += T(STR_W_P_ROLL);
  h += F("</label><select id='mr'></select><span class='hint' id='mr-z'></span>"
         "<span class='hint'>");
  h += T(STR_W_P_ROLL_HINT);
  h += F("</span><span class='msg' id='mr-s'></span></div></div>");

  // ---- the BLE device, for every other model -------------------------------
  h += F("<div id='bd'><div class='field'><label>");
  h += T(STR_PRN_DEVICE);
  h += F("</label><div class='inrow'><span id='pd' class='v'></span>"
         "<button id='fb' class='quiet'>");
  h += T(STR_PRN_FORGET);
  h += F("</button></div><span class='msg' id='pd-s'></span></div>");

  // The devices the last scan saw. Rows are built by the script from JSON,
  // so a device name never lands inside markup.
  h += F("<div class='field'><label>");
  h += T(STR_W_P_DEVICES);
  h += F("</label><div id='dv'></div><div class='inrow'><button id='sc' class='quiet'>");
  h += T(STR_BT_SCAN_WEB);
  h += F("</button><span class='hint' style='flex:1'>");
  h += T(STR_W_P_SCAN_HINT);
  h += F("</span></div><span class='msg' id='dv-s'></span></div></div>");

  h += F("<div class='field' id='ps-f'><label>");
  h += T(STR_PRN_MEDIA);
  h += F("</label><select id='ps'>");
  {
    bool listed = false;
    for (int i = 0; i < LABEL_MEDIA_SIZE_COUNT; i++) {
      const LabelMediaSize& s = LABEL_MEDIA_SIZES[i];
      const bool cur = s.width_mm == c.media_width_mm && s.length_mm == c.media_length_mm;
      listed = listed || cur;
      h += F("<option value='");
      h += String(s.width_mm); h += 'x'; h += String(s.length_mm);
      h += F("'");
      if (cur) h += F(" selected");
      h += F(">");
      h += String(s.width_mm); h += F(" x "); h += String(s.length_mm); h += F(" mm</option>");
    }
    if (!listed) {
      // A size set elsewhere and not in the table: shown so it is not
      // silently replaced, inert so it cannot be picked again.
      h += F("<option value='' selected disabled>");
      h += String(c.media_width_mm); h += F(" x "); h += String(c.media_length_mm); h += F(" mm</option>");
    }
  }
  h += F("</select><span class='hint'>");
  h += T(STR_W_P_MEDIA_HINT);
  h += F("</span><span class='msg' id='ps-s'></span></div>");

  h += F("<div class='field'><label for='pf'>");
  h += T(STR_PRN_FIT);
  h += F("</label><select id='pf'>");
  for (int i = 0; i < LABEL_FIT_COUNT; i++) {
    h += F("<option value='");
    h += String(i);
    h += F("'>");
    h += T(STR_PRN_FIT_FILL + i);
    h += F("</option>");
  }
  h += F("</select><span class='hint'>");
  h += T(STR_W_P_FIT_HINT);
  h += F("</span><span class='msg' id='pf-s'></span></div>");

  h += F("<div class='field'><div class='inrow'><button id='tb'>");
  h += T(STR_PRN_TEST);
  h += F("</button><span class='hint' style='flex:1'>");
  h += T(STR_W_P_TEST_HINT);
  h += F("</span></div><span class='msg' id='tb-s'></span>"
         "<div class='row'><span class='k'>");
  h += T(STR_W_P_LAST_TEST);
  h += F("</span><span class='v' id='lt'></span></div></div></div>");

  // ---- where the label runs under the head ---------------------------------
  // The strip is the print row, the block on it the label: it moves with
  // every change, so the setting reads without words.
  h += F("<style>"
         ".pp-track{position:relative;height:38px;margin-top:4px;border-radius:9px;"
         "background:var(--surface-2);border:1px solid var(--line)}"
         ".pp-mid{position:absolute;left:50%;top:6px;bottom:6px;"
         "border-left:1px dashed var(--ink-4)}"
         ".pp-lab{position:absolute;top:4px;bottom:4px;border-radius:6px;"
         "background:var(--accent-dim);border:1px solid var(--accent-line);"
         "color:var(--accent);font-family:var(--mono);font-size:12px;"
         "display:flex;align-items:center;justify-content:center;"
         "transition:left .2s,width .2s}"
         ".pp-scale{display:flex;justify-content:space-between;margin-top:6px;"
         "font-family:var(--mono);font-size:11px;color:var(--ink-soft)}"
         ".pp-set{display:grid;grid-template-columns:1fr 1fr;gap:16px 24px;margin-top:18px}"
         ".pp-set .field{margin-top:0}"
         ".pp-step{min-width:40px;padding-left:0;padding-right:0;justify-content:center}"
         "#cb-s:empty{display:none}"
         // The example: a calibration label in miniature, 6 px to the mm,
         // its left edge on 8, and that number going into the field.
         ".pp-ex{display:flex;align-items:center;gap:14px;flex-wrap:wrap;margin-top:14px}"
         ".pp-paper{position:relative;flex:0 0 124px;height:72px;border-radius:7px;"
         "background:var(--ink-2);overflow:hidden}"
         ".pp-flags{position:absolute;left:0;right:0;top:6px;height:16px;"
         "border-bottom:1px solid var(--ground);background:repeating-linear-gradient("
         "90deg,var(--ground) 0 1px,transparent 1px 24px)}"
         ".pp-ticks{position:absolute;left:0;right:0;top:18px;height:4px;"
         "background:repeating-linear-gradient(90deg,var(--ground) 0 1px,transparent 1px 6px)}"
         ".pp-n{position:absolute;top:5px;font:700 10px/12px var(--mono);color:var(--ground);"
         "padding:0 2px;background:var(--ink-2)}"
         ".pp-n.hit{background:var(--accent);border-radius:3px}"
         ".pp-fr{position:absolute;left:5px;right:5px;top:30px;bottom:5px;"
         "border:1.5px solid var(--ground)}"
         ".pp-go{display:flex;align-items:center;gap:8px;color:var(--accent);"
         "font:600 22px var(--mono)}"
         ".pp-go b{font-size:15px}"
         ".pp-go b{font-weight:600;padding:6px 12px;border-radius:9px;"
         "background:var(--ground);border:1px solid var(--line);color:var(--ink)}"
         ".pp-txt{flex:1 1 260px;display:flex;flex-direction:column;gap:6px}"
         ".pp-txt span:first-child{font-size:13px;color:var(--ink-2);line-height:1.5}"
         "@media(max-width:620px){.pp-set{grid-template-columns:1fr}}"
         "</style>");
  // Only with a printer, like the row on the scale: the offset is kept per
  // device, and without one there is nothing to keep it for. paint() follows
  // a printer picked or forgotten on this page.
  h += F("<div class='card wide' id='pc'");
  if (!labelPrinterConfigured(c)) h += F(" style='display:none'");
  h += F("><h2>");
  h += T(STR_W_P_CAL_TITLE);
  h += F("</h2><div class='pp-track'><div class='pp-mid'></div>"
         "<div class='pp-lab' id='pl'></div></div>"
         "<div class='pp-scale'><span>0</span><span id='pr'></span></div>"
         "<div class='pp-set'><div class='field'><label>");
  h += T(STR_W_P_CAL_ROLL);
  h += F("</label><div class='btabs' id='pa'><button class='btab' data-a='left'>");
  h += T(STR_W_P_CAL_LEFT);
  h += F("</button><button class='btab' data-a='0'>");
  h += T(STR_W_P_CAL_CENTER);
  h += F("</button><button class='btab' data-a='right'>");
  h += T(STR_W_P_CAL_RIGHT);
  h += F("</button></div></div><div class='field'><label for='xo'>");
  h += T(STR_W_P_CAL_OFFSET);
  h += F("</label><div class='inrow'>"
         "<button class='quiet pp-step' id='xm' aria-label='-1 mm'>&minus;</button>"
         "<input id='xo' type='number' step='1'>"
         "<button class='quiet pp-step' id='xp' aria-label='+1 mm'>+</button>"
         "<span class='suffix'>mm</span></div>"
         "<span class='hint'>");
  h += T(STR_W_P_CAL_OFFSET_DIR);
  h += F("</span>"
         "<span class='msg' id='xo-s'></span></div></div>"
         "<div class='field'><div class='inrow'><button id='cb'>");
  h += T(STR_W_P_CAL_PRINT);
  h += F("</button></div><span class='msg' id='cb-s'></span>"
         "<div class='pp-ex'><div class='pp-paper' aria-hidden='true'>"
         "<div class='pp-flags'></div><div class='pp-ticks'></div>"
         "<span class='pp-n hit' style='left:2px'>8</span>"
         "<span class='pp-n' style='left:26px'>12</span>"
         "<span class='pp-n' style='left:50px'>16</span>"
         "<span class='pp-n' style='left:74px'>20</span>"
         "<span class='pp-n' style='left:98px'>24</span>"
         "<div class='pp-fr'></div></div>"
         "<div class='pp-go' aria-hidden='true'>&rarr;<b>8</b></div>"
         "<div class='pp-txt'><span>");
  h += T(STR_W_P_CAL_HINT);
  h += F("</span><span class='hint'>");
  h += T(STR_W_P_CAL_HINT2);
  // pp-txt, pp-ex, the field, the card, and the grid the page opened.
  h += F("</span></div></div></div></div></div>");

  // Every handler is bound here rather than written into an onclick
  // attribute: a page body is JavaScript inside a C++ string literal, and an
  // attribute is the one place where the two levels of quoting collide.
  // $, flash, post, postFlash and getJson come from /app.js.
  h += F("<script>");
  h += webShellJsStrings();
  h += F("const P={none:");
  h += jsStr(T(STR_PRN_NONE));
  h += F(",unnamed:");
  h += jsStr(T(STR_BT_UNNAMED));
  h += F(",asPrinter:");
  h += jsStr(T(STR_BT_CARD_USE_PRINTER));
  h += F(",printer:");
  h += jsStr(T(STR_PRN_TITLE));
  h += F(",scanning:");
  h += jsStr(T(STR_BT_SCANNING));
  h += F(",notYet:");
  h += jsStr(T(STR_BT_DEVICES_NONE_YET));
  h += F(",noneFound:");
  h += jsStr(T(STR_BT_NONE_FOUND));
  h += F(",off:");
  h += jsStr(T(STR_PRN_ERR_BLE_OFF));
  h += F(",stuck:");
  h += jsStr(T(STR_PRN_ERR_STUCK));
  h += F(",cableOn:");
  h += jsStr(T(STR_W_P_CABLE_ON));
  h += F(",cableOff:");
  h += jsStr(T(STR_W_P_CABLE_OFF));
  h += F(",keySet:");
  h += jsStr(T(STR_W_P_BRIDGE_KEY_SET));
  h += F(",checking:");
  h += jsStr(T(STR_W_P_BRIDGE_CHECKING));
  h += F(",pm240:");
  h += String((int)LP_MODEL_PM240);
  h += F(",rollSize:");
  h += jsStr(T(STR_W_P_ROLL_SIZE));
  h += F(",receipt:");
  h += jsStr(T(STR_PRN_ROLL_RECEIPT));
  h += F(",legacy:");
  h += jsStr(T(STR_W_P_ROLL_LEGACY));
  h += F("};"
         "let timer=0;"
         // The device rows, from the JSON: createElement and textContent,
         // never markup, because a name is whatever the device advertised.
         "function rows(d){"
         "const box=$('dv');box.textContent='';"
         "if(!d.ble){box.textContent=P.off;return;}"
         "if(d.stuck){box.textContent=P.stuck;return;}"
         "if(d.scanning){box.textContent=P.scanning;return;}"
         "if(!d.scanned){box.textContent=P.notYet;return;}"
         "if(!d.devices.length){box.textContent=P.noneFound;return;}"
         "d.devices.forEach(function(x){"
         "const r=document.createElement('div');r.className='row';"
         "const k=document.createElement('span');k.className='k';"
         "k.textContent=(x.name||P.unnamed)+'  '+x.address+'  '+x.rssi+' dBm';"
         "r.appendChild(k);"
         "const v=document.createElement('span');v.className='v';"
         "if(x.printer){const p=document.createElement('span');p.className='pill ok';"
         "p.textContent=P.printer;v.appendChild(p);}"
         "else{const b=document.createElement('button');b.className='quiet';"
         "b.textContent=P.asPrinter;"
         "b.addEventListener('click',function(){"
         "postFlash('/api/printer/device',x.address,'dv-s',4000).then(load);});"
         "v.appendChild(b);}"
         "r.appendChild(v);box.appendChild(r);});}"
         "let keyDirty=false;"
         "function paint(d){"
         "$('bl').checked=d.ble;"
         // The bridge's fields or the BLE device's, after the model; the
         // PM240 hint only beside the entry that does not print.
         "const br=d.printer.bridge;"
         "$('bb').style.display=br?'':'none';$('bd').style.display=br?'none':'';"
         "$('pm-h').style.display=d.printer.model===P.pm240?'':'none';"
         "if(document.activeElement!==$('bh'))$('bh').value=d.printer.host;"
         "if(!keyDirty)$('bk').placeholder=d.printer.key?P.keySet:'';"
         "const cb=d.printer.cable;$('cw').textContent=cb?P.cableOn+' (v'+cb+')':P.cableOff;"
         "$('sl-f').style.display=cb?'':'none';$('sl').value=String(d.printer.light);"
         "$('bc').disabled=!d.printer.host;"
         "$('pd').textContent=d.printer.configured?((d.printer.name||P.unnamed)+'  '+d.printer.address):P.none;"
         "$('fb').style.display=d.printer.configured?'':'none';"
         "$('pc').style.display=d.printer.configured?'':'none';"
         "$('pm').value=String(d.printer.model);"
         "$('pf').value=String(d.printer.fit);"
         "$('ps').value=d.printer.w+'x'+d.printer.h;"
         // With rolls the bridge's loaded one decides the size and the place
         // on the head: no stock to pick, no offset to set here.
         "const md=br?d.media:null,rl=!!(md&&md.state==='ready');"
         "$('ps-f').style.display=rl?'none':'';"
         "if(rl)$('pc').style.display='none';"
         "roll(md);"
         "$('lt').textContent=d.lastTest||'';"
         "$('sc').disabled=!d.ble||d.stuck||d.scanning;"
         "$('tb').disabled=br?!d.printer.configured:(!d.ble||d.stuck||!d.printer.configured);"
         "$('cb').disabled=$('tb').disabled;"
         "pos(d);"
         "rows(d);"
         // While the scale scans, ask again in two seconds; the scan itself
         // takes five.
         "clearTimeout(timer);if(d.scanning)timer=setTimeout(load,2000);}"
         // The strip in percent of the row; the buttons light up for the
         // edge or the middle the offset stands at.
         // 203 dpi, 8 dots to the millimetre; a tenth only where it is one.
         "function mm(v){return String(Math.round(v*10/8)/10);}"
         "function pos(d){const p=d.pos,row=p.row||1,l=$('pl');"
         "l.style.left=(p.cx*100/row)+'%';l.style.width=(p.cw*100/row)+'%';"
         "l.textContent=d.printer.w+' mm';$('pr').textContent=mm(p.row)+' mm';"
         // The offset is kept in dots and shown in millimetres, the unit
         // the calibration page's ruler counts in.
         "const x=$('xo');x.min=Math.ceil(p.min/8);x.max=Math.floor(p.max/8);"
         "if(document.activeElement!==x)x.value=Math.round(p.off/8);"
         "const fixed=p.min===p.max;"
         "document.querySelectorAll('#pa .btab').forEach(function(b){"
         "const a=b.dataset.a;"
         "b.classList.toggle('on',a==='left'?p.off===p.min:a==='right'?p.off===p.max:p.off===0);"
         "b.disabled=fixed;});"
         "x.disabled=fixed;$('xm').disabled=fixed||p.off<=p.min;$('xp').disabled=fixed||p.off>=p.max;}"
         // The roll list, by name with its size; the loaded one selected.
         "function rollSize(m){return m.cont?P.receipt:P.rollSize.replace('{w}',mm(m.w)).replace('{h}',mm(m.h));}"
         "function roll(md){"
         "const f=$('mr-f'),sel=$('mr'),z=$('mr-z');"
         "if(!md||md.state==='unknown'){f.style.display='none';return;}"
         "f.style.display='';"
         "if(md.state==='legacy'){sel.style.display='none';z.textContent=P.legacy;return;}"
         "sel.style.display='';"
         "if(document.activeElement!==sel){sel.textContent='';"
         "md.list.forEach(function(m){const o=document.createElement('option');"
         "o.value=m.id;o.textContent=m.name+'  ('+rollSize(m)+')';sel.appendChild(o);});"
         "sel.value=md.loaded;}"
         "const cur=md.list.find(function(m){return m.id===md.loaded;});"
         "z.textContent=cur?rollSize(cur):'';}"
         "function setOff(v){postFlash('/api/printer/offset',String(v),'xo-s',3000).then(load);}"
         "function load(){getJson('/api/printer').then(function(d){if(d)paint(d);});}"
         // The box already shows what was asked for, so a failure has to put
         // it back. Same shape as every switch on the settings page.
         "$('bl').addEventListener('change',function(){"
         "const want=$('bl').checked;"
         "post('/api/ble',want?'1':'0').then(function(r){"
         "if(!r.ok)$('bl').checked=!want;"
         "flash('bl-s',r.ok?WS.ok:WS.err,!r.ok,4000);load();});});"
         "$('sc').addEventListener('click',function(){"
         "postFlash('/api/printer/scan','','dv-s',4000).then(function(){setTimeout(load,500);});});"
         "$('pm').addEventListener('change',function(){"
         "postFlash('/api/printer/model',$('pm').value,'pm-s',4000).then(load);});"
         "$('sl').addEventListener('change',function(){"
         "postFlash('/api/printer/light',$('sl').value,'sl-s',4000).then(load);});"
         "$('pf').addEventListener('change',function(){"
         "postFlash('/api/printer/fit',$('pf').value,'pf-s',4000).then(load);});"
         "$('ps').addEventListener('change',function(){"
         "postFlash('/api/printer/media',$('ps').value,'ps-s',4000).then(load);});"
         // The print takes about ten seconds on the scale; the verdict is
         // fetched after that and shown on the last line.
         "$('tb').addEventListener('click',function(){"
         "postFlash('/api/printer/test','','tb-s',4000).then(function(){setTimeout(load,12000);});});"
         "document.querySelectorAll('#pa .btab').forEach(function(b){"
         "b.addEventListener('click',function(){setOff(b.dataset.a);});});"
         "$('xm').addEventListener('click',function(){setOff(((+$('xo').value||0)-1)*8);});"
         "$('xp').addEventListener('click',function(){setOff(((+$('xo').value||0)+1)*8);});"
         "$('xo').addEventListener('change',function(){setOff(Math.round(+$('xo').value||0)*8);});"
         "$('cb').addEventListener('click',function(){"
         "postFlash('/api/printer/calib','','cb-s',4000).then(function(){setTimeout(load,12000);});});"
         // The key goes along only when it was typed in: an untouched field
         // keeps the stored one, which the page never sees. Emptied, it
         // removes it.
         "$('bk').addEventListener('input',function(){keyDirty=true;});"
         "$('bs').addEventListener('click',function(){"
         "const body=$('bh').value.trim()+(keyDirty?'\\n'+$('bk').value:'');"
         "postFlash('/api/printer/bridge',body,'bb-s',4000).then(function(r){"
         "if(r.ok){keyDirty=false;$('bk').value='';}load();});});"
         // Asked again until the scale's worker has the bridge's answer.
         "function bridgeCheck(n,id){id=id||'bb-s';getJson('/api/printer/bridge').then(function(d){"
         "if(d&&d.pending&&n<20){setTimeout(function(){bridgeCheck(n+1,id);},700);return;}"
         "if(!d){flash(id,WS.err,true);return;}"
         "flash(id,d.msg||WS.err,!d.ok);load();});}"
         "$('mr').addEventListener('change',function(){"
         "flash('mr-s',P.checking,false);"
         "post('/api/printer/bridge/loaded',$('mr').value).then(function(r){"
         "if(!r.ok){flash('mr-s',r.text||WS.err,true);load();return;}"
         "setTimeout(function(){bridgeCheck(0,'mr-s');},700);});});"
         "$('bc').addEventListener('click',function(){"
         "flash('bb-s',P.checking,false);"
         "post('/api/printer/bridge/check','').then(function(r){"
         "if(!r.ok){flash('bb-s',r.text||WS.err,true);return;}"
         "setTimeout(function(){bridgeCheck(0);},700);});});"
         "$('fb').addEventListener('click',function(){"
         "postFlash('/api/printer/forget','','pd-s',4000).then(load);});"
         "load();"
         "</script>");
  return h;
}

// A test print or the calibration page can start: a printer set, and for a
// BLE model the switch on and the stack free. The bridge needs neither.
static bool printReady(WebServer &srv) {
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  if (!labelPrinterConfigured(c)) { srv.send(409, "text/plain", T(STR_PRN_ERR_NO_PRINTER)); return false; }
  if (labelPrinterViaBridge(c.model)) return true;
  if (!bleEnabled()) { srv.send(409, "text/plain", T(STR_PRN_ERR_BLE_OFF)); return false; }
  if (bleStackStuck()) { srv.send(409, "text/plain", T(STR_PRN_ERR_STUCK)); return false; }
  return true;
}

// "printbridge.local", "192.168.0.50:8080", also pasted as "http://host/":
// stored as host and port only. Letters, digits, dots, dashes; false for
// anything else, so the address can go into a request line unescaped.
static bool cleanBridgeHost(String v, char* out, size_t n) {
  v.trim();
  if (v.startsWith("http://")) v = v.substring(7);
  while (v.endsWith("/")) v.remove(v.length() - 1);
  if (v.length() >= n) return false;
  int colons = 0;
  for (size_t i = 0; i < v.length(); i++) {
    const char ch = v[i];
    if (ch == ':') { if (++colons > 1 || i == 0 || i + 1 == v.length()) return false; continue; }
    if (colons && !isdigit((unsigned char)ch)) return false;
    if (!isalnum((unsigned char)ch) && ch != '.' && ch != '-') return false;
  }
  snprintf(out, n, "%s", v.c_str());
  return true;
}

static void routes(WebServer &srv) {
  // "host" or "host\nkey": the key only when the page's field was typed in,
  // an empty one removing it. An empty host clears the bridge.
  srv.on("/api/printer/bridge", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const String v = srv.arg("plain");
    const int nl = v.indexOf('\n');
    LabelPrinterConfig c = labelPrinterLoadConfig();
    if (!cleanBridgeHost(nl < 0 ? v : v.substring(0, nl), c.bridge_host, sizeof(c.bridge_host))) {
      srv.send(400, "text/plain", T(STR_W_P_BRIDGE_HOST_BAD));
      return;
    }
    if (nl >= 0) {
      String key = v.substring(nl + 1);
      key.trim();
      for (size_t i = 0; i < key.length(); i++)
        if ((unsigned char)key[i] <= 0x20 || (unsigned char)key[i] >= 0x7f || key.length() >= sizeof(c.bridge_key)) {
          srv.send(400, "text/plain", T(STR_W_P_BRIDGE_KEY_BAD));
          return;
        }
      snprintf(c.bridge_key, sizeof(c.bridge_key), "%s", key.c_str());
    }
    const bool ok = labelPrinterSaveConfig(c);
    logSDf("Web: print bridge -> %s%s", c.bridge_host[0] ? c.bridge_host : "-",
           nl >= 0 ? (c.bridge_key[0] ? ", key set" : ", key removed") : "");
    srv.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  // Asks the bridge's GET /api/status on the web worker: a bridge that is
  // not there costs the loop nothing. The page polls GET for the verdict.
  srv.on("/api/printer/bridge/check", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const LabelPrinterConfig c = labelPrinterLoadConfig();
    if (!c.bridge_host[0]) { srv.send(409, "text/plain", T(STR_PRN_ERR_NO_PRINTER)); return; }
    if (webJobState() == WJS_DONE) webJobTake();   // somebody else's leftover
    String arg = c.bridge_host;
    arg += '\n';
    arg += c.bridge_key;
    if (!webJobStart(WJ_BRIDGE_STATUS, arg.c_str(), false)) {
      srv.send(409, "text/plain", T(STR_W_P_BRIDGE_JOB_BUSY));
      return;
    }
    srv.send(202, "application/json", "{\"pending\":true}");
  });
  // Loads another roll on the bridge, on the web worker as the check. The
  // bridge wants a key with the admin scope for it; the page polls GET.
  srv.on("/api/printer/bridge/loaded", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const LabelPrinterConfig c = labelPrinterLoadConfig();
    if (!c.bridge_host[0]) { srv.send(409, "text/plain", T(STR_PRN_ERR_NO_PRINTER)); return; }
    const String id = srv.arg("plain");
    // The bridge's slugs, [a-z0-9-]: nothing else goes into its JSON.
    bool ok = id.length() > 0 && id.length() < PB_MEDIA_ID_LEN;
    for (size_t i = 0; ok && i < id.length(); i++) {
      const char ch = id[i];
      ok = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-';
    }
    if (!ok) { srv.send(400, "text/plain", T(STR_PRN_ERR_BRIDGE_NO_ROLL)); return; }
    if (webJobState() == WJS_DONE) webJobTake();
    String arg = c.bridge_host;
    arg += '\n';
    arg += c.bridge_key;
    arg += '\n';
    arg += id;
    if (!webJobStart(WJ_BRIDGE_LOADED, arg.c_str(), false)) {
      srv.send(409, "text/plain", T(STR_W_P_BRIDGE_JOB_BUSY));
      return;
    }
    logSDf("Web: print bridge roll -> %s", id.c_str());
    srv.send(202, "application/json", "{\"pending\":true}");
  });

  srv.on("/api/printer/bridge", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    if (webJobKind() == WJ_BRIDGE_LOADED && webJobState() == WJS_DONE) {
      const int code = webJobResult().code;
      webJobTake();
      const LabelPrinterConfig c = labelPrinterLoadConfig();
      String msg;
      bool ok = false;
      PrintBridgeMedia m;
      if (code == 200 && printBridgeLoadedMedia(c.bridge_host, &m)) {
        ok = true;
        char b[PB_MEDIA_NAME_LEN + 48];
        snprintf(b, sizeof(b), T(STR_W_P_ROLL_LOADED), m.name);
        msg = b;
      } else if (code <= 0) msg = T(STR_PRN_ERR_BRIDGE_UNREACH);
      else if (code == 401) msg = T(STR_PRN_ERR_BRIDGE_AUTH);
      else if (code == 403) msg = T(STR_W_P_ROLL_ADMIN);
      else if (code == 404) msg = T(STR_PRN_ERR_BRIDGE_NO_ROLL);
      else msg = T(STR_PRN_ERR_BRIDGE_REFUSED);
      logSDf("Web: print bridge roll -> %d", code);
      String j = F("{\"pending\":false,\"ok\":");
      j += ok ? F("true") : F("false");
      j += F(",\"msg\":\"");
      j += jsonText(msg.c_str());
      j += F("\"}");
      srv.send(200, "application/json", j);
      return;
    }
    if (webJobKind() != WJ_BRIDGE_STATUS || webJobState() == WJS_RUNNING) {
      srv.send(200, "application/json", "{\"pending\":true}");
      return;
    }
    if (webJobState() != WJS_DONE) {
      srv.send(200, "application/json", "{\"pending\":false,\"ok\":false}");
      return;
    }
    const PrintBridgeStatus st = webJobBridgeStatus();
    webJobTake();
    String msg;
    bool ok = false;
    if (st.http <= 0) msg = T(STR_PRN_ERR_BRIDGE_UNREACH);
    else if (st.http == 401) msg = T(STR_PRN_ERR_BRIDGE_AUTH);
    else if (st.http != 200 || !st.reachable) msg = T(STR_W_P_BRIDGE_NOT_ONE);
    else {
      msg = T(STR_W_P_BRIDGE_REACH);
      if (st.version[0]) { msg += F(" (v"); msg += st.version; msg += ')'; }
      if (!st.printer_set) { msg += F(". "); msg += T(STR_PRN_ERR_BRIDGE_NO_PRN); }
      else {
        ok = true;
        msg += F(". ");
        msg += T(STR_PRN_TITLE);
        msg += F(": ");
        msg += st.printer_name[0] ? st.printer_name : st.printer_address;
        if (st.printer_name[0]) { msg += ' '; msg += st.printer_address; }
        if (st.battery >= 0) {
          char b[32];
          snprintf(b, sizeof(b), T(STR_W_P_BRIDGE_BATTERY), st.battery);
          msg += F(", ");
          msg += b;
        }
      }
      if (st.busy) { msg += F(". "); msg += T(STR_PRN_ERR_BRIDGE_BUSY); }
      // The roll it has loaded, which is what the next label is laid out for.
      const LabelPrinterConfig c = labelPrinterLoadConfig();
      PrintBridgeMedia m;
      if (printBridgeLoadedMedia(c.bridge_host, &m)) {
        uint16_t w = 0, h = 0;
        char b[PB_MEDIA_NAME_LEN + 64];
        snprintf(b, sizeof(b), T(STR_W_P_ROLL_LOADED), m.name);
        msg += F(". ");
        msg += b;
        if (m.roll.continuous) { msg += F(", "); msg += T(STR_PRN_ROLL_RECEIPT); }
        else if (labelLayoutForRoll(m.roll, &w, &h)) {
          snprintf(b, sizeof(b), ", %u x %u mm", (unsigned)(w / LABEL_DOTS_PER_MM),
                   (unsigned)(h / LABEL_DOTS_PER_MM));
          msg += b;
        }
      } else if (!st.api) {
        msg += F(". ");
        msg += T(STR_W_P_ROLL_LEGACY);
      } else {
        msg += F(". ");
        msg += T(STR_PRN_ERR_BRIDGE_NO_ROLL);
      }
    }
    logSDf("Web: print bridge check -> %d %s", st.http, ok ? "ok" : "not ready");
    String j = F("{\"pending\":false,\"ok\":");
    j += ok ? F("true") : F("false");
    j += F(",\"msg\":\"");
    j += jsonText(msg.c_str());
    j += F("\"}");
    srv.send(200, "application/json", j);
  });

  srv.on("/api/printer", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    srv.send(200, "application/json", stateJson());
  });

  // State, not a toggle: the browser sends what it wants to be, like every
  // other switch. The header chip and an open Bluetooth screen follow through
  // the same flag the touchscreen switch raises.
  srv.on("/api/printer/light", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const String v = srv.arg("plain");
    const bool ok = v.length() == 1 && v[0] >= '0' && v[0] < '0' + LIGHT_LEVEL_COUNT;
    if (ok) statusLightSetLevel((StatusLightLevel)(v[0] - '0'));
    srv.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  srv.on("/api/ble", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const bool on = (srv.arg("plain").toInt() != 0);
    bleSetEnabled(on);
    if (!on) bleDevicesForget();
    bluetooth_rebuild_pending = true;
    logSDf("Web: Bluetooth -> %s", on ? "ON" : "OFF");
    srv.send(200, "application/json", on ? "{\"ok\":true,\"v\":1}"
                                         : "{\"ok\":true,\"v\":0}");
  });

  // Parks the scan; the loop runs it under the overlay, the page polls.
  srv.on("/api/printer/scan", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    if (!bleEnabled()) { srv.send(409, "text/plain", T(STR_PRN_ERR_BLE_OFF)); return; }
    if (bleStackStuck()) { srv.send(409, "text/plain", T(STR_PRN_ERR_STUCK)); return; }
    ble_scan_pending = true;
    logSD("Web: BLE scan requested");
    srv.send(200, "text/plain", T(STR_W_P_QUEUED));
  });

  // The address of a device the last scan saw becomes the printer. Only
  // those: an address typed by hand has no name and was never seen.
  srv.on("/api/printer/device", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const String want = srv.arg("plain");
    for (int i = 0; i < bleDevicesCount(); i++) {
      const BleDevice* d = bleDevicesAt(i);
      if (!d || want != d->address) continue;
      LabelPrinterConfig c = labelPrinterLoadConfig();
      snprintf(c.name, sizeof(c.name), "%s", d->name);
      snprintf(c.address, sizeof(c.address), "%s", d->address);
      const bool ok = labelPrinterSaveConfig(c);
      logSDf("Web: printer is %s", d->address);
      srv.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
      return;
    }
    srv.send(404, "text/plain", T(STR_BT_NONE_FOUND));
  });

  srv.on("/api/printer/model", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const int m = srv.arg("plain").toInt();
    if (labelPrinterProfile((LabelPrinterModel)m).model == LP_MODEL_NONE) {
      srv.send(400, "text/plain", "unknown model");
      return;
    }
    LabelPrinterConfig c = labelPrinterLoadConfig();
    c.model = (LabelPrinterModel)m;
    const bool ok = labelPrinterSaveConfig(c);
    logSDf("Web: printer model -> %s", labelPrinterProfile(c.model).name);
    srv.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  // "WxH" in millimetres, checked against what the model takes.
  srv.on("/api/printer/fit", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const String v = srv.arg("plain");
    bool ok = v.length() == 1 && v[0] >= '0' && v[0] < '0' + LABEL_FIT_COUNT;
    if (ok) {
      LabelPrinterConfig c = labelPrinterLoadConfig();
      c.fit = (uint8_t)(v[0] - '0');
      ok = labelPrinterSaveConfig(c);
    }
    srv.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  srv.on("/api/printer/media", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const String v = srv.arg("plain");
    const int x = v.indexOf('x');
    const long w = x > 0 ? strtol(v.c_str(), nullptr, 10) : 0;
    const long l = x > 0 ? strtol(v.c_str() + x + 1, nullptr, 10) : 0;
    LabelPrinterConfig c = labelPrinterLoadConfig();
    const LabelPrinterProfile& p = labelPrinterProfile(c.model);
    if (w < p.min_width_mm || w > p.max_width_mm || l < p.min_length_mm || l > p.max_length_mm) {
      srv.send(400, "text/plain", T(STR_PRN_ERR_MEDIA));
      return;
    }
    c.media_width_mm = (uint16_t)w;
    c.media_length_mm = (uint16_t)l;
    const bool ok = labelPrinterSaveConfig(c);
    logSDf("Web: label stock -> %ldx%ld mm", w, l);
    srv.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  // Parks the test print; the loop renders and prints it under the overlay
  // and shows the verdict on the device. The page fetches it afterwards.
  srv.on("/api/printer/test", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    if (!printReady(srv)) return;
    printer_test_pending = true;
    logSD("Web: test print requested");
    srv.send(200, "text/plain", T(STR_W_P_QUEUED));
  });

  // A number of dots, or "left" and "right" for a roll against a wall: those
  // are stored beyond the head and clamped when used, so they hold for every
  // label width.
  srv.on("/api/printer/offset", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const String v = srv.arg("plain");
    LabelPrinterConfig c = labelPrinterLoadConfig();
    // Not stored without a printer (its address is the key), so not "ok".
    if (!labelPrinterConfigured(c)) { srv.send(409, "text/plain", T(STR_PRN_ERR_NO_PRINTER)); return; }
    if (v == "left")       c.x_offset = LP_OFFSET_LEFT;
    else if (v == "right") c.x_offset = LP_OFFSET_RIGHT;
    else {
      // Clamped here too, so the stored number is the one the page shows.
      int16_t lo, hi;
      labelPrinterOffsetRange(c, &lo, &hi);
      const long n = strtol(v.c_str(), nullptr, 10);
      c.x_offset = (int16_t)(n < lo ? lo : n > hi ? hi : n);
    }
    const bool ok = labelPrinterSaveConfig(c);
    logSDf("Web: label offset -> %s (%d dots)", v.c_str(), (int)labelPrinterOffset(c));
    srv.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  // Parks the calibration page, the same way as the test print.
  srv.on("/api/printer/calib", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    if (!printReady(srv)) return;
    printer_calib_pending = true;
    logSD("Web: calibration page requested");
    srv.send(200, "text/plain", T(STR_W_P_QUEUED));
  });

  srv.on("/api/printer/forget", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_PRINTER))) return;
    const bool ok = labelPrinterForget();
    logSD("Web: printer forgotten");
    srv.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });
}

extern const WebPage PAGE_PRINTER;
const WebPage PAGE_PRINTER = {
  "/printer", label, GATE_CONFIG, nullptr,
  body, routes
};
