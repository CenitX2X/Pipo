// La cara del robot: dibujo y carácter. No usa nada de Arduino, así que es
// el mismo código en la pantalla y en la vista previa del navegador.
#pragma once
#include <stdint.h>
#include <math.h>

namespace cara {

const int ANCHO = 320, ALTO = 240;

enum Gesto : uint8_t { NEUTRA, FELIZ, RISA, SORPRESA, CURIOSA, BOSTEZO, DORMIDA, MAREO, GUINO, PENA, CARCAJADA, TAPADA, MIMOSA, N_GESTOS };

// Colores (rojo, verde, azul)
struct Color { uint8_t r, g, b; };
const Color FONDO{14, 22, 48}, BLANCO{255, 252, 244}, IRIS{58, 140, 255}, PUPILA{16, 28, 74},
            CORAL{255, 138, 116}, ROSA{255, 120, 138}, LUNA{176, 198, 255}, MANO{255, 196, 92}, DEDO{206, 138, 44};

// Todo lo que define una expresión. Los cambios entre expresiones se suavizan solos.
struct Forma {
  float w, h;      // tamaño del ojo
  float cierre;    // 0 abierto, 1 cerrado
  float arco;      // curva del ojo cerrado: + como ^, - como una u
  float parpado;   // cuánto baja el párpado de arriba, 0 a 1
  float incl;      // inclinación del párpado: + da pena
  float mejilla;   // cuánto sube la mejilla por abajo, 0 a 1
  float pupila;    // tamaño de la pupila
  float bAncho, bCurva, bAbre;  // boca: ancho, sonrisa y apertura
  float rubor;     // color en las mejillas, 0 a 1
};

//                         w   h   cie arco  par  inc   mej  pup  bAn bCur bAb  rub
const Forma FORMAS[N_GESTOS] = {
  /* NEUTRA   */ {74, 104, 0,  0,    0,   0,    0,   1.00, 46, 9,  0,  0.25f},
  /* FELIZ    */ {80, 100, 0,  0,    0,   0,    .30f,1.12f,64, 16, 0,  0.80f},
  /* RISA     */ {84, 100, 1,  15,   0,   0,    0,   1.00, 62, 8,  26, 1.00f},
  /* SORPRESA */ {88, 118, 0,  0,    0,   0,    0,   .74f, 24, 2,  24, 0.30f},
  /* CURIOSA  */ {76, 106, 0,  0,    0,   0,    0,   1.10f,30, 6,  0,  0.30f},
  /* BOSTEZO  */ {78, 96,  1,   9,   0,   0,    0,   .90f, 36, 2,  34, 0.40f},
  /* DORMIDA  */ {80, 96,  1,  -11,  0,   0,    0,   .90f, 26, 5,  0,  0.45f},
  /* MAREO    */ {84, 108, 0,  0,    0,   0,    0,   .62f, 40, -5, 6,  0.20f},
  /* GUINO    */ {78, 104, 0,  0,    0,   0,    .12f,1.08f,58, 14, 0,  0.80f},
  /* PENA     */ {74, 98,  0,  0,    .16f,.26f, 0,   1.16f,38, -8, 0,  0.20f},
  /* CARCAJADA*/ {92, 100, 1,  19,   0,   0,    0,   1.00, 76, 8,  34, 1.00f},
  /* TAPADA   */ {54, 100, 1,  8,    0,   0,    0,   1.00, 52, 14, 0,  0.80f},
  /* MIMOSA   */ {78, 98,  1,  13,   0,   0,    0,   1.00, 50, 15, 0,  1.00f},
};

struct Entradas {
  float luz = 1;                 // 0 a oscuras, 1 con luz
  bool toque = false;            // hay un dedo en la pantalla (o un mimo)
  float tx = 0, ty = 0;          // dónde, de -1 a 1
};

static inline float lim(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float mez(float a, float b, float t) { return a + (b - a) * t; }

class Cara {
 public:
  Gesto gesto = NEUTRA;
  bool automatico = true;        // vive solo; en false hace lo que se le manda

  // Pone un gesto durante unos segundos (0 = hasta nuevo aviso)
  void pon(Gesto g, float segundos = 0) { gesto = g; queda = segundos; fijo = segundos <= 0; tG = 0; }
  // Hacia dónde mira: x a la derecha, y hacia abajo, de -1 a 1
  void mira(float x, float y, float segundos = 2) { ox = lim(x, -1, 1); oy = lim(y, -1, 1); tMira = segundos; }
  void parpadea() { if (tParp < 0) tParp = 0; }
  bool duerme() const { return gesto == DORMIDA; }
  void semilla(uint32_t s) { rnd = s | 1; }

  void paso(float dt, const Entradas& e) {
    dt = lim(dt, 0, .1f); t += dt; tG += dt;
    piensa(dt, e);
    // Acercar la forma actual a la del gesto
    const Forma& f = FORMAS[gesto];
    float k = 1 - expf(-dt * (gesto == SORPRESA ? 22 : duerme() || gesto == BOSTEZO ? 4 : 11));
    float* a = (float*)&F; const float* b = (const float*)&f;
    for (unsigned i = 0; i < sizeof(Forma) / sizeof(float); i++) a[i] += (b[i] - a[i]) * k;
    float km = 1 - expf(-dt * 16);
    mx += (ox - mx) * km; my += (oy - my) * km;
    // Parpadeo: baja rápido y sube más despacio
    parp = 0;
    if (tParp >= 0) {
      tParp += dt;
      parp = tParp < .07f ? tParp / .07f : tParp < .11f ? 1 : lim(1 - (tParp - .11f) / .13f, 0, 1);
      if (tParp > .24f) tParp = -1;
    }
    guino += ((gesto == GUINO ? 1 : 0) - guino) * (1 - expf(-dt * 18));
    mano += ((gesto == TAPADA ? 1 : 0) - mano) * (1 - expf(-dt * (gesto == TAPADA ? 9 : 16)));
    curio += ((gesto == CURIOSA ? 1 : 0) - curio) * (1 - expf(-dt * 9));
    sueno += ((duerme() ? 1 : 0) - sueno) * (1 - expf(-dt * 1.6f));
    coloca();
  }

  // Zona que ha cambiado desde el último dibujo; hay que volver a pintarla entera
  void zona(int& x0, int& y0, int& x1, int& y1) {
    float a = 240, b = by + fabsf(F.bCurva) + F.bAbre + 8;
    for (const Ojo& o : O) { a = fminf(a, o.cy - o.h / 2 - fabsf(o.arco) - 3); b = fmaxf(b, 188 + dy0); }
    if (sueno > .45f) a = fminf(a, 26);
    if (mano > .01f) { a = fminf(a, manoY() - 62); b = 240; }
    int ya = (int)lim(a, 0, 239), yb = (int)lim(b, 1, 240);
    x0 = 14; x1 = 306; y0 = ya < zy0 ? ya : zy0; y1 = yb > zy1 ? yb : zy1; zy0 = ya; zy1 = yb;
  }

  // Pinta un trozo de la cara en 16 bits (RGB565)
  void pinta(uint16_t* buf, int X, int Y, int W, int H) const {
    uint16_t fondo = c565(FONDO);
    for (int i = 0; i < W * H; i++) buf[i] = fondo;
    for (int o = 0; o < 2; o++) mejilla(buf, X, Y, W, H, O[o]);
    for (int o = 0; o < 2; o++) ojo(buf, X, Y, W, H, O[o]);
    boca(buf, X, Y, W, H);
    if (mano > .01f) for (int o = 0; o < 2; o++) manita(buf, X, Y, W, H, O[o]);
    if (sueno > .5f) for (int i = 0; i < 3; i++) zeta(buf, X, Y, W, H, i);
  }

 private:
  struct Ojo { float cx, cy, w, h, r, arco, yp, inc, ym, px, py, rp, ap; int lado; };
  Forma F = FORMAS[NEUTRA];
  Ojo O[2];
  float t = 0, tG = 0, queda = 0, tParp = -1, parp = 0, guino = 0, curio = 0, sueno = 0, mano = 0;
  float ox = 0, oy = 0, mx = 0, my = 0, tMira = 1, sigParp = 2, sigIdea = 9, tToque = 0, tOscuro = 0, tClaro = 0;
  float bx = 160, by = 192, dx0 = 0, dy0 = 0;
  bool fijo = false, tocaba = false;
  int zy0 = 0, zy1 = 240;
  uint32_t rnd = 2463534242u;

  float azar(float a, float b) { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return a + (b - a) * (rnd >> 8) / 16777216.f; }

  // El carácter: qué hace cuando nadie le manda nada
  void piensa(float dt, const Entradas& e) {
    if (!fijo && queda > 0 && (queda -= dt) <= 0) { queda = 0; gesto = NEUTRA; tG = 0; }
    tOscuro = e.luz < .3f ? tOscuro + dt : 0;
    tClaro = e.luz > .5f ? tClaro + dt : 0;
    // El dedo manda siempre: lo sigue con la mirada y, si insiste, se ríe
    if (e.toque) {
      tToque += dt; mira(e.tx, e.ty, .8f);
      if (automatico) {
        if (duerme()) { if (tToque > .15f) pon(SORPRESA, .9f); }
        else if (tToque > .7f && gesto != SORPRESA) pon(RISA, 1.1f);
        else if (!tocaba && gesto == NEUTRA) pon(FELIZ, 1.6f);
      }
    } else tToque = 0;
    tocaba = e.toque;
    if (automatico && !e.toque) {
      if (duerme()) {
        if (tClaro > .8f && tG > 1.5f) pon(SORPRESA, .8f), sigIdea = .9f, despierta = true;
      } else if (tOscuro > 2.5f && gesto != BOSTEZO && !aDormir) pon(BOSTEZO, 2.6f), aDormir = true;
      if (aDormir && gesto == NEUTRA) { aDormir = false; if (tOscuro > 0) pon(DORMIDA); }
      if (gesto == NEUTRA && (sigIdea -= dt) <= 0) {
        if (despierta) { despierta = false; pon(FELIZ, 2.2f); }
        else { float q = azar(0, 1); pon(q < .38f ? CURIOSA : q < .72f ? FELIZ : q < .9f ? GUINO : BOSTEZO, q < .72f ? 2.4f : 1.2f); }
        sigIdea = azar(8, 18);
      }
    }
    // Miradas sueltas
    if ((tMira -= dt) <= 0) {
      if (azar(0, 1) < .45f) ox = oy = 0; else { ox = azar(-1, 1); oy = azar(-.7f, .7f); }
      tMira = azar(.9f, 3.4f);
      if (azar(0, 1) < .35f) parpadea();
    }
    if ((sigParp -= dt) <= 0) { parpadea(); sigParp = azar(0, 1) < .15f ? .35f : azar(2.2f, 5.5f); }
  }
  bool aDormir = false, despierta = false;

  void coloca() {
    float resp = sinf(t * (duerme() ? 1.5f : 2.1f));
    float risa = gesto == RISA ? sinf(t * 21) * 3.2f : gesto == CARCAJADA ? sinf(t * 25) * 5.5f : 0;
    float vivo = 1 - sueno;
    dx0 = mx * 15 * vivo; dy0 = my * 11 * vivo + resp * (duerme() ? 2.6f : 1.2f) + risa;
    if (gesto == MIMOSA) dx0 += sinf(t * 2.4f) * 6;      // se mece de gusto
    if (gesto == MAREO) { dx0 += sinf(t * 5) * 7; dy0 += cosf(t * 3.7f) * 4; }
    for (int i = 0; i < 2; i++) {
      Ojo& o = O[i]; int s = o.lado = i ? 1 : -1;
      float c = lim(F.cierre + (1 - F.cierre) * parp, 0, 1), arco = F.arco, g = 1;
      if (i) { c = lim(c + (1 - c) * guino, 0, 1); arco = mez(arco, 12, guino); }
      g += curio * (i ? .10f : -.12f);
      // Al mirar a un lado, el ojo de ese lado se ve un poco mayor
      g *= 1 + s * mx * .05f * vivo;
      o.w = F.w * g * (1 + .10f * c); o.h = mez(F.h * g, 11, c); o.r = fminf(o.w, o.h) / 2;
      o.arco = arco * c;
      o.cx = 160 + s * 69 + dx0; o.cy = 104 + dy0 + c * 7;
      o.yp = -o.h / 2 + F.parpado * o.h; o.inc = F.incl; if (F.parpado < .01f && fabsf(F.incl) < .01f) o.yp = -999;
      o.ym = F.mejilla > .01f ? o.h / 2 - F.mejilla * o.h : 999;
      float ax = mx, ay = my;
      if (gesto == MAREO) { ax = cosf(t * 9 + i * 2) * .9f; ay = sinf(t * 9 + i * 2) * .8f; }
      o.rp = F.w * .335f * F.pupila * g; o.ap = lim((1 - c) * 3.5f, 0, 1);
      o.px = ax * (o.w / 2 - o.rp - 3); o.py = ay * (F.h / 2 - o.rp - 8) + (F.mejilla > .1f ? -6 : 0);
    }
    bx = 160 + dx0 * .8f; by = 186 + dy0 * .8f;
  }

  static uint16_t c565(Color c) { return (uint16_t)((c.r & 0xF8) << 8 | (c.g & 0xFC) << 3 | c.b >> 3); }
  static void mezcla(uint16_t& p, Color c, float a) {
    if (a <= .004f) return;
    if (a >= .996f) { p = c565(c); return; }
    int A = (int)(a * 256), r = (p >> 8) & 0xF8, g = (p >> 3) & 0xFC, b = (p << 3) & 0xF8;
    r += ((c.r - r) * A) >> 8; g += ((c.g - g) * A) >> 8; b += ((c.b - b) * A) >> 8;
    p = (uint16_t)((r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3);
  }
  // Recorta un recuadro a la franja que se está pintando
  static bool corta(float ax, float ay, float bx, float by, int X, int Y, int W, int H, int& x0, int& y0, int& x1, int& y1) {
    x0 = (int)fmaxf(floorf(ax), (float)X); y0 = (int)fmaxf(floorf(ay), (float)Y);
    x1 = (int)fminf(ceilf(bx) + 1, (float)(X + W)); y1 = (int)fminf(ceilf(by) + 1, (float)(Y + H));
    return x0 < x1 && y0 < y1;
  }

  void ojo(uint16_t* buf, int X, int Y, int W, int H, const Ojo& o) const {
    float ex = fabsf(o.arco); int x0, y0, x1, y1;
    if (!corta(o.cx - o.w / 2 - 1, o.cy - o.h / 2 - ex - 1, o.cx + o.w / 2 + 1, o.cy + o.h / 2 + ex + 1, X, Y, W, H, x0, y0, x1, y1)) return;
    float hx = o.w / 2 - o.r, hy = o.h / 2 - o.r, kA = 4 * o.arco / (o.w * o.w), kM = .9f / o.w;
    float r2a = (o.rp + 1) * (o.rp + 1), rn = o.rp * .60f, rb = o.rp * .27f, rb2 = o.rp * .13f;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
      float dx = x + .5f - o.cx, dy = y + .5f - o.cy + o.arco * .5f - kA * dx * dx;
      float qx = fabsf(dx) - hx, qy = fabsf(dy) - hy, d;
      if (qx > 0 && qy > 0) { float q = qx * qx + qy * qy; if (q > (o.r + 1) * (o.r + 1)) continue; d = sqrtf(q) - o.r; }
      else d = fmaxf(qx, qy) - o.r;
      float a = .5f - d; if (a <= 0) continue; if (a > 1) a = 1;
      if (o.yp > -900) a = fminf(a, dy - (o.yp + o.inc * o.lado * dx) + .5f);
      if (o.ym < 900) a = fminf(a, o.ym + kM * dx * dx - dy + .5f);
      if (a <= 0) continue;
      Color c = BLANCO;
      float ux = dx - o.px, uy = dy - o.py, u = ux * ux + uy * uy;
      uint16_t p = c565(c);
      if (u < r2a && o.ap > .01f) {
        float q = sqrtf(u); mezcla(p, IRIS, lim(o.rp - q + .5f, 0, 1) * o.ap); mezcla(p, PUPILA, lim(rn - q + .5f, 0, 1) * o.ap);
        float vx = ux + o.rp * .34f, vy = uy + o.rp * .40f; mezcla(p, BLANCO, lim(rb - sqrtf(vx * vx + vy * vy) + .5f, 0, 1));
        vx = ux - o.rp * .36f; vy = uy - o.rp * .36f; mezcla(p, BLANCO, lim(rb2 - sqrtf(vx * vx + vy * vy) + .5f, 0, 1));
      }
      uint16_t& z = buf[(y - Y) * W + x - X];
      if (a >= .996f) z = p; else mezcla(z, Color{(uint8_t)((p >> 8) & 0xF8), (uint8_t)((p >> 3) & 0xFC), (uint8_t)((p << 3) & 0xF8)}, a);
    }
  }

  void mejilla(uint16_t* buf, int X, int Y, int W, int H, const Ojo& o) const {
    if (F.rubor < .05f) return;
    float cx = 160 + o.lado * 112 + dx0 * .7f, cy = 172 + dy0 * .7f; int x0, y0, x1, y1;
    if (!corta(cx - 21, cy - 13, cx + 21, cy + 13, X, Y, W, H, x0, y0, x1, y1)) return;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
      float u = (x + .5f - cx) / 20, v = (y + .5f - cy) / 12, q = 1 - u * u - v * v;
      if (q > 0) mezcla(buf[(y - Y) * W + x - X], ROSA, fminf(q * 1.6f, 1) * F.rubor * .62f);
    }
  }

  void boca(uint16_t* buf, int X, int Y, int W, int H) const {
    float an = F.bAncho / 2, g = 3.2f, ab = F.bAbre; int x0, y0, x1, y1;
    if (gesto == RISA || gesto == CARCAJADA) ab *= .8f + .2f * sinf(t * 21);
    float ex = fabsf(F.bCurva) + ab + g + 2;
    if (!corta(bx - an - g, by - ex, bx + an + g, by + ex, X, Y, W, H, x0, y0, x1, y1)) return;
    for (int x = x0; x < x1; x++) {
      float u = (x + .5f - bx) / an, base = fmaxf(0, 1 - u * u), redondo = fabsf(u) > 1 ? sqrtf(fmaxf(0, 1 - (fabsf(u) - 1) * (fabsf(u) - 1) * an * an / (g * g))) : 1;
      if (redondo <= 0) continue;
      float arriba = by + (F.bCurva - 4) * base - g * redondo, abajo = by + (F.bCurva - 4) * base + ab * sqrtf(base) + g * redondo;
      for (int y = y0; y < y1; y++) {
        float yy = y + .5f, a = lim(fminf(yy - arriba, abajo - yy) + .5f, 0, 1); if (a <= 0) continue;
        Color c = CORAL;
        if (ab > 8) { float len = lim((yy - (abajo - ab * .34f - g)) * .25f, 0, 1), borde = lim((fminf(yy - arriba, abajo - yy) - g) * .6f, 0, 1);
          Color in{(uint8_t)mez(120, 255, len), (uint8_t)mez(30, 112, len), (uint8_t)mez(52, 122, len)};
          c = Color{(uint8_t)mez(c.r, in.r, borde), (uint8_t)mez(c.g, in.g, borde), (uint8_t)mez(c.b, in.b, borde)}; }
        mezcla(buf[(y - Y) * W + x - X], c, a);
      }
    }
  }

  // Las manitas que suben a taparle los ojos
  float manoY() const { return mez(310, 112, mano) + dy0 * .5f; }
  void manita(uint16_t* buf, int X, int Y, int W, int H, const Ojo& o) const {
    float cx = 160 + o.lado * 69 + dx0 * .6f, cy = manoY(); int x0, y0, x1, y1;
    if (!corta(cx - 48, cy - 60, cx + 48, cy + 50, X, Y, W, H, x0, y0, x1, y1)) return;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
      float px = x + .5f - cx, py = y + .5f - cy, d = sqrtf(px * px + (py - 8) * (py - 8)) - 40, raya = 99;
      for (int i = -1; i <= 1; i++) d = fminf(d, seg(px, py, i * 25.f, 0, i * 27.f, i ? -32.f : -40.f) - 14.5f);
      for (int i = -1; i <= 1; i += 2) raya = fminf(raya, seg(px, py, i * 13.f, -8, i * 13.5f, -34) - 1.3f);
      float a = lim(.5f - d, 0, 1); if (a <= 0) continue;
      uint16_t& z = buf[(y - Y) * W + x - X]; mezcla(z, MANO, a); mezcla(z, DEDO, fminf(a, fmaxf(lim(.5f - raya, 0, 1), lim((d + 3.2f) * .7f, 0, 1) * .8f)));
    }
  }
  static float seg(float x, float y, float ax, float ay, float bx, float by) {
    float vx = bx - ax, vy = by - ay, k = lim(((x - ax) * vx + (y - ay) * vy) / (vx * vx + vy * vy), 0, 1);
    vx = x - ax - k * vx; vy = y - ay - k * vy; return sqrtf(vx * vx + vy * vy);
  }
  void zeta(uint16_t* buf, int X, int Y, int W, int H, int i) const {
    float f = t * .28f + i / 3.f; f -= floorf(f);
    float s = 4 + f * 8, cx = 226 + f * 52 + sinf(f * 7) * 5, cy = 82 - f * 40, a = lim(f * 5, 0, 1) * lim((1 - f) * 3, 0, 1) * lim(sueno * 2 - 1, 0, 1);
    int x0, y0, x1, y1; if (!corta(cx - s - 3, cy - s - 3, cx + s + 3, cy + s + 3, X, Y, W, H, x0, y0, x1, y1)) return;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
      float px = x + .5f, py = y + .5f, d = fminf(seg(px, py, cx - s, cy - s, cx + s, cy - s), fminf(seg(px, py, cx + s, cy - s, cx - s, cy + s), seg(px, py, cx - s, cy + s, cx + s, cy + s)));
      mezcla(buf[(y - Y) * W + x - X], LUNA, lim(1.3f + s * .1f - d + .5f, 0, 1) * a);
    }
  }
};

}  // namespace cara
