/*
  LED Lamp 8x32 - firmware for ESP32-C3 SuperMini                  version 1.2
  ---------------------------------------------------------------------------
  WS2812B 8x32 matrix wrapped around a cylinder (32 columns around, 8 rows).
  - Web app: http://lampada.local (or the lamp's IP). English / Italian.
  - First boot: Wi-Fi network "Lampada-LED" (password lampada123) to set up Wi-Fi
  - TTP223 touch: tap = on/off, double tap = next effect,
    triple tap = start/stop timer, hold = brightness
  - Timer, drawing from the phone, scrolling text, 19 animated effects
  - Current limit; when plugged into a computer over USB the limit drops to 400 mA

  Build: Espressif "esp32" core 3.x + FastLED 3.9 or later.
  Board: ESP32C3 Dev Module · USB CDC On Boot: Enabled · Flash Mode: DIO ·
         Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA)
*/

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <Preferences.h>
#include <FastLED.h>
#include "font5x7.h"
#include "webpage.h"

// ------------------------- HARDWARE (ESP32-C3 SuperMini) -------------------------
#define PIN_LED        4      // matrix DIN (through a 330 ohm resistor)
#define PIN_TOUCH      3      // TTP223 SIG output
#define PIN_ONBOARD    8      // SuperMini blue LED (active LOW)
#define W              32
#define H              8
#define NUM_LEDS       (W * H)
#define FW_VERSION     "1.2.0"
#define SETTINGS_VER   3
#define USB_LIMIT_MA   400

static const char* AP_SSID = "Lampada-LED";
static const char* AP_PASS = "lampada123";
static const char* HOSTNAME = "lampada";

CRGB leds[NUM_LEDS];
WebServer server(80);
DNSServer dns;
Preferences prefs;

// ------------------------- SETTINGS -------------------------
struct Settings {
  bool     on        = true;
  uint8_t  bri       = 90;
  uint8_t  fx        = 1;
  uint8_t  spd       = 150;         // 150 = speed 1x
  uint32_t col       = 0xFFB060;    // warm white
  char     txt[96]   = "HELLO! <3";
  bool     txtRb     = false;       // rainbow text
  uint16_t maxmA     = 2500;
  uint8_t  rot       = 0;
  bool     flipX     = true;
  bool     flipY     = false;
  bool     colMajor  = true;
  uint8_t  touchHigh = 1;
  uint8_t  txPower   = 34;          // 8.5 dBm: the SuperMini antenna is unstable at full power
  uint8_t  lang      = 0;           // 0 = English, 1 = Italiano
  char     ssid[33]  = "";
  char     pass[65]  = "";
  uint8_t  timerMin  = 25;
} S;

CRGB drawBuf[NUM_LEDS];             // drawing: index y*W + x, y = 0 at the top
bool dirty = false, drawDirty = false;
uint32_t dirtyAt = 0;
bool testMode = false, apActive = false, usbLimit = false;
uint32_t staConnectedAt = 0;
uint8_t curBri = 0;

double T = 0;                       // time scaled by the speed slider (s)
float SDT = 0;                      // frame duration, scaled (s)

bool timerActive = false;
uint32_t tmrEnd = 0, tmrDur = 1;
uint8_t timerPrevFx = 1;

uint32_t wifiDisc = 0;              // Wi-Fi diagnostics
uint8_t wifiLastReason = 0;
bool everConnected = false;

enum { FX_SOLID, FX_RAINBOW, FX_SPIRAL, FX_BREATH, FX_FIRE, FX_PLASMA, FX_RAIN, FX_TWINKLE,
       FX_LAVA, FX_OCEAN, FX_TEXT, FX_DNA, FX_BARBER, FX_AQUARIUM, FX_LIFE, FX_SNAKE,
       FX_CANDLE, FX_AURORA, FX_FIREWORKS, FX_TIMER, FX_DRAW, FX_COUNT };
// keys only: the web app shows the names in the chosen language
static const char* FX_KEYS[FX_COUNT] = {
  "solid", "rainbow", "spiral", "breath", "fire", "plasma", "rain", "twinkle",
  "lava", "ocean", "text", "dna", "barber", "aquarium", "life", "snake",
  "candle", "aurora", "fireworks", "timer", "draw"
};
// effect numbers of version 1.1 -> 1.2 (removed effects become Rainbow)
static const uint8_t FX_FROM_V11[24] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 1, 1, 11, 12, 13, 14, 15, 16, 17, 18, 1, 1, 20 };

