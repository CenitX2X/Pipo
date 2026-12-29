// Reconoce tres palmadas seguidas a ritmo y dice cada cuánto van. No usa nada de Arduino.
// Una palmada empieza de golpe, suena "a chasquido" (muy agudo) y se apaga enseguida. La voz no hace las tres cosas.
#pragma once
#include <stdint.h>
#include <math.h>
namespace palmas {
class Palmas {
 public:
  float minimo = -38;            // en dB: lo flojas que pueden ser
  // Trocitos de sonido a 16000 Hz. Devuelve los segundos entre palmadas, o 0
  float oye(const int16_t* s, int n) {
    float r = 0; for (int i = 0; i + PASO <= n; i += PASO) { float q = trozo(s + i); if (q > 0) r = q; } return r;
  }
 private:
  static const int PASO = 128;                                            // 8 ms
  static constexpr float DT = PASO / 16000.f;
  float ult[3] = {-60, -60, -60}, fondo = -60, pico = -90, t = 0, tPico = -9, t1 = -9, t2 = -9, calla = 1; int k = 0;
  float trozo(const int16_t* s) {
    float m = 0, e = 0, d = 0; for (int i = 0; i < PASO; i++) m += s[i]; m /= PASO;
    for (int i = 0; i < PASO; i++) { e += (s[i] - m) * (s[i] - m); if (i) d += (float)(s[i] - s[i - 1]) * (s[i] - s[i - 1]); }
    float nivel = 10 * log10f(e / PASO / 1.07e9f + 1e-9f), agudo = d / (e + 1);      // agudo: 0 grave, 2 ruido puro
    float antes = ult[k]; ult[k] = nivel; k = (k + 1) % 3; t += DT;
    fondo += (nivel - fondo) * (nivel < fondo ? .08f : .004f); if (calla > 0) calla -= DT;
    if (pico > -89) {                                                      // hay una candidata: ¿se apaga pronto?
      if (nivel > pico) pico = nivel;
      if (t - tPico > .09f) { bool vale = nivel < pico - 7; pico = -90; if (vale) return palmada(tPico); }
      return 0;
    }
    if (nivel > minimo && nivel > fondo + 16 && nivel > antes + 12 && agudo > .15f) { pico = nivel; tPico = t; }
    return 0;
  }
  float palmada(float a) {
    float i1 = t2 - t1, i2 = a - t2; t1 = t2; t2 = a;
    if (calla > 0 || i1 < .2f || i2 < .2f || i1 > 1 || i2 > 1 || fabsf(i1 - i2) > .3f * (i1 + i2) / 2) return 0;
    calla = 3; return (i1 + i2) / 2;
  }
};
}  // namespace palmas
