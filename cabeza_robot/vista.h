// La vista del robot: encuentra caras de frente y nota dónde se mueve algo.
// No reconoce quién es nadie, no guarda ninguna imagen y no usa nada de Arduino.
#pragma once
#include <string.h>
#include <math.h>
#include "cascada.h"

namespace vista {

struct Cara { float x, y, tam; int votos; };              // centro y ancho, en puntos de la imagen
struct Visto { bool cara = false, mueve = false; float x = 0, y = 0, metros = 9, mx = 0; };   // x: -1 izquierda, 1 derecha

class Vista {
 public:
  static const int MAXW = 320, MAXH = 240;
  int minVotos = 4;
  Cara mejor{0, 0, 0, 0};

  // memoria: (MAXW + 1) * (MAXH + 1) números de 16 bits
  void empieza(uint16_t* memoria) { I = memoria; }

  // Mira una imagen en grises. "quieto": el robot no se está moviendo
  Visto mira(const uint8_t* g, int w, int h, bool quieto, float anguloCampo = 60) {
    Visto v; busca(g, w, h);
    seguidas = mejor.votos ? (seguidas < 4 ? seguidas + 1 : 4) : (seguidas > 0 ? seguidas - 1 : 0);
    if (mejor.votos) {
      float k = seguidas > 1 ? .55f : 1; sx += (mejor.x - sx) * k; sy += (mejor.y - sy) * k; st += (mejor.tam - st) * k;
    }
    if (seguidas >= 2) {                                  // hace falta verla dos veces, para no fiarse de una mancha
      v.cara = true; v.x = sx / w * 2 - 1; v.y = sy / h * 2 - 1;
      v.metros = .135f * w / (2 * tanf(anguloCampo * .00872665f) * st);   // una cara mide unos 13,5 cm
    }
    v.mueve = movimiento(g, w, h, quieto, v.mx);
    return v;
  }

 private:
  uint16_t* I = nullptr; int seguidas = 0; float sx = 0, sy = 0, st = 0;
  uint8_t antes[40 * 30]; int calma = 0;
  Cara c[64]; int nc = 0;

  // ¿Hay una cara en este recuadro? Son sumas de bloques: rápido y sin decimales
  bool esCara(const uint16_t* p, int fila) const {
    const Pregunta* q = PREG;
    for (int e = 0; e < NETAPAS; e++) {
      float s = 0;
      for (int i = 0; i < ETAPAS[e].n; i++, q++) {
        const uint16_t* a = p + q->y * fila + q->x; int w = q->w, hf = q->h * fila;
        const uint16_t *b = a + hf, *d = b + hf, *f = d + hf;
        #define B(u, v, k) (uint16_t)(v[(k + 1) * w] - v[k * w] - u[(k + 1) * w] + u[k * w])
        uint16_t m = B(b, d, 1);
        unsigned n = (B(a, b, 0) >= m) << 7 | (B(a, b, 1) >= m) << 6 | (B(a, b, 2) >= m) << 5 | (B(b, d, 2) >= m) << 4 |
                     (B(d, f, 2) >= m) << 3 | (B(d, f, 1) >= m) << 2 | (B(d, f, 0) >= m) << 1 | (B(b, d, 0) >= m);
        #undef B
        s += q->mapa[n >> 5] & (1u << (n & 31)) ? q->si : q->no;
      }
      if (s < ETAPAS[e].umbral) return false;
    }
    return true;
  }

  void busca(const uint8_t* g, int w, int h) {
    nc = 0; mejor.votos = 0;
    for (float esc = 1.0f; h / esc > CARA + 2; esc *= 1.2f) {
      int W = (int)(w / esc), H = (int)(h / esc), F = W + 1; uint32_t paso = (uint32_t)(esc * 65536);
      memset(I, 0, F * sizeof(uint16_t));
      for (int y = 0; y < H; y++) {                       // imagen reducida y suma acumulada, de una vez
        const uint8_t* r = g + ((y * paso + paso / 2) >> 16) * w; uint16_t s = 0, *o = I + (y + 1) * F; const uint16_t* u = o - F; o[0] = 0;
        uint32_t px = paso / 2; if (esc < 1.5f) for (int x = 0; x < W; x++, px += paso) { s += r[px >> 16]; o[x + 1] = u[x + 1] + s; }
        else { const uint8_t* r2 = r + (r + w < g + w * h ? w : 0); for (int x = 0; x < W; x++, px += paso) { int i = px >> 16, j = i + (i + 1 < w); s += (r[i] + r[j] + r2[i] + r2[j]) >> 2; o[x + 1] = u[x + 1] + s; } }
      }
      int salto = esc < 2 ? 2 : 1;
      for (int y = 0; y + CARA < H; y += salto) for (int x = 0; x + CARA < W; x += salto)
        if (esCara(I + y * F + x, F)) junta((x + CARA / 2.f) * esc, (y + CARA / 2.f) * esc, CARA * esc);
    }
    for (int i = 0; i < nc; i++) if (c[i].votos >= minVotos && c[i].votos * c[i].tam > mejor.votos * mejor.tam) mejor = c[i];
  }
  void junta(float x, float y, float t) {                 // une los aciertos que caen en el mismo sitio
    for (int i = 0; i < nc; i++) { Cara& k = c[i];
      if (fabsf(k.x - x) < k.tam * .3f && fabsf(k.y - y) < k.tam * .3f && t < k.tam * 1.6f && t > k.tam * .62f) { float n = ++k.votos; k.x += (x - k.x) / n; k.y += (y - k.y) / n; k.tam += (t - k.tam) / n; return; } }
    if (nc < 64) c[nc++] = Cara{x, y, t, 1};
  }

  int conMov = 0;
  // Compara con la imagen anterior, por cuadritos. Solo vale con el robot quieto
  bool movimiento(const uint8_t* g, int w, int h, bool quieto, float& mx) {
    int cw = w / 40, ch = h / 30, dif[1200]; long ms = 0; float n = 0, s = 0;
    for (int j = 0; j < 30; j++) for (int i = 0; i < 40; i++) {
      int a = 0; for (int y = 0; y < ch; y += 2) for (int x = 0; x < cw; x += 2) a += g[(j * ch + y) * w + i * cw + x];
      a /= ((ch + 1) / 2) * ((cw + 1) / 2); int& d = dif[j * 40 + i]; d = a - antes[j * 40 + i]; antes[j * 40 + i] = a; ms += d;
    }
    calma = quieto ? (calma < 5 ? calma + 1 : 5) : 0; if (calma < 3) { conMov = 0; return false; }
    int m = ms / 1200;                                    // si cambia toda la luz, no es movimiento
    for (int j = 0; j < 30; j++) for (int i = 0; i < 40; i++) if (dif[j * 40 + i] - m > 14 || dif[j * 40 + i] - m < -14) { n++; s += i; }
    if (n < 10 || n > 700) { conMov = 0; return false; }
    if (++conMov < 2) return false;                     // un solo destello (una lámpara) no cuenta
    mx = s / n / 19.5f - 1; return true;
  }
};
}  // namespace vista