// ------------------------- CYLINDER MAPPING -------------------------
uint16_t XY(int x, int y) {
  x = ((x % W) + W) % W;
  if (y < 0 || y >= H) return NUM_LEDS;
  x = (x + S.rot) % W;
  if (S.flipX) x = W - 1 - x;
  if (S.flipY) y = H - 1 - y;
  if (S.colMajor) return (x & 1) ? x * H + (H - 1 - y) : x * H + y;
  return (y & 1) ? y * W + (W - 1 - x) : y * W + x;
}
CRGB nullPixel;
inline void clearLeds() { fill_solid(leds, NUM_LEDS, CRGB::Black); }
inline CRGB& px(int x, int y) {
  uint16_t i = XY(x, y);
  if (i < NUM_LEDS) return leds[i];
  nullPixel = CRGB::Black;
  return nullPixel;
}

// ------------------------- TEXT -------------------------
String toFontText(const char* s) {
  String out;
  for (size_t i = 0; s[i];) {
    uint8_t c = s[i];
    if (c == '<' && s[i + 1] == '3') { out += (char)0x7F; i += 2; continue; }
    if (c < 0x80) { out += (char)((c >= 32 && c <= 126) ? c : '?'); i++; continue; }
    if ((c & 0xE0) == 0xC0 && s[i + 1]) {
      uint16_t u = ((c & 0x1F) << 6) | (s[i + 1] & 0x3F);
      char b = '?';
      if (u >= 0xC0 && u <= 0xC5) b = 'A'; else if (u >= 0xE0 && u <= 0xE5) b = 'a';
      else if (u >= 0xC8 && u <= 0xCB) b = 'E'; else if (u >= 0xE8 && u <= 0xEB) b = 'e';
      else if (u >= 0xCC && u <= 0xCF) b = 'I'; else if (u >= 0xEC && u <= 0xEF) b = 'i';
      else if (u >= 0xD2 && u <= 0xD6) b = 'O'; else if (u >= 0xF2 && u <= 0xF6) b = 'o';
      else if (u >= 0xD9 && u <= 0xDC) b = 'U'; else if (u >= 0xF9 && u <= 0xFC) b = 'u';
      else if (u == 0xB0) b = 'o';
      out += b; i += 2; continue;
    }
    i++; while ((s[i] & 0xC0) == 0x80) i++;
    out += '?';
  }
  return out;
}
void drawChar(int x, char ch, CRGB color) {
  const uint8_t* g = (ch == 0x7F) ? GLYPH_HEART : FONT5X7[(uint8_t)ch - 32];
  for (int c = 0; c < 5; c++) {
    uint8_t bits = pgm_read_byte(g + c);
    for (int r = 0; r < 7; r++) if (bits & (1 << r)) px(x + c, H - 1 - r) = color;
  }
}
String fontText;
CRGB userColor() { return CRGB((S.col >> 16) & 0xFF, (S.col >> 8) & 0xFF, S.col & 0xFF); }

void markDirty() { dirty = true; dirtyAt = millis(); }
void setFx(uint8_t f) {
  if (f >= FX_COUNT) f = FX_RAINBOW;
  if (f != FX_TIMER && timerActive) timerActive = false;
  S.fx = f; S.on = true; testMode = false;
  clearLeds();
  markDirty();
}
void timerStart(uint16_t minutes) {
  minutes = constrain(minutes, 1, 99);
  if (S.fx != FX_TIMER) timerPrevFx = S.fx;
  tmrDur = (uint32_t)minutes * 60000UL;
  tmrEnd = millis() + tmrDur;
  timerActive = true;
  S.timerMin = minutes;
  S.fx = FX_TIMER; S.on = true; testMode = false;
  markDirty();
}
void timerFinish() {
  timerActive = false;
  S.fx = (timerPrevFx == FX_TIMER) ? FX_RAINBOW : timerPrevFx;
  clearLeds();
  markDirty();
}

#include "effetti.h"

