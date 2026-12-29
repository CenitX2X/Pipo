// El comportamiento y las paradas de seguridad del robot. No usa nada de Arduino:
// así se puede probar en un simulador antes de tener las piezas.
#pragma once
#include <stdint.h>
#include <math.h>

namespace cuerpo {

// ---------- LO QUE PUEDES CAMBIAR ----------
struct Gustos {
  float velocidad = 0.20f;       // metros por segundo cuando va hacia la niña
  float velPaseo = 0.10f;        // cuando pasea
  float distancia = 0.35f;       // a cuántos metros se para delante de ella
  float cadaMin = 60, cadaMax = 90;   // cada cuántos segundos la busca por su cuenta
  float juegoMax = 20;           // segundos seguidos moviéndose como mucho
  float descanso = 6;            // segundos quieto después de moverse
  bool persigue = true;          // si ella se aleja, va detrás
  float pilla = 0.5f;            // ganas de jugar al pilla-pilla: 0 nunca, 1 siempre que se le acerque
};
// ---------- SEGURIDAD: mejor no tocar ----------
const float INCL_MAX = 12, INCL_OK = 6;      // grados de inclinación para soltar y volver
const float HUECO = 0.025f;                  // suelo 25 mm más lejos de lo normal = escalón
const float TOPE = 0.12f;                    // no avanza con algo a menos de 12 cm
const float VEL_TOPE = 0.24f, FRENADA = 1.2f, ARRANQUE = 0.35f;

enum Estado : uint8_t { DORMIDO, QUIETO, BUSCANDO, YENDO, DELANTE, PASEO, APARTANDO, SUELTO, JUGANDO, BAILANDO, ESTATUA };
// Los mismos números de gesto que la pantalla
enum { G_NEUTRA, G_FELIZ, G_RISA, G_SORPRESA, G_CURIOSA, G_BOSTEZO, G_DORMIDA, G_MAREO, G_GUINO, G_PENA, G_CARCAJADA, G_TAPADA, G_MIMOSA };
enum { DEL_DER, DEL_IZQ, ATR_DER, ATR_IZQ };

struct Sentidos {
  bool sensoresBien = false;     // todos los sensores de seguridad responden
  float frente = 9;              // metros hasta lo que tiene delante (9 = nada)
  float suelo[4] = {0, 0, 0, 0}; // cuánto más lejos de lo normal está el suelo, en metros
  float incl = 0;                // grados inclinado
  float golpe = 0;               // sacudida, en m/s2
  float vI = 0, vD = 0;          // velocidad real de cada rueda, m/s
  float giro = 0;                // grados girados desde el encendido (+ a la izquierda)
  float luz = 1;                 // 0 a 1
  bool nombre = false;           // la han llamado (solo un instante)
  bool cara = false; float caraX = 0, caraY = 0, caraM = 9;   // ve una cara: -1 izquierda, 1 derecha; a cuántos metros
  bool ve = false;               // la cámara está conectada y funciona
  bool mueve = false; float mueveX = 0; // algo se mueve por ahí
  float pila = 0;                // voltios de la pila (0 = no se sabe)
  bool mimo = false;             // le tocan la cara
  bool caricia = false;          // le dejan el dedo puesto, acariciando
  float palmas = 0;              // tres palmadas seguidas: segundos entre una y otra (solo un instante)
  bool ruido = false;            // ha sonado algo fuerte de repente (solo un instante)
};
struct Ordenes {
  float vI = 0, vD = 0;          // velocidad pedida a cada rueda, m/s
  bool suelta = true;            // motores sin corriente
  int gesto = -1;                // gesto nuevo para la pantalla, o -1
  float mx = 0, my = 0;          // hacia dónde mira
};

class Logica {
 public:
  Gustos g;
  Estado estado = QUIETO;
  const char* motivo = "";       // por qué se paró la última vez
  void semilla(uint32_t s) { rnd = s | 1; }
  float energia = 0.8f;          // el humor: 0 cansado, 1 con muchas ganas
  void olvida() { haceQue = 200; caraSeg = 0; }                                       // como si hiciera mucho que no la ve
  void recuerda() { haceQue = 0; }                                                    // como si la acabara de ver
  void empiezaEstatuas() { cambia(ESTATUA); di(G_CURIOSA); movido = false; pasito = calma = 0; lado = 1; haceQue = 0; }

