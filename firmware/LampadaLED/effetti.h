// Effetti della lampada. Incluso da LampadaLED.ino dopo le dichiarazioni globali.
// Convenzioni: x = 0..31 attorno al cilindro (si avvolge), y = 0 in basso .. 7 in alto.
// T = tempo in secondi scalato dal cursore velocita' (1x = velocita' "naturale"),
// SDT = durata del fotogramma in secondi scalati.
#pragma once

#define FRONT 16   // colonna centrale del "fronte" della lampada

// ------------------------------------------------------------ utilita'
inline uint8_t clampU8(float v) { return v <= 0 ? 0 : (v >= 255 ? 255 : (uint8_t)v); }
inline int wrapX(int x) { return ((x % W) + W) % W; }
inline uint8_t tU8(double k) { return (uint8_t)((uint32_t)(T * k)); }
inline uint16_t tU16(double k) { return (uint16_t)((uint32_t)(T * k)); }

// distanza circolare tra due colonne (0..16)
float cdist(float a, float b) {
  float d = fabsf(fmodf(a - b, (float)W));
  return d > W / 2.0f ? W - d : d;
}
// disegna un punto con y frazionaria (anti-aliasing verticale)
void plotY(int x, float y, CRGB c) {
  int y0 = (int)floorf(y);
  float f = y - y0;
  CRGB a = c; a.nscale8_video(clampU8((1 - f) * 255));
  CRGB b = c; b.nscale8_video(clampU8(f * 255));
  px(x, y0) += a;
  px(x, y0 + 1) += b;
}
// accumulatore per effetti "a passi"
struct Acc {
  float a = 0;
  int steps(float period, int maxSteps = 4) {
    a += SDT;
    int n = 0;
    while (a >= period && n < maxSteps) { a -= period; n++; }
    if (a > period * maxSteps) a = 0;
    return n;
  }
};
// dissolvenza progressiva indipendente dal frame-rate (rate = unita'/s su 256)
float fadeAccum = 0;
void fadeAll(float rate) {
  fadeAccum += SDT * rate;
  int f = (int)fadeAccum;
  if (f > 0) { fadeAccum -= f; fadeToBlackBy(leds, NUM_LEDS, f > 255 ? 255 : f); }
}
CRGB fxColor(uint8_t hueOffset = 0) { (void)hueOffset; return userColor(); }

// ------------------------------------------------------------ testo a nastro
// Il testo scorre come un nastro: a ogni istante si vedono 32 colonne consecutive.
// Testi corti girano attorno senza interruzioni; quelli lunghi hanno la
// giunzione sul retro (colonna 0), cosi' sul fronte si leggono sempre interi.
uint8_t glyphColumn(const String& t, int tc) {
  int ci = tc / 6, cc = tc % 6;
  if (cc == 5 || ci >= (int)t.length()) return 0;
  char ch = t[ci];
  const uint8_t* g = (ch == 0x7F) ? GLYPH_HEART : FONT5X7[(uint8_t)ch - 32];
  return pgm_read_byte(g + cc);
}
void drawTape(const String& t, float offset, CRGB color, bool rainbow) {
  int w = t.length() * 6;
  if (!w) return;
  int span = (w + 8 <= W) ? W : w + 8;
  int off = (int)floorf(offset);
  for (int x = 0; x < W; x++) {
    int tc = ((off + x) % span + span) % span;
    if (tc >= w) continue;
    uint8_t bits = glyphColumn(t, tc);
    if (!bits) continue;
    CRGB c = rainbow ? CRGB(CHSV(tU8(20) + tc * 4, 255, 255)) : color;
    for (int r = 0; r < 7; r++) if (bits & (1 << r)) px(x, H - 1 - r) = c;
  }
}
// ora/minuti "AB:CD" centrati sul fronte, righe 7..1
void drawTime(const char* s, CRGB c, bool colon) {
  int x0 = FRONT - 13;
  drawChar(x0, s[0], c);
  drawChar(x0 + 6, s[1], c);
  if (colon) { px(x0 + 12, 2) = c; px(x0 + 12, 5) = c; px(x0 + 13, 2) = c; px(x0 + 13, 5) = c; }
  drawChar(x0 + 15, s[3], c);
  drawChar(x0 + 21, s[4], c);
}