// ------------------------- RENDER -------------------------
void renderEffect() {
  switch (S.fx) {
    case FX_SOLID: fxSolid(); break;           case FX_RAINBOW: fxRainbow(); break;
    case FX_SPIRAL: fxSpiral(); break;         case FX_BREATH: fxBreath(); break;
    case FX_FIRE: fxFire(); break;             case FX_PLASMA: fxPlasma(); break;
    case FX_RAIN: fxRain(); break;             case FX_TWINKLE: fxTwinkle(); break;
    case FX_LAVA: fxLava(); break;             case FX_OCEAN: fxOcean(); break;
    case FX_TEXT: fxText(); break;             case FX_DNA: fxDNA(); break;
    case FX_BARBER: fxBarber(); break;         case FX_AQUARIUM: fxAquarium(); break;
    case FX_LIFE: fxLife(); break;             case FX_SNAKE: fxSnake(); break;
    case FX_CANDLE: fxCandle(); break;         case FX_AURORA: fxAurora(); break;
    case FX_FIREWORKS: fxFireworks(); break;   case FX_TIMER: fxTimer(); break;
    case FX_DRAW: fxDraw(); break;
    default: fxRainbow(); break;
  }
}

// Orientation test: column 0 red, "R" on the front, blue arrow pointing up
void fxTest() {
  clearLeds();
  for (int y = 0; y < H; y++) px(0, y) = CRGB::Red;
  px(1, 0) = CRGB::Green;
  drawChar(FRONT - 3, 'R', CRGB::White);
  for (int y = 0; y < H; y++) px(FRONT + 8, y) = CRGB::Blue;
  px(FRONT + 7, H - 2) = CRGB::Blue; px(FRONT + 9, H - 2) = CRGB::Blue;
}

// ------------------------- STORAGE -------------------------
void loadSettings() {
  prefs.begin("lamp", true);
  if (prefs.isKey("ok")) {
    uint8_t ver = prefs.getUChar("sv", 1);
    S.on = prefs.getBool("on", S.on);           S.bri = prefs.getUChar("bri", S.bri);
    S.fx = prefs.getUChar("fx", S.fx);          S.spd = prefs.getUChar("spd", S.spd);
    S.col = prefs.getUInt("col", S.col);        prefs.getString("txt", S.txt, sizeof(S.txt));
    S.txtRb = prefs.getBool("trb", S.txtRb);
    S.maxmA = prefs.getUShort("ma", S.maxmA);   S.rot = prefs.getUChar("rot", S.rot);
    S.flipX = prefs.getBool("fx_x", S.flipX);   S.flipY = prefs.getBool("fx_y", S.flipY);
    S.colMajor = prefs.getBool("colm", S.colMajor);
    S.touchHigh = prefs.getUChar("th", S.touchHigh);
    S.txPower = prefs.getUChar("txp", S.txPower);
    S.lang = prefs.getUChar("lang", S.lang);
    prefs.getString("ssid", S.ssid, sizeof(S.ssid));
    prefs.getString("pass", S.pass, sizeof(S.pass));
    S.timerMin = prefs.getUChar("tmin", 25);
    if (ver < 2) {                               // from 1.0: mirrored text, new speed scale
      S.flipX = !S.flipX;
      S.spd = 150;
    }
    if (ver < 3) {                               // from 1.1: effects renumbered, rainbow colour -> option
      S.fx = S.fx < 24 ? FX_FROM_V11[S.fx] : FX_RAINBOW;
      if (S.col == 0xFFFFFE) { S.col = 0xFFB060; S.txtRb = true; }
      S.lang = 1;                                // existing lamps were set up in Italian
    }
    if (ver < SETTINGS_VER) { dirty = true; dirtyAt = 0; }
  }
  if (prefs.getBytesLength("draw") == sizeof(drawBuf)) prefs.getBytes("draw", drawBuf, sizeof(drawBuf));
  prefs.end();
  if (S.fx >= FX_COUNT || S.fx == FX_TIMER) S.fx = FX_RAINBOW;
  if (S.maxmA < 300) S.maxmA = 300;
  if (S.lang > 1) S.lang = 0;
}
void saveSettings() {
  prefs.begin("lamp", false);
  prefs.putBool("ok", true);                  prefs.putUChar("sv", SETTINGS_VER);
  prefs.putBool("on", S.on);                  prefs.putUChar("bri", S.bri);
  prefs.putUChar("fx", S.fx == FX_TIMER ? timerPrevFx : S.fx);
  prefs.putUChar("spd", S.spd);               prefs.putUInt("col", S.col);
  prefs.putString("txt", S.txt);              prefs.putBool("trb", S.txtRb);
  prefs.putUShort("ma", S.maxmA);             prefs.putUChar("rot", S.rot);
  prefs.putBool("fx_x", S.flipX);             prefs.putBool("fx_y", S.flipY);
  prefs.putBool("colm", S.colMajor);          prefs.putUChar("th", S.touchHigh);
  prefs.putUChar("txp", S.txPower);           prefs.putUChar("lang", S.lang);
  prefs.putString("ssid", S.ssid);            prefs.putString("pass", S.pass);
  prefs.putUChar("tmin", S.timerMin);
  if (drawDirty) { prefs.putBytes("draw", drawBuf, sizeof(drawBuf)); drawDirty = false; }
  prefs.end();
  dirty = false;
}