  Ordenes paso(float dt, const Sentidos& s) {
    Ordenes o; t += dt; gesto = -1;
    if (s.nombre || s.cara || s.mimo || s.mueve) compania = 180; else compania -= dt;
    oscuro = s.luz < .25f ? oscuro + dt : 0;
    moviendo = fabsf(vI) + fabsf(vD) > .02f ? moviendo + dt : fmaxf(0, moviendo - dt * g.juegoMax / g.descanso);

    float falta = s.cara ? haceQue : 0;                              // cuánto hacía que no la veía
    if (s.cara) { ladoVisto = s.caraX > 0 ? 1 : -1; haceQue = 0; } else { haceQue += dt; if (s.mueve) ladoVisto = s.mueveX > 0 ? 1 : -1; }
    floja = s.pila > 2.5f && s.pila < (floja ? 3.55f : 3.35f);      // pila baja: no se mueve
    float cerca = s.cara && s.caraM < s.frente ? s.caraM : s.frente; // lo más cercano, por el sensor o por la cara

    // Cuánto camino libre deja detrás: solo retrocede por donde acaba de pasar
    float md = (s.vI + s.vD) / 2 * dt; if (fabsf(s.giro - giroV) > 25) { vengo = 0; giroV = s.giro; }
    vengo = fmaxf(0, fminf(.25f, vengo + md)); quieto = fabsf(md) > .0004f ? 0 : quieto + dt; if (quieto > 20 || libre()) vengo = 0;
    // ¿Se le acerca alguien estando parado?
    bool parado = quieto > .4f; if (!parado) ref = cerca; ref += (cerca - ref) * fminf(1, dt * (cerca > ref ? 6 : .7f));
    bool acerca = parado && ref - cerca > .07f && cerca < .30f && t > tPilla;

    // El humor: jugar cansa y estar tranquilo descansa
    bool activo = fabsf(vI) + fabsf(vD) > .02f;
    energia = fmaxf(0, fminf(1, energia + dt * (estado == DORMIDO ? 1 / 120.f : activo ? -1 / 60.f : 1 / 300.f)));
    cansado = energia < (cansado ? .5f : .25f);
    // ¿Se ha tapado la cara y ha vuelto a salir? Solo cuenta si él está parado delante
    bool enCorro = (estado == QUIETO || estado == DELANTE) && quieto > .4f; bool cucu = false, donde = false;
    if (!enCorro) caraSeg = tapada = 0;
    else if (s.cara) { cucu = tapada > .2f && tapada < 4 && fabsf(s.caraX - xAntes) < .45f; tapada = 0; caraSeg += dt; xAntes = s.caraX; if (s.caraM > 1.4f) caraSeg = 0; }
    else { if (caraSeg > 1) tapada = dt; else if (tapada > 0) { float a = tapada; tapada += dt; donde = a < .5f && tapada >= .5f; if (tapada > 4) tapada = 0; } caraSeg = 0; }

    // 1. Lo primero, la seguridad: ¿hay que soltar los motores?
    int huecos = 0; for (float h : s.suelo) huecos += h > HUECO;
    aire = huecos >= 3 ? aire + dt : 0;
    float media = (s.vI + s.vD) / 2, pide = (vI + vD) / 2;
    bool atasco = (fabsf(vI) > .06f && fabsf(s.vI) < .012f) || (fabsf(vD) > .06f && fabsf(s.vD) < .012f);
    tAtasco = atasco && !libre() ? tAtasco + dt : 0;
    bool empujon = s.golpe > 6 || fabsf(media - pide) > .16f;
    if (!s.sensoresBien) suelta(1, "sensores", G_PENA);
    else if (s.incl > INCL_MAX) suelta(1, "inclinado", G_MAREO);
    else if (aire > .08f) suelta(1, "en brazos", G_FELIZ);
    else if (tAtasco > .35f) { suelta(1.5f, "rueda frenada", G_SORPRESA); cambia(QUIETO); }
    else if (empujon && !libre() && t > tEmp) { suelta(.7f, "empujon", G_RISA); tEmp = t + 2; compania = 180; }
    if (estado == SUELTO && s.incl > INCL_OK) espera = fmaxf(espera, .8f);
    if (libre()) {
      espera -= dt; vI = vD = 0; o.gesto = gesto; calla();
      if (espera <= 0) { cambia(QUIETO); pausa = 1.5f; }
      return o;
    }

    // 2. Qué le apetece hacer
    float av = 0, gi = 0;        // avance en m/s y giro en rad/s (+ a la izquierda)
    te += dt; pausa -= dt; proxima -= dt; tPaseo -= dt;
    for (int i = 0; i < 3; i++) if (cuando[i] > 0 && (cuando[i] -= dt) <= 0 && (estado == QUIETO || estado == DELANTE)) di(que[i]);
    despierto -= dt; bool noche = oscuro > 1.5f;
    if (estado != DORMIDO && oscuro > 6 && despierto <= 0 && estado != APARTANDO) { cambia(DORMIDO); di(G_BOSTEZO); }
    if (s.nombre && noche && estado != APARTANDO) { cambia(QUIETO); calla(); di(G_FELIZ); despierto = 20; pausa = 3; }       // de noche contesta, pero no se mueve
    else if (s.nombre && estado != APARTANDO && !floja) { calla(); cambia(BUSCANDO); di(G_SORPRESA); g0 = s.giro; sentido = ladoVisto; pausa = .7f; moviendo = 0; }
    else if (s.palmas > 0 && estado != DORMIDO && estado != APARTANDO && !noche && !floja) {   // ¡a bailar!
      if (moviendo < g.juegoMax * .8f) { calla(); baila(fmaxf(.35f, fminf(.8f, s.palmas)), 8, energia > .2f); } else { cambia(QUIETO); di(G_RISA); }
    }
    else if (s.ruido && estado != DORMIDO && estado != APARTANDO && estado != BAILANDO && t > tSusto) {    // un ruido fuerte: se para y se sorprende, no huye
      if (estado != QUIETO) cambia(QUIETO);
      calla(); di(G_SORPRESA); luego(1.6f, G_CURIOSA); tSusto = t + 8; pausa = fmaxf(pausa, 2.5f); tPilla = t + 4;
    }
    bool despierta = estado != DORMIDO && estado != APARTANDO;
    if (s.mimo && !habiaMimo && despierta) {                                           // cosquillas: se para, y cuantas más, más se ríe
      cosquillas = t - tMimo < 2.5f ? cosquillas + 1 : 1; tMimo = t; pausa = fmaxf(pausa, 2.5f); tPilla = t + 3; calla();
      int q = cosquillas == 1 ? G_FELIZ : cosquillas < 4 ? G_RISA : G_CARCAJADA; if (q != ultCosq || t - tCosq > 1) { di(q); ultCosq = q; tCosq = t; }
      if (estado != QUIETO && estado != DELANTE) cambia(QUIETO);
    }
    habiaMimo = s.mimo;
    if (s.caricia && despierta) {                                                      // una caricia lenta lo relaja
      if (!habiaCaricia || t - tCaricia > 2.5f) { di(G_MIMOSA); tCaricia = t; }
      energia = fmaxf(.3f, energia - dt * .03f); pausa = fmaxf(pausa, 2); tPilla = t + 3; cosquillas = 0; if (estado != QUIETO && estado != DELANTE) cambia(QUIETO);
    }
    habiaCaricia = s.caricia;
    if (cucu && t > tCucu && !noche) { calla(); di(G_SORPRESA); luego(.55f, cucus++ % 3 == 2 ? G_CARCAJADA : G_RISA); tCucu = t + 1; pausa = fmaxf(pausa, 3.5f); te = 0; tIdea = azar(8, 16); }
    else if (donde && !s.caricia && t - tMimo > 2 && !noche) di(G_CURIOSA);              // «¿dónde está?»
    else if (falta > 20 && !cucu && !noche && estado == QUIETO) porSaludar = falta;
    if (porSaludar > 0) {                                                              // ¡hola! Más contento cuanto más hacía que no la veía
      if (estado != QUIETO || s.caricia || t - tMimo < 2) porSaludar = 0;
      else if (caraSeg > .5f) { calla(); if (porSaludar > 120 && !floja && moviendo <= 0) { baila(.4f, 4, false); di(G_CARCAJADA); } else di(porSaludar > 60 ? G_RISA : G_FELIZ); porSaludar = 0; }
      else if (haceQue > 1.5f) porSaludar = 0;
    }
    if (acerca && (estado == QUIETO || estado == DELANTE) && !noche) {                 // ¡que me pillas!
      tPilla = t + 5; ref = cerca;
      if (!floja && moviendo < g.juegoMax * .8f && azar(0, 1) < g.pilla * (.3f + .7f * energia)) {             // con sitio detrás retrocede; si no, se gira y se asoma
        cambia(JUGANDO); di(G_SORPRESA); fase = false; asoma = vengo < .08f; meta = fminf(vengo, .16f); g0 = s.giro; lado = azar(-1, 1) > 0 ? 1 : -1;
      }
      else di(G_RISA);
    }
    switch (estado) {
      case DORMIDO:
        if (te > 2.6f && te - dt <= 2.6f) di(G_DORMIDA);
        if (oscuro == 0 && te > 4) { cambia(QUIETO); di(G_FELIZ); pausa = 3; }
        break;
      case QUIETO:
        o.mx = s.cara ? s.caraX : s.mueve ? s.mueveX * .8f : 0; o.my = s.cara ? s.caraY * .7f : 0;
        if (floja) { if (t > tAviso) { di(G_BOSTEZO); tAviso = t + 25; } break; }
        if (!cansado && antesCansado) { di(G_FELIZ); proxima = fminf(proxima, 3); } antesCansado = cansado;      // ya ha descansado: vuelve con ganas
        tIdea -= dt; movSeg = s.mueve && haceQue < 10 ? movSeg + dt : fmaxf(0, movSeg - dt * 2);
        if (noche || pausa > 0 || moviendo > 0) break;
        if (tIdea <= 0 && porSaludar <= 0) {                                                      // cositas sueltas, para que parezca vivo
          tIdea = azar(9, 20); float q = azar(0, 1);
          if (cansado) di(G_BOSTEZO);
          else if (s.cara && s.caraM < 1.3f && q < .55f) { di(G_TAPADA); float a = azar(1.6f, 2.6f); luego(a, G_SORPRESA); luego(a + .6f, G_RISA); pausa = a + 2.5f; }   // cucú, le toca a él
          else di(q < .7f ? G_CURIOSA : q < .88f ? G_GUINO : G_FELIZ);
          break;
        }
        if (movSeg > 1.5f && energia > .45f && t > tEstatua) { tEstatua = t + azar(90, 180); empiezaEstatuas(); break; }
        if (proxima <= 0 && compania > 0) { proxima = azar(g.cadaMin, g.cadaMax) * (2 - energia); cambia(BUSCANDO); di(G_CURIOSA); g0 = s.giro; sentido = ladoVisto; }
        else if (tPaseo <= 0) { tPaseo = azar(18, 40); cambia(PASEO); lado = azar(-1, 1); dura = azar(1, 2.2f); }
        break;
      case BUSCANDO:             // gira despacio hasta ver una cara o algo cerca
        if (pausa > 0) break;
        if (s.cara) { o.mx = s.caraX; o.my = s.caraY * .7f; if (fabsf(s.caraX) < .25f) { cambia(YENDO); di(G_FELIZ); } else gi = -s.caraX * 1.6f; }
        else if (!s.ve && te > 1 && s.frente < 1.3f && s.frente > TOPE) { cambia(YENDO); di(G_FELIZ); }
        else if (fabsf(s.giro - g0) > 370 || te > 9) { cambia(QUIETO); di(G_CURIOSA); pausa = 3; }      // no pone pena: que ella no se sienta mal por irse
        else { gi = -sentido * 1.1f; o.mx = sentido; }
        break;
      case YENDO: {
        float d = cerca - g.distancia;
        if (cerca < g.distancia + .02f) { cambia(DELANTE); di(G_RISA); break; }
        if (te > 9 || moviendo > g.juegoMax) { cambia(QUIETO); pausa = 2; break; }
        if (haceQue > 1.5f && s.frente > 1.3f) { cambia(BUSCANDO); g0 = s.giro; sentido = ladoVisto; di(G_CURIOSA); break; }   // la ha perdido
        av = fminf(g.velocidad * (.75f + .25f * energia), .05f + d * .6f); if (s.cara) { gi = -s.caraX * .9f; o.mx = s.caraX; o.my = s.caraY * .7f; } break; }
      case DELANTE:
        o.mx = s.cara ? s.caraX : 0; o.my = s.cara ? s.caraY * .7f : -.4f;
        lejos = s.cara && cerca > g.distancia + .35f ? lejos + dt : 0;
        if (g.persigue && lejos > .5f && moviendo < g.juegoMax * .8f) { lejos = 0; cambia(YENDO); di(G_FELIZ); break; }           // se va: detrás de ella
        if (te > 4) { cambia(QUIETO); di(G_FELIZ); pausa = 2; } break;
      case PASEO:
        o.mx = -lado; if (te < dura) { if (s.frente > .3f) av = g.velPaseo * (.75f + .25f * energia); gi = lado * .9f; } else cambia(QUIETO); break;
      case JUGANDO:              // retrocede un poquito, se ríe y vuelve
        o.mx = s.cara ? s.caraX : 0; o.my = s.cara ? s.caraY * .7f : 0;
        if (asoma) {
          float va = (s.giro - g0) * lado;                                            // grados que se ha girado
          if (!fase) { if (va < 60 && te < 2.5f) { gi = lado * 1.4f; o.mx = lado; } else { fase = true; te = 0; di(G_RISA); } }
          else if (te > .8f) { if (va > 8 && te < 3.5f) { gi = -lado * 1.4f; o.mx = -lado; } else { cambia(DELANTE); di(G_FELIZ); } }
        } else if (!fase) { meta += md; if (meta > .02f && vengo > .02f && te < 2.5f) av = -.12f; else { fase = true; te = 0; di(G_RISA); } }
        else if (te > 1.3f) { cambia(YENDO); di(G_FELIZ); haceQue = 0; }
        break;
      case BAILANDO: {           // se balancea al ritmo y da una vuelta
        float fin = pasos * tempo; int k = (int)(te / tempo + .5f);
        if (te < fin) { float d = k & 1 ? 1 : -1; gi = d * 1.5f; o.mx = -d * .8f; if (k != kAntes) { kAntes = k; if (pasos > 4 && k % 2 == 0) di(k & 2 ? G_FELIZ : G_RISA); } if (te + dt >= fin) g0 = s.giro; }
        else if (vuelta && fabsf(s.giro - g0) < 345 && te < fin + 6) { gi = lado * 1.6f; o.mx = -lado; }
        else { cambia(QUIETO); di(G_RISA); pausa = 2; }
        break; }
      case ESTATUA:              // si ella se mueve, él se mueve; si se para, se queda quieto
        // Solo distingue movimiento con las ruedas paradas, así que contesta por turnos
        if (te > 25 || energia < .15f || calma > 7) { cambia(QUIETO); di(G_FELIZ); pausa = 2; break; }
        calma += dt;
        if (pasito > 0) { calma = 0; gi = lado * 1.3f; o.mx = -lado * .8f; if ((pasito -= dt) <= 0) lado = -lado; }
        else if (quieto > .9f) { if (s.mueve) { pasito = .6f; if (!movido) di(G_RISA); movido = true; } else if (movido) { movido = false; di(G_SORPRESA); } }
        break;
      case APARTANDO:            // ha visto un escalón: se retira y da media vuelta
        if (te < .7f && !fase) av = atras ? .10f : -.10f;
        else { if (!fase) { fase = 1; te = 0; g0 = s.giro; }
          if (fabsf(s.giro - g0) < 110 && te < 3) gi = lado * 1.3f; else { cambia(QUIETO); pausa = 2; } }
        break;
      default: break;
    }
    if ((floja || noche) && estado != APARTANDO) { av = gi = 0; if (estado != QUIETO && estado != DORMIDO) cambia(QUIETO); }
    if (moviendo > g.juegoMax && estado != APARTANDO) { av = gi = 0; if (estado != QUIETO && estado != DELANTE) cambia(QUIETO); }

    // 3. Frenos que mandan sobre todo lo anterior
    bool hD = s.suelo[DEL_DER] > HUECO || s.suelo[DEL_IZQ] > HUECO, hA = s.suelo[ATR_DER] > HUECO || s.suelo[ATR_IZQ] > HUECO;
    bool corta = false;
    if (hD || hA) {
      if (hD && hA) { av = gi = 0; corta = true; motivo = "sin salida"; if (t > tAviso) { di(G_PENA); tAviso = t + 4; } }
      else {
        if (estado != APARTANDO || atras != hA) {
          lado = s.suelo[hA ? ATR_DER : DEL_DER] > s.suelo[hA ? ATR_IZQ : DEL_IZQ] ? 1 : -1; if (hA) lado = -lado;
          cambia(APARTANDO); atras = hA; fase = 0; vengo = 0; di(G_SORPRESA); motivo = "escalon";
        }
        te = 0; fase = 0; gi = 0; av = hA ? .10f : -.10f;           // mientras vea el hueco, solo se aleja
        if ((av > 0) != (pide > 0) && fabsf(pide) > .01f) corta = true;
      }
    }
    if (av > 0 && s.frente < TOPE) { av = 0; if (estado == PASEO || estado == YENDO) cambia(QUIETO); if (pide > 0) corta = true; }
    // Las ruedas están separadas 13,9 cm
    float qI = fmaxf(-VEL_TOPE, fminf(VEL_TOPE, av - gi * .0695f)), qD = fmaxf(-VEL_TOPE, fminf(VEL_TOPE, av + gi * .0695f));
    if (corta) vI = vD = 0; else { vI = rampa(vI, qI, dt); vD = rampa(vD, qD, dt); }
    o.vI = vI; o.vD = vD; o.suelta = false; o.gesto = gesto;
    return o;
  }