// ------------------------------------------------------------ effetti base
void fxSolid() { fill_solid(leds, NUM_LEDS, userColor()); }

void fxRainbow() {
  uint8_t t = tU8(25.6);                       // un giro di colori ogni 10 s
  for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) px(x, y) = CHSV(t + x * 8, 240, 255);
}

void fxSpiral() {
  uint8_t t = tU8(32);
  for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) px(x, y) = CHSV(t + x * 8 + y * 16, 255, 255);
}

void fxBreath() {
  uint8_t v = scale8(sin8(tU8(256.0 / 6.0)), 220) + 35;   // un respiro ogni 6 s
  CRGB c = fxColor(); c.nscale8_video(v);
  fill_solid(leds, NUM_LEDS, c);
}

uint8_t heat[W][H];
Acc fireAcc;
void fireStep() {
  for (int x = 0; x < W; x++) {
    for (int y = 0; y < H; y++) heat[x][y] = qsub8(heat[x][y], random8(0, 60));
    for (int y = H - 1; y >= 2; y--)
      heat[x][y] = (heat[x][y - 1] + heat[x][y - 2] + heat[(x + 1) % W][y - 1] / 2 + heat[(x + W - 1) % W][y - 1] / 2) / 3;
    if (random8() < 140) heat[x][0] = qadd8(heat[x][0], random8(120, 255));
    if (random8() < 90)  heat[x][1] = qadd8(heat[x][1], random8(60, 160));
  }
}
void fxFire() {
  int n = fireAcc.steps(0.06f);
  while (n--) fireStep();
  for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) px(x, y) = HeatColor(heat[x][y]);
}

void fxPlasma() {
  uint16_t t = tU16(40);
  for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++) {
      uint8_t a = x * 8;
      uint8_t v = sin8(a + t) / 3 + sin8(a * 2 - t / 2 + y * 24) / 3 + sin8(y * 32 + t / 3) / 3;
      px(x, y) = ColorFromPalette(RainbowColors_p, v + (t >> 3), 255);
    }
}

struct Drop { int8_t y; uint8_t len; } drops[W];
Acc rainAcc;
void fxRain() {
  int n = rainAcc.steps(0.1f);
  CRGB c = fxColor();
  while (n--) {
    fadeToBlackBy(leds, NUM_LEDS, 80);
    for (int x = 0; x < W; x++) {
      Drop& d = drops[x];
      if (d.len == 0) { if (random8() < 14) { d.y = H; d.len = random8(2, 5); } continue; }
      d.y--;
      if (d.y >= 0 && d.y < H) px(x, d.y) = c;
      if (d.y + d.len < 0) d.len = 0;
    }
  }
}

float twAcc = 0;
void fxTwinkle() {
  fadeAll(220);
  twAcc += SDT * 14;                             // ~14 scintille al secondo
  while (twAcc >= 1) { twAcc -= 1; leds[random16(NUM_LEDS)] = CHSV(random8(), 170, 255); }
}

void noiseFx(const CRGBPalette16& pal, double zspeed) {
  uint16_t z = tU16(zspeed);
  for (int x = 0; x < W; x++) {
    uint8_t a = x * 8;
    uint16_t nx = (uint16_t)cos8(a) * 6, ny = (uint16_t)sin8(a) * 6;   // cerchio: niente giunzione
    for (int y = 0; y < H; y++) px(x, y) = ColorFromPalette(pal, inoise8(nx, ny, y * 60 + z), 255);
  }
}
void fxLava()  { noiseFx(LavaColors_p, 100); }
void fxOcean() { noiseFx(OceanColors_p, 90); }

void fxText() {
  clearLeds();
  drawTape(fontText, (float)(T * 7.0), userColor(), S.txtRb);   // 7 colonne/s
}