void applyPower() { FastLED.setMaxPowerInVoltsAndMilliamps(5, usbLimit ? min<uint16_t>(S.maxmA, USB_LIMIT_MA) : S.maxmA); }
void usbCheck() {
  static uint32_t last = 0;
  if (millis() - last < 500) return;
  last = millis();
  bool plugged = HWCDC::isPlugged();               // is a computer connected to the board's USB?
  if (plugged != usbLimit) { usbLimit = plugged; applyPower(); }
}

// ------------------------- TOUCH -------------------------
// 1 tap = on/off · 2 = next effect · 3 = timer · hold = brightness
void handleTouch() {
  static bool last = false, longPress = false;
  static uint32_t downAt = 0, upAt = 0, lastRamp = 0;
  static uint8_t taps = 0;
  static int8_t rampDir = 1;
  bool raw = digitalRead(PIN_TOUCH);
  bool pressed = S.touchHigh ? raw : !raw;
  uint32_t now = millis();

  if (pressed && !last) { downAt = now; longPress = false; }
  if (pressed && downAt && now - downAt > 600) {
    if (!longPress) {
      longPress = true; taps = 0;
      if (!S.on) S.on = true;
      if (S.bri >= 250) rampDir = -1; else if (S.bri <= 10) rampDir = 1;
    }
    if (now - lastRamp > 25) { lastRamp = now; S.bri = constrain(S.bri + rampDir * 3, 5, 255); markDirty(); }
  }
  if (!pressed && last) {
    if (longPress) rampDir = -rampDir;
    else if (now - downAt > 30) { taps++; upAt = now; }
    downAt = 0;
  }
  if (!pressed && taps > 0 && now - upAt > 380) {
    if (taps == 1) { S.on = !S.on; testMode = false; }
    else if (taps == 2) {
      uint8_t f = S.fx;
      do { f = (f + 1) % FX_COUNT; } while (f == FX_TIMER);
      setFx(f);
    } else {
      if (timerActive) timerFinish(); else timerStart(S.timerMin);
    }
    taps = 0; markDirty();
  }
  last = pressed;
}