 private:
  float t = 0, te = 0, vI = 0, vD = 0, espera = 0, pausa = 3, proxima = 25, tPaseo = 12, compania = 0, oscuro = 0, moviendo = 0;
  float aire = 0, tAtasco = 0, tEmp = 0, tMimo = -9, g0 = 0, lado = 1, dura = 1;
  float vengo = 0, giroV = 0, quieto = 0, ref = 9, tPilla = 0, meta = 0, despierto = 0, tSusto = 0;
  float caraSeg = 0, tapada = 0, xAntes = 0, tCucu = 0, porSaludar = 0, tIdea = 12, movSeg = 0, tEstatua = 40, pasito = 0, calma = 0, tempo = .5f, tCosq = -9, tCaricia = 0, tAviso = 0;
  int cosquillas = 0, ultCosq = -1, pasos = 8, kAntes = -1; uint8_t cucus = 0; bool cansado = false, antesCansado = false, habiaMimo = false, habiaCaricia = false, vuelta = false, movido = false;
  float cuando[3] = {0, 0, 0}; int que[3] = {0, 0, 0};             // gestos que vienen después
  void luego(float s, int q) { for (int i = 0; i < 3; i++) if (cuando[i] <= 0) { cuando[i] = s; que[i] = q; return; } }
  void calla() { for (float& c : cuando) c = 0; }
  void baila(float ritmo, int n, bool gira) { cambia(BAILANDO); tempo = ritmo; pasos = n; vuelta = gira; kAntes = -1; lado = azar(-1, 1) > 0 ? 1 : -1; }
  float haceQue = 200, ladoVisto = -1, sentido = -1, lejos = 0;
  bool asoma = false, atras = false, fase = false, floja = false; int gesto = -1; uint32_t rnd = 88172645;
  bool libre() const { return estado == SUELTO; }
  void cambia(Estado e) { estado = e; te = 0; }
  void di(int q) { gesto = q; }
  void suelta(float seg, const char* por, int q) { if (!libre() || motivo != por) di(q); motivo = por; estado = SUELTO; espera = fmaxf(espera > 0 ? espera : 0, seg); vI = vD = 0; tAtasco = 0; }
  float azar(float a, float b) { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return a + (b - a) * (rnd >> 8) / 16777216.f; }
  static float rampa(float v, float q, float dt) {
    float m = (fabsf(q) < fabsf(v) || q * v < 0 ? FRENADA : ARRANQUE) * dt; return q > v ? fminf(q, v + m) : fmaxf(q, v - m);
  }
};
}  // namespace cuerpo