// ------------------------------------------------------------ nuovi effetti
// Doppia elica del DNA che ruota
void fxDNA() {
  clearLeds();
  uint8_t p = tU8(32);                            // un giro ogni 8 s
  for (int x = 0; x < W; x++) {
    uint8_t a = x * 8 + p;                        // un giro d'elica attorno al cilindro
    float s = (sin8(a) - 128) / 128.0f;
    bool front1 = cos8(a) > 128;
    float y1 = 3.5f + 3.4f * s, y2 = 3.5f - 3.4f * s;
    if ((x & 3) == 1) {                           // pioli tra i due filamenti
      int lo = (int)ceilf(fminf(y1, y2) + 0.5f), hi = (int)floorf(fmaxf(y1, y2) - 0.5f);
      for (int y = lo; y <= hi; y++) px(x, y) += CRGB(26, 20, 8);
    }
    CRGB c1 = CHSV(135, 220, front1 ? 255 : 60), c2 = CHSV(215, 220, front1 ? 60 : 255);
    if (front1) { plotY(x, y2, c2); plotY(x, y1, c1); } else { plotY(x, y1, c1); plotY(x, y2, c2); }
  }
}

// Palo del barbiere: strisce che salgono a spirale
DEFINE_GRADIENT_PALETTE(barber_gp) {
  0, 220, 0, 0,   55, 220, 0, 0,   75, 255, 255, 255,   115, 255, 255, 255,
  135, 0, 40, 220,   190, 0, 40, 220,   210, 255, 255, 255,   240, 255, 255, 255,   255, 220, 0, 0 };
CRGBPalette16 barberPal = barber_gp;
void fxBarber() {
  uint8_t t = tU8(40);
  for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++) px(x, y) = ColorFromPalette(barberPal, (uint8_t)(x * 16 + y * 20 - t), 255, LINEARBLEND);
}

// Acquario: pesci che nuotano attorno, alghe e bolle
struct Fish { float x; float y; float spd; int8_t dir; uint8_t hue; float bob; };
struct Bubble { float x; float y; };
Fish fish[4];
Bubble bubbles[6];
bool aqInit = false;
const char* FISH_R[3] = { "#.##.", ".####", "#.##." };   // pesce rivolto a destra (righe dall'alto)
void aqReset() {
  const uint8_t hues[4] = { 20, 0, 50, 200 };
  for (int i = 0; i < 4; i++) {
    fish[i] = { (float)random8(W), (float)random8(2, 5), 1.5f + random8(30) / 10.0f, (int8_t)(random8(2) ? 1 : -1), hues[i], (float)random8(100) };
  }
  for (int i = 0; i < 6; i++) bubbles[i] = { (float)random8(W), (float)random8(H) };
  aqInit = true;
}
void fxAquarium() {
  if (!aqInit) aqReset();
  for (int y = 0; y < H; y++) {                   // acqua: piu' chiara in alto
    CRGB c(0, 6 + y * 5, 30 + y * 9);
    for (int x = 0; x < W; x++) px(x, y) = c;
  }
  for (int x = 0; x < W; x += 3) if ((x * 7) % 5 < 2) px(x, 0) = CRGB(70, 50, 15);  // sabbia
  const uint8_t weed[4] = { 3, 11, 20, 27 };
  for (int i = 0; i < 4; i++) {                   // alghe che ondeggiano
    int h = 2 + (i & 1);
    for (int y = 0; y < h; y++) {
      int sway = (y == h - 1) ? (int)lroundf(sinf((float)T * 1.3f + i * 1.7f)) : 0;
      px(weed[i] + sway, y) = CRGB(10, 120 - y * 20, 20);
    }
  }
  for (auto& b : bubbles) {                       // bolle
    b.y += 2.2f * SDT;
    if (b.y > H + 1) { b.y = -1; b.x = random8(W); }
    int bx = (int)lroundf(b.x + sinf(b.y * 2.0f) * 0.6f);
    if (b.y >= 0) px(bx, (int)b.y) += CRGB(60, 90, 120);
  }
  for (auto& f : fish) {                          // pesci
    f.x += f.dir * f.spd * SDT;
    if (f.x >= W) f.x -= W; if (f.x < 0) f.x += W;
    f.bob += SDT;
    if (random16() < 30) f.y = constrain(f.y + (random8(2) ? 1 : -1), 2, 5);
    int fy = (int)f.y + (sinf(f.bob * 2.0f) > 0.7f ? 1 : 0);
    int fx0 = (int)f.x;
    for (int r = 0; r < 3; r++)
      for (int c = 0; c < 5; c++) {
        int sc = f.dir > 0 ? c : 4 - c;
        if (FISH_R[r][sc] == '#') px(fx0 + c, fy + 1 - r) = CHSV(f.hue, 230, (sc == 0) ? 150 : 255);
      }
  }
}