// ------------------------- WEB -------------------------
inline const char* tr(const char* en, const char* it) { return S.lang ? it : en; }
String jsonEscape(const char* s) {
  String o;
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') { o += '\\'; o += *s; }
    else if ((uint8_t)*s < 32) o += ' ';
    else o += *s;
  }
  return o;
}
const char* resetReasonKey() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "poweron";
    case ESP_RST_SW: return "sw";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "wdt";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_EXT: return "ext";
    default: return "other";
  }
}
String stateJson() {
  char colhex[8]; snprintf(colhex, sizeof(colhex), "%06X", (unsigned)(S.col & 0xFFFFFF));
  bool conn = WiFi.status() == WL_CONNECTED;
  String j; j.reserve(1100);
  j += "{\"on\":"; j += S.on ? 1 : 0;
  j += ",\"bri\":"; j += S.bri;
  j += ",\"fx\":"; j += S.fx;
  j += ",\"spd\":"; j += S.spd;
  j += ",\"col\":\""; j += colhex; j += "\"";
  j += ",\"txt\":\""; j += jsonEscape(S.txt); j += "\"";
  j += ",\"trb\":"; j += S.txtRb ? 1 : 0;
  j += ",\"ma\":"; j += S.maxmA;
  j += ",\"usb\":"; j += usbLimit ? 1 : 0;
  j += ",\"rot\":"; j += S.rot;
  j += ",\"flx\":"; j += S.flipX ? 1 : 0;
  j += ",\"fly\":"; j += S.flipY ? 1 : 0;
  j += ",\"colm\":"; j += S.colMajor ? 1 : 0;
  j += ",\"th\":"; j += S.touchHigh;
  j += ",\"txp\":"; j += S.txPower;
  j += ",\"lang\":\""; j += S.lang ? "it" : "en"; j += "\"";
  j += ",\"test\":"; j += testMode ? 1 : 0;
  j += ",\"ssid\":\""; j += jsonEscape(S.ssid); j += "\"";
  j += ",\"ip\":\""; j += conn ? WiFi.localIP().toString() : String(""); j += "\"";
  j += ",\"rssi\":"; j += conn ? WiFi.RSSI() : 0;
  j += ",\"chn\":"; j += conn ? WiFi.channel() : 0;
  j += ",\"ap\":"; j += apActive ? 1 : 0;
  j += ",\"tmin\":"; j += S.timerMin;
  j += ",\"tr\":"; j += timerActive ? (int32_t)max<int32_t>(0, (int32_t)(tmrEnd - millis()) / 1000) : -1;
  j += ",\"ver\":\"" FW_VERSION "\"";
  j += ",\"up\":"; j += (uint32_t)(millis() / 1000);
  j += ",\"rr\":\""; j += resetReasonKey(); j += "\"";
  j += ",\"heap\":"; j += (uint32_t)ESP.getFreeHeap();
  j += ",\"mheap\":"; j += (uint32_t)ESP.getMinFreeHeap();
  j += ",\"disc\":"; j += wifiDisc;
  j += ",\"dr\":\""; j += wifiDisc ? WiFi.disconnectReasonName((wifi_err_reason_t)wifiLastReason) : ""; j += "\"";
  j += ",\"fxk\":[";
  for (int i = 0; i < FX_COUNT; i++) { if (i) j += ","; j += "\""; j += FX_KEYS[i]; j += "\""; }
  j += "]}";
  return j;
}
void sendState() { server.send(200, "application/json", stateJson()); }

