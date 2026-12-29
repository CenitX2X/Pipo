// Reconoce el nombre del robot comparando lo que oye con ejemplos grabados por la familia.
// No necesita internet ni guarda la voz: de cada ejemplo solo queda su "huella" (unos números).
// No usa nada de Arduino: es el mismo código en la placa y en la página de prueba.
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace oido {

const int HZ = 16000, VENTANA = 400, SALTO = 240, NFFT = 512;     // trozos de 25 ms cada 15 ms
const int BANDAS = 22, NC = 12, DIM = NC * 2;                      // 12 rasgos del sonido y cómo cambian
const int MAXT = 80, MAXE = 24, MAXF = 200;                        // ejemplo de 1,2 s como mucho; 24 ejemplos; frase de 3 s

struct Ejemplo { uint8_t bueno; uint8_t n; float r[MAXT][DIM]; };  // bueno: 1 = el nombre, 0 = otra palabra
enum Oyo { NADA, OTRA, NOMBRE, APRENDIDO, MUY_CORTO };

class Oido {
 public:
  Ejemplo* ej = nullptr; int nej = 0;   // la memoria de los ejemplos la pone quien lo usa
  float exigencia = 1.0f;               // más bajo = más exigente
  float dNombre = 9, dOtra = 9, limite = 0, nivel = -90, ruido = -60;
  bool hablando = false;

  void empieza(Ejemplo* memoria) {
    ej = memoria;
    for (int i = 0; i < VENTANA; i++) ham[i] = .54f - .46f * cosf(6.2831853f * i / (VENTANA - 1));
    for (int i = 0; i < NFFT / 2; i++) { co[i] = cosf(6.2831853f * i / NFFT); se[i] = sinf(6.2831853f * i / NFFT); }
    for (int b = 0; b < BANDAS + 2; b++) { float a = mel(130), z = mel(6800), m = a + (z - a) * b / (BANDAS + 1); borde[b] = 700 * (powf(10, m / 2595) - 1) * NFFT / HZ; }
    for (int k = 0; k < NC; k++) for (int b = 0; b < BANDAS; b++) dct[k][b] = cosf(3.1415927f * (k + 1) * (b + .5f) / BANDAS) * (1 + 5.5f * sinf(3.1415927f * (k + 1) / 12)) * .2f;
  }
  // Lo próximo que oiga se lo aprende: 1 = es el nombre, 0 = es otra palabra
  void aprende(int bueno) { aprender = bueno; }
  void olvida() { nej = 0; aprender = -1; }

  // Va recibiendo el sonido. Devuelve lo que ha pasado
  Oyo oye(const int16_t* x, int n) {
    Oyo res = NADA;
    for (int i = 0; i < n; i++) {
      float v = x[i]; cont += (v - cont) * .002f; v -= cont;          // quita la corriente continua
      cola[nc++] = v - .95f * ant; ant = v;
      if (nc == VENTANA) { Oyo r = trozo(); if (r) res = r; memmove(cola, cola + SALTO, (VENTANA - SALTO) * sizeof(float)); nc = VENTANA - SALTO; }
    }
    return res;
  }

  // Decide el límite mirando cuánto se parecen entre sí los ejemplos del nombre
  void ajusta() {
    float s = 0; int k = 0;
    for (int i = 0; i < nej; i++) if (ej[i].bueno) {
      float a = 99, b = 99;
      for (int j = 0; j < nej; j++) if (j != i && ej[j].bueno) { float d = parecido(ej[j], ej[i].r, ej[i].n); if (d < a) { b = a; a = d; } else if (d < b) b = d; }
      if (a < 99) { s += b < 99 ? (a + b) / 2 : a; k++; }
    }
    limite = k ? s / k * 1.22f : 0;
  }

 private:
  float ham[VENTANA], co[NFFT / 2], se[NFFT / 2], borde[BANDAS + 2], dct[NC][BANDAS];
  float cola[VENTANA], cont = 0, ant = 0, re[NFFT], im[NFFT];
  float f[MAXF][DIM]; int arranque = 40, nf = 0, nc = 0, alto = 0, bajo = 0, previos = 0, aprender = -1;
  float prev[10][NC];
  float a1[MAXF + 1], a2[MAXF + 1]; int l1[MAXF + 1], l2[MAXF + 1];

  static float mel(float h) { return 2595 * log10f(1 + h / 700); }

  void fft() {
    for (int i = 1, j = 0; i < NFFT; i++) { int b = NFFT >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; } }
    memset(im, 0, sizeof(im));
    for (int l = 2; l <= NFFT; l <<= 1) { int h = l / 2, p = NFFT / l;
      for (int i = 0; i < NFFT; i += l) for (int k = 0; k < h; k++) {
        float c = co[k * p], s = -se[k * p]; int u = i + k, w = u + h;
        float tr = re[w] * c - im[w] * s, ti = re[w] * s + im[w] * c; re[w] = re[u] - tr; im[w] = im[u] - ti; re[u] += tr; im[u] += ti; } }
  }

  Oyo trozo() {
    float e = 0; for (int i = 0; i < VENTANA; i++) { e += cola[i] * cola[i]; re[i] = cola[i] * ham[i]; }
    memset(re + VENTANA, 0, (NFFT - VENTANA) * sizeof(float));
    nivel = 10 * log10f(e / VENTANA / 1.07e9f + 1e-10f);
    fft();
    float lb[BANDAS], c[NC];
    for (int b = 0; b < BANDAS; b++) {
      float s = 0; int i0 = (int)borde[b] + 1, i1 = (int)borde[b + 2];
      for (int i = i0; i <= i1 && i < NFFT / 2; i++) { float w = i < borde[b + 1] ? (i - borde[b]) / (borde[b + 1] - borde[b]) : (borde[b + 2] - i) / (borde[b + 2] - borde[b + 1]); if (w > 0) s += w * (re[i] * re[i] + im[i] * im[i]); }
      lb[b] = logf(s + 2e4f);
    }
    for (int k = 0; k < NC; k++) { c[k] = 0; for (int b = 0; b < BANDAS; b++) c[k] += dct[k][b] * lb[b]; }
    // ¿Hay alguien hablando? Compara con el ruido de fondo, que va aprendiendo
    float um = fmaxf(ruido + 7, -66); bool voz = nivel > um;
    if (!hablando) {
      ruido += (nivel - ruido) * (nivel < ruido ? .2f : arranque > 0 ? .15f : .01f); if (arranque > 0) { arranque--; return NADA; }
      if (previos == 10) memmove(prev, prev + 1, 9 * sizeof(prev[0])); else previos++;
      memcpy(prev[previos - 1], c, sizeof(c));
      alto = voz ? alto + 1 : 0;
      if (alto >= 2) { hablando = true; bajo = 0; nf = 0; for (int i = fmaxf(0, previos - 6); i < previos; i++) memcpy(f[nf++], prev[i], sizeof(c)); alto = 0; }
      return NADA;
    }
    if (nf < MAXF) memcpy(f[nf++], c, sizeof(c));
    bajo = nivel > um - 2.5f ? 0 : bajo + 1;
    if (bajo < 18 && nf < MAXF) return NADA;                         // 270 ms de silencio: ha terminado
    hablando = false; previos = 0; int largo = nf - (bajo > 14 ? bajo - 3 : 0); if (nf == MAXF) ruido += 6;
    if (largo < 11) { if (aprender < 0) return NADA; return MUY_CORTO; }
    return juzga(largo);
  }

  Oyo juzga(int n) {
    // Resta la media (quita el efecto del micrófono y de la sala) y añade cómo cambia cada rasgo
    float m[NC] = {0}; for (int i = 0; i < n; i++) for (int k = 0; k < NC; k++) m[k] += f[i][k] / n;
    for (int i = 0; i < n; i++) for (int k = 0; k < NC; k++) f[i][k] -= m[k] * .8f;
    for (int i = 0; i < n; i++) { int a = i > 1 ? i - 2 : 0, z = i < n - 2 ? i + 2 : n - 1; for (int k = 0; k < NC; k++) f[i][NC + k] = (f[z][k] - f[a][k]) * .8f; }
    if (aprender >= 0) {
      if (n > MAXT) return MUY_CORTO;
      if (nej == MAXE) { memmove(ej, ej + 1, (MAXE - 1) * sizeof(Ejemplo)); nej--; }
      Ejemplo& e = ej[nej++]; e.bueno = aprender; e.n = n; memcpy(e.r, f, n * sizeof(f[0])); aprender = -1; ajusta(); return APRENDIDO;
    }
    float a = 99, b = 99; dOtra = 99;
    for (int i = 0; i < nej; i++) { float d = parecido(ej[i], f, n);
      if (ej[i].bueno) { if (d < a) { b = a; a = d; } else if (d < b) b = d; } else if (d < dOtra) dOtra = d; }
    dNombre = b < 99 ? (a + b) / 2 : a;
    return limite > 0 && dNombre < limite * exigencia && a < dOtra * .97f ? NOMBRE : OTRA;
  }

  // Lo busca dentro de la frase ("¡Pipo, ven!") estirando o encogiendo el tiempo. Más bajo = más parecido
  float parecido(const Ejemplo& e, const float (*g)[DIM], int n) {
    float *p = a1, *q = a2; int *lp = l1, *lq = l2; float mejor = 99;
    for (int j = 0; j <= n; j++) { p[j] = j * .0f; lp[j] = 0; }
    for (int i = 0; i < e.n; i++) {
      q[0] = 1e9f; lq[0] = 1;
      for (int j = 1; j <= n; j++) {
        float d = 0; const float *u = e.r[i], *v = g[j - 1]; for (int k = 0; k < DIM; k++) { float w = u[k] - v[k]; d += w * w; } d = sqrtf(d);
        float x = p[j - 1], y = p[j] + d * .35f, z = q[j - 1] + d * .35f; int l = lp[j - 1];
        if (i == 0) { y = 1e9f; z = 1e9f; }
        if (y < x) { x = y; l = lp[j]; } if (z < x) { x = z; l = lq[j - 1]; }
        q[j] = x + d; lq[j] = l + 1;
      }
      float* t = p; p = q; q = t; int* s = lp; lp = lq; lq = s;
    }
    for (int j = 1; j <= n; j++) { float d = p[j] / lp[j]; if (d < mejor) mejor = d; }
    return mejor;
  }
};
}  // namespace oido