// Gioco della vita di Conway su cilindro (si avvolge in tutte le direzioni)
uint8_t lifeCell[W][H], lifeAge[W][H];
CRGB lifeShow[W][H];
Acc lifeAcc;
uint32_t lifeHist[8];
int lifeHi = 0, lifeGen = 0, lifeStuck = 0;
bool lifeInit = false;
void lifeSeed() {
  for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) { lifeCell[x][y] = random8() < 100; lifeAge[x][y] = 0; }
  memset(lifeHist, 0, sizeof(lifeHist)); lifeGen = 0; lifeStuck = 0; lifeInit = true;
}
void lifeStep() {
  static uint8_t nxt[W][H];
  int pop = 0;
  uint32_t h = 2166136261u;
  for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++) {
      int n = 0;
      for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++)
        if (dx || dy) n += lifeCell[(x + dx + W) % W][(y + dy + H) % H];
      nxt[x][y] = lifeCell[x][y] ? (n == 2 || n == 3) : (n == 3);
    }
  for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++) {
      lifeAge[x][y] = nxt[x][y] ? (lifeCell[x][y] ? qadd8(lifeAge[x][y], 1) : 0) : 0;
      lifeCell[x][y] = nxt[x][y];
      pop += nxt[x][y];
      h = (h ^ nxt[x][y]) * 16777619u;
    }
  bool seen = false;
  for (uint32_t v : lifeHist) if (v == h) seen = true;
  lifeHist[lifeHi++ % 8] = h;
  lifeStuck = seen ? lifeStuck + 1 : 0;
  if (++lifeGen > 300 || pop < 14 || lifeStuck > 10) lifeSeed();
}
void fxLife() {
  if (!lifeInit) lifeSeed();
  int n = lifeAcc.steps(0.32f);
  while (n--) lifeStep();
  for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++) {
      CRGB target = lifeCell[x][y] ? CRGB(CHSV(130 + min(lifeAge[x][y] * 6, 100), 210, 255)) : CRGB::Black;
      nblend(lifeShow[x][y], target, 48);
      px(x, y) = lifeShow[x][y];
    }
}