void handleSet() {
  auto has = [](const char* k) { return server.hasArg(k); };
  auto num = [](const char* k) { return server.arg(k).toInt(); };
  if (has("on"))  { S.on = num("on") != 0; if (!S.on) testMode = false; }
  if (has("bri")) S.bri = constrain(num("bri"), 1, 255);
  if (has("txt")) { strlcpy(S.txt, server.arg("txt").c_str(), sizeof(S.txt)); fontText = toFontText(S.txt); }
  if (has("trb")) S.txtRb = num("trb") != 0;
  if (has("fx"))  { int f = num("fx"); if (f >= 0 && f < FX_COUNT) { if (f == FX_TIMER) timerStart(S.timerMin); else setFx(f); } }
  if (has("spd")) S.spd = constrain(num("spd"), 0, 255);
  if (has("col")) S.col = strtoul(server.arg("col").c_str(), nullptr, 16) & 0xFFFFFF;
  if (has("ma"))  { S.maxmA = constrain(num("ma"), 300, 10000); applyPower(); }
  if (has("rot")) S.rot = constrain(num("rot"), 0, W - 1);
  if (has("flx")) S.flipX = num("flx") != 0;
  if (has("fly")) S.flipY = num("fly") != 0;
  if (has("colm")) S.colMajor = num("colm") != 0;
  if (has("th"))  S.touchHigh = num("th") ? 1 : 0;
  if (has("txp")) { S.txPower = num("txp"); WiFi.setTxPower((wifi_power_t)S.txPower); }
  if (has("lang")) S.lang = server.arg("lang") == "it" ? 1 : 0;
  if (has("test")) { testMode = num("test") != 0; if (testMode) S.on = true; }
  if (has("tmin")) S.timerMin = constrain(num("tmin"), 1, 99);
  markDirty();
  sendState();
}
void handleTimer() {
  if (server.hasArg("stop")) { if (timerActive) timerFinish(); }
  else timerStart(server.hasArg("min") ? server.arg("min").toInt() : S.timerMin);
  sendState();
}
int hexv(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
void handleDraw() {
  String d = server.arg("d");
  if (d.length() == NUM_LEDS * 6) {
    for (int i = 0; i < NUM_LEDS; i++) {
      const char* p = d.c_str() + i * 6;
      drawBuf[i] = CRGB(hexv(p[0]) * 16 + hexv(p[1]), hexv(p[2]) * 16 + hexv(p[3]), hexv(p[4]) * 16 + hexv(p[5]));
    }
    drawDirty = true;
    if (S.fx != FX_DRAW) setFx(FX_DRAW); else markDirty();
    S.on = true;
  }
  server.send(200, "text/plain", "ok");
}
void sendDraw() {
  String o; o.reserve(NUM_LEDS * 6);
  char b[8];
  for (int i = 0; i < NUM_LEDS; i++) { snprintf(b, sizeof(b), "%02X%02X%02X", drawBuf[i].r, drawBuf[i].g, drawBuf[i].b); o += b; }
  server.send(200, "text/plain", o);
}
void handleDrawSlot() {
  char key[4] = "d0";
  if (server.hasArg("save")) {
    key[1] = '0' + constrain(server.arg("save").toInt(), 0, 3);
    prefs.begin("lamp", false); prefs.putBytes(key, drawBuf, sizeof(drawBuf)); prefs.end();
  } else if (server.hasArg("load")) {
    key[1] = '0' + constrain(server.arg("load").toInt(), 0, 3);
    prefs.begin("lamp", true);
    if (prefs.getBytesLength(key) == sizeof(drawBuf)) prefs.getBytes(key, drawBuf, sizeof(drawBuf));
    prefs.end();
    drawDirty = true; setFx(FX_DRAW);
  }
  sendDraw();
}
String simplePage(const String& title, const String& body) {
  return "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'>"
         "<body style='font-family:system-ui,sans-serif;padding:24px;background:#111316;color:#e9ecf1'><h3>" +
         title + "</h3>" + body + "</body>";
}
void handleWifi() {
  strlcpy(S.ssid, server.arg("ssid").c_str(), sizeof(S.ssid));
  strlcpy(S.pass, server.arg("pass").c_str(), sizeof(S.pass));
  saveSettings();
  String ss = jsonEscape(S.ssid);
  server.send(200, "text/html", simplePage(tr("Saved.", "Salvato."),
    String("<p>") + tr("The lamp restarts and connects to <b>", "La lampada si riavvia e si collega a <b>") + ss + "</b>.</p><p>" +
    tr("Then open <a style='color:#ffb35c' href='http://lampada.local'>http://lampada.local</a> (or look up its IP in your router).",
       "Poi aprila su <a style='color:#ffb35c' href='http://lampada.local'>http://lampada.local</a> (o cerca il suo IP nel router).") + "</p>"));
  delay(800);
  ESP.restart();
}
void handleUpdateDone() {
  bool ok = !Update.hasError();
  server.send(200, "text/html", simplePage(
    ok ? tr("Update successful, restarting...", "Aggiornamento riuscito, riavvio...")
       : tr("Update failed: use the file LampadaLED_aggiornamento.bin", "Aggiornamento fallito: usa il file LampadaLED_aggiornamento.bin"),
    String("<a style='color:#ffb35c' href='/'>") + tr("Back", "Torna") + "</a>"));
  delay(800);
  if (ok) ESP.restart();
}
void handleUpdateUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    FastLED.clear(true);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_END) {
    Update.end(true);
  }
}
void setupWeb() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/set", HTTP_GET, handleSet);
  server.on("/api/timer", HTTP_GET, handleTimer);
  server.on("/api/draw", HTTP_POST, handleDraw);
  server.on("/api/draw", HTTP_GET, sendDraw);
  server.on("/api/drawslot", HTTP_GET, handleDrawSlot);
  server.on("/api/wifi", HTTP_POST, handleWifi);
  server.on("/api/restart", HTTP_GET, []() { server.send(200, "text/plain", "ok"); delay(300); ESP.restart(); });
  server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  server.onNotFound([]() {
    if (apActive) { server.sendHeader("Location", "http://192.168.4.1/", true); server.send(302, "text/plain", ""); }
    else server.send(404, "text/plain", "Not found");
  });
  server.begin();
}

