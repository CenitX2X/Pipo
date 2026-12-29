// Nota los ruidos fuertes y de repente: una palmada, un golpe, algo que se cae.
// No usa nada de Arduino. Se le dan trocitos de sonido de 16 ms.
#pragma once
#include <stdint.h>
#include <math.h>
namespace susto {
class Susto {
 public:
  float minimo = -20;            // en dB: 0 es lo más fuerte que oye. Más alto = menos asustadizo
  float nivel = -90, maximo = -90, fondo = -60;
  bool oye(const int16_t* s, int n) {
    if (n < 32) return false;
    float m = 0, e = 0; for (int i = 0; i < n; i++) m += s[i]; m /= n;
    for (int i = 0; i < n; i++) e += (s[i] - m) * (s[i] - m);
    nivel = 10 * log10f(e / n / 1.07e9f + 1e-9f); if (nivel > maximo) maximo = nivel;
    float antes = ult[k]; ult[k] = nivel; k = (k + 1) % 4;                 // hace 64 ms
    fondo += (nivel - fondo) * (nivel < fondo ? .1f : .006f);
    if (calla > 0) { calla--; return false; }
    if (llevo < 60) { llevo++; return false; }                              // el primer segundo solo escucha
    if (nivel > minimo && nivel > fondo + 24 && nivel > antes + 18) { calla = 500; return true; }   // y 8 segundos sin repetir
    return false;
  }
 private:
  float ult[4] = {-60, -60, -60, -60}; int k = 0, calla = 0, llevo = 0;
};
}  // namespace susto