// Serpente che gioca da solo
struct SP { int8_t x, y; };
SP snake[256];
int snLen = 0, snState = 0;
SP food;
Acc snAcc;
float snFlash = 0;
bool snBody(int x, int y, bool ignoreTail) {
  int n = ignoreTail ? snLen - 1 : snLen;
  for (int i = 0; i < n; i++) if (snake[i].x == x && snake[i].y == y) return true;
  return false;
}
void snFood() {
  for (int k = 0; k < 500; k++) { int x = random8(W), y = random8(H); if (!snBody(x, y, false)) { food = { (int8_t)x, (int8_t)y }; return; } }
}
void snReset() {
  snLen = 3;
  for (int i = 0; i < snLen; i++) snake[i] = { (int8_t)(FRONT - i), 3 };
  snFood(); snState = 0;
}
const int8_t DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
bool snFree(int x, int y) { return y >= 0 && y < H && !snBody(wrapX(x), y, true); }
int snArea(int sx, int sy) {                      // celle raggiungibili (flood fill)
  static uint8_t seen[W][H];
  static SP q[W * H];
  memset(seen, 0, sizeof(seen));
  int qh = 0, qt = 0, cnt = 0;
  q[qt++] = { (int8_t)sx, (int8_t)sy }; seen[sx][sy] = 1;
  while (qh < qt) {
    SP p = q[qh++]; cnt++;
    for (int d = 0; d < 4; d++) {
      int nx = wrapX(p.x + DX[d]), ny = p.y + DY[d];
      if (ny < 0 || ny >= H || seen[nx][ny] || snBody(nx, ny, true)) continue;
      seen[nx][ny] = 1; q[qt++] = { (int8_t)nx, (int8_t)ny };
    }
  }
  return cnt;
}
int snPathDir() {                                 // primo passo del percorso piu' breve verso il cibo
  static int8_t from[W][H];
  static SP q[W * H];
  memset(from, -1, sizeof(from));
  int qh = 0, qt = 0;
  SP h = snake[0];
  q[qt++] = h; from[h.x][h.y] = 4;
  while (qh < qt) {
    SP p = q[qh++];
    if (p.x == food.x && p.y == food.y) {
      while (true) {
        int d = from[p.x][p.y];
        SP prev = { (int8_t)wrapX(p.x - DX[d]), (int8_t)(p.y - DY[d]) };
        if (prev.x == h.x && prev.y == h.y) return d;
        p = prev;
      }
    }
    for (int d = 0; d < 4; d++) {
      int nx = wrapX(p.x + DX[d]), ny = p.y + DY[d];
      if (ny < 0 || ny >= H || from[nx][ny] != -1 || snBody(nx, ny, true)) continue;
      from[nx][ny] = d; q[qt++] = { (int8_t)nx, (int8_t)ny };
    }
  }
  return -1;
}
void snStep() {
  if (snState) return;
  SP h = snake[0];
  int dir = snPathDir();
  if (dir >= 0 && snArea(wrapX(h.x + DX[dir]), h.y + DY[dir]) < snLen) dir = -1;   // percorso pericoloso
  if (dir < 0) {                                  // nessun percorso sicuro: vai dove c'e' piu' spazio
    int best = -1, bestA = 0;
    for (int d = 0; d < 4; d++) {
      int nx = h.x + DX[d], ny = h.y + DY[d];
      if (!snFree(nx, ny)) continue;
      int a = snArea(wrapX(nx), ny);
      if (a > bestA) { bestA = a; best = d; }
    }
    dir = best;
  }
  if (dir < 0) { snState = 1; snFlash = 1.2f; return; }   // bloccato: fine partita
  SP nh = { (int8_t)wrapX(h.x + DX[dir]), (int8_t)(h.y + DY[dir]) };
  bool eat = (nh.x == food.x && nh.y == food.y);
  if (eat && snLen < 255) snLen++;
  for (int i = snLen - 1; i > 0; i--) snake[i] = snake[i - 1];
  snake[0] = nh;
  if (eat) { if (snLen >= 64) { snState = 2; snFlash = 2.0f; } else snFood(); }
}
void fxSnake() {
  if (snLen == 0) snReset();
  int n = snAcc.steps(0.14f);
  while (n--) snStep();
  clearLeds();
  if (snState) {                                  // lampeggio fine partita
    snFlash -= SDT;
    bool on = fmodf(snFlash, 0.3f) > 0.15f;
    for (int i = 0; i < snLen; i++)
      px(snake[i].x, snake[i].y) = on ? (snState == 1 ? CRGB(255, 0, 0) : CRGB(CHSV(i * 8 + tU8(200), 255, 255))) : CRGB::Black;
    if (snFlash <= 0) snReset();
    return;
  }
  for (int i = snLen - 1; i >= 0; i--)
    px(snake[i].x, snake[i].y) = CHSV(96 + i * 50 / snLen, 230, 255 - i * 170 / snLen);
  px(food.x, food.y) = CRGB(scale8(sin8(tU8(400)), 200) + 55, 0, 0);
}

// Candela: luce calda e tremolante
void fxCandle() {
  uint16_t tq = tU16(380), tf = tU16(1100);
  int flick = 165 + ((int)inoise8(tq, 0) - 128) / 3 + ((int)inoise8(tf, 777) - 128) / 4;
  if (inoise8(tU16(90), 3000) > 200) flick -= 35;   // ogni tanto una "folata"
  for (int x = 0; x < W; x++) {
    uint8_t a = x * 8;
    int var = (int)inoise8(cos8(a) * 2, sin8(a) * 2, tU16(700)) - 128;
    for (int y = 0; y < H; y++) {
      CRGB c = blend(CRGB(255, 55, 2), CRGB(255, 150, 35), y * 36);
      c.nscale8_video(clampU8(flick + var / 4 + (y >= 5 ? 18 : 0)));
      px(x, y) = c;
    }
  }
}