// ------------------------- WI-FI -------------------------
// The TX power must be re-applied after every (re)connection or mode change,
// otherwise it goes back to maximum, which makes the SuperMini's Wi-Fi unstable.
void radioTune() {
  WiFi.setSleep(false);                            // no power saving: web app and mDNS respond faster
  WiFi.setTxPower((wifi_power_t)S.txPower);
}
void onWifiEvent(arduino_event_id_t ev, arduino_event_info_t info) {
  if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP) { everConnected = true; radioTune(); }
  if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) { wifiDisc++; wifiLastReason = info.wifi_sta_disconnected.reason; }
}
void startAP() {
  if (apActive) return;
  WiFi.mode(strlen(S.ssid) ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  dns.start(53, "*", WiFi.softAPIP());
  apActive = true;
  radioTune();
}
void stopAP() {
  if (!apActive) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apActive = false;
  radioTune();
}
void setupWifi() {
  WiFi.persistent(false);
  WiFi.setHostname(HOSTNAME);
  WiFi.onEvent(onWifiEvent);
  if (strlen(S.ssid) == 0) startAP();
  else {
    WiFi.mode(WIFI_STA);
    radioTune();
    WiFi.begin(S.ssid, S.pass);
    radioTune();                                   // SuperMini: lower TX power right after begin()
    WiFi.setAutoReconnect(true);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
      clearLeds(); px(FRONT + (millis() / 60) % W, 0) = CRGB(0, 0, 80); FastLED.show();
      delay(30);
    }
    if (WiFi.status() != WL_CONNECTED) startAP();
  }
  radioTune();
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.onStart([]() { FastLED.clear(true); });
  ArduinoOTA.begin();
}
void wifiWatch() {
  static uint32_t lastCheck = 0, lostSince = 0;
  if (millis() - lastCheck < 1000) return;
  lastCheck = millis();
  bool conn = WiFi.status() == WL_CONNECTED;
  if (conn && staConnectedAt == 0) staConnectedAt = millis();
  if (!conn) staConnectedAt = 0;
  if (apActive && conn && millis() - staConnectedAt > 60000 && WiFi.softAPgetStationNum() == 0) stopAP();
  // Setup network "Lampada-LED": right away if the lamp never connected (wrong password),
  // otherwise only after 10 minutes without Wi-Fi.
  if (!conn && strlen(S.ssid)) {
    if (!lostSince) lostSince = millis();
    if (millis() - lostSince > (everConnected ? 600000UL : 60000UL)) startAP();
  } else lostSince = 0;
  digitalWrite(PIN_ONBOARD, conn ? HIGH : LOW);
}

// ------------------------- SETUP / LOOP -------------------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT);
  pinMode(PIN_ONBOARD, OUTPUT);
  digitalWrite(PIN_ONBOARD, LOW);
  loadSettings();
  fontText = toFontText(S.txt);
  FastLED.addLeds<WS2812B, PIN_LED, GRB>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setDither(0);
  usbLimit = HWCDC::isPlugged();
  applyPower();
  FastLED.setBrightness(40);
  FastLED.clear(true);
  setupWifi();
  setupWeb();
}

void loop() {
  server.handleClient();
  if (apActive) dns.processNextRequest();
  ArduinoOTA.handle();
  handleTouch();
  wifiWatch();
  usbCheck();

  static uint32_t lastFrame = 0;
  uint32_t now = millis();
  if (now - lastFrame < 16) { delay(1); return; }  // ~60 fps; in between let Wi-Fi work
  uint32_t dt = min<uint32_t>(now - lastFrame, 100);
  lastFrame = now;
  float mult = powf(2.0f, (S.spd - 150) / 50.0f);  // speed slider: 0.125x .. 4x
  SDT = dt / 1000.0f * mult;
  T += SDT;

  uint8_t target = testMode ? 60 : (S.on ? S.bri : 0);
  if (curBri < target) curBri = min<int>(target, curBri + 6);
  else if (curBri > target) curBri = max<int>(target, curBri - 6);
  if (curBri > 0) { if (testMode) fxTest(); else renderEffect(); }
  else clearLeds();
  if (timerActive && (int32_t)(tmrEnd - now) <= 0 && S.fx != FX_TIMER) timerFinish();
  FastLED.setBrightness(curBri);
  FastLED.show();
  if (dirty && millis() - dirtyAt > 3000) saveSettings();
}