// Aurora boreale
void fxAurora() {
  uint16_t z1 = tU16(55), z2 = tU16(80), z3 = tU16(30);
  for (int x = 0; x < W; x++) {
    uint8_t a = x * 8;
    uint16_t nx = cos8(a) * 3, ny = sin8(a) * 3;
    uint8_t len = 2 + scale8(inoise8(nx, ny, z1), 7);
    uint8_t inten = inoise8(nx + 500, ny, z2);
    inten = inten < 70 ? 0 : min(255, (inten - 70) * 2);
    uint8_t hue = 80 + scale8(inoise8(nx, ny + 900, z3), 110);
    for (int y = 0; y < H; y++) {
      int k = H - 1 - y;                          // distanza dall'alto
      CRGB c(0, 0, 5);                            // cielo notturno
      if (k < len) c += CHSV(hue + k * 6, 220, scale8(inten, 90 + 165 * (k + 1) / (len + 1)));
      px(x, y) = c;
    }
    if (((x * 37) % 11) == 0) {                   // qualche stella
      uint8_t s = inoise8(x * 100, tU16(200));
      if (s > 150) px(x, (x * 3) % 3) += CRGB(s / 6, s / 6, s / 5);
    }
  }
}

// Fuochi d'artificio
struct Rocket { float x, y, vy, ty; uint8_t hue; bool on; };
struct Spark { float x, y, vx, vy, life; uint8_t hue; };
Rocket rockets[3];
Spark sparks[96];
float fwNext = 0;
void fxFireworks() {
  fadeAll(650);
  fwNext -= SDT;
  if (fwNext <= 0) {
    for (auto& r : rockets) if (!r.on) {
      r = { (float)random8(W), 0, 6.5f + random8(20) / 10.0f, 4.5f + random8(20) / 10.0f, random8(), true };
      break;
    }
    fwNext = 0.6f + random8() / 200.0f;
  }
  for (auto& r : rockets) {
    if (!r.on) continue;
    r.y += r.vy * SDT; r.vy -= 3.0f * SDT;
    px((int)r.x, (int)r.y) = CRGB(160, 120, 60);
    if (r.y >= r.ty || r.vy < 1.5f) {             // esplosione
      r.on = false;
      int made = 0;
      for (auto& s : sparks) {
        if (s.life > 0) continue;
        float ang = made * (6.2832f / 22) + random8() / 255.0f * 0.3f, sp = 2.5f + random8() / 90.0f;
        s = { r.x, r.y, cosf(ang) * sp, sinf(ang) * sp * 0.8f, 1.0f, (uint8_t)(r.hue + random8(30)) };
        if (++made >= 22) break;
      }
    }
  }
  for (auto& s : sparks) {
    if (s.life <= 0) continue;
    s.vy -= 4.0f * SDT;
    s.vx *= 1.0f - 0.8f * SDT;
    s.x += s.vx * SDT; s.y += s.vy * SDT;
    s.life -= 0.75f * SDT;
    if (s.y < 0 || s.life <= 0) { s.life = 0; continue; }
    px((int)lroundf(s.x), (int)lroundf(s.y)) += CHSV(s.hue, s.life > 0.8f ? 120 : 230, clampU8(s.life * 255));
  }
}

// ------------------------------------------------------------ timer
void fxTimer() {
  clearLeds();
  if (!timerActive) return;
  int32_t rem = (int32_t)(tmrEnd - millis());
  if (rem <= 0) {                                  // tempo scaduto: lampeggio
    bool on = (millis() / 350) % 2;
    fill_solid(leds, NUM_LEDS, on ? CRGB(255, 30, 0) : CRGB(40, 0, 0));
    if (millis() - tmrEnd > 10000) timerFinish();
    return;
  }
  float frac = (float)rem / tmrDur;
  CRGB ring = CHSV(clampU8(frac * 96), 255, 70);       // da verde a rosso
  float lit = frac * W;
  for (int i = 0; i < W; i++) {
    int x = wrapX(FRONT + W / 2 + i);             // l'anello parte dal retro
    float f = lit - i;
    if (f <= 0) break;
    CRGB c = ring; if (f < 1) c.nscale8_video(clampU8(f * 255));
    for (int y = 0; y < H; y++) px(x, y) = c;
  }
  uint32_t s = (rem + 999) / 1000;
  char buf[6];
  snprintf(buf, sizeof(buf), "%02u:%02u", (unsigned)min<uint32_t>(s / 60, 99), (unsigned)(s % 60));
  for (int x = FRONT - 14; x <= FRONT + 13; x++) for (int y = 0; y < H; y++) px(x, y).nscale8_video(90);
  drawTime(buf, CRGB(255, 255, 255), true);
}

// ------------------------------------------------------------ disegno
void fxDraw() {
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) px(x, H - 1 - y) = drawBuf[y * W + x];
}
