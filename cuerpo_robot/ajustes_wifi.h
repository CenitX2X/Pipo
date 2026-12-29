// Modo de ajustes: Pipo crea su propia WiFi para calibrarlo, cambiarle el carácter desde el móvil
// y cargarle programas nuevos sin abrirlo. Solo se enciende si tú lo pides, y con los motores sin corriente.
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include "logica.h"

namespace ajustes {
WebServer web(80); bool abierto = false; uint32_t desde = 0; bool fallo = false;
const char* (*calibra)() = nullptr; String (*estado)() = nullptr;      // los pone el programa principal

struct Mando { const char *id, *texto; float cuerpo::Gustos::*dato; float min, max, paso; };
const Mando MANDOS[] = {
  {"v", "Velocidad cuando va hacia ella (m/s)", &cuerpo::Gustos::velocidad, .08f, .24f, .01f},
  {"p", "Velocidad de paseo (m/s)", &cuerpo::Gustos::velPaseo, .05f, .18f, .01f},
  {"d", "A qué distancia se para (m)", &cuerpo::Gustos::distancia, .25f, .8f, .05f},
  {"a", "La busca por su cuenta: como poco cada (s)", &cuerpo::Gustos::cadaMin, 15, 300, 5},
  {"b", "y como mucho cada (s)", &cuerpo::Gustos::cadaMax, 20, 600, 10},
  {"j", "Segundos seguidos moviéndose", &cuerpo::Gustos::juegoMax, 5, 40, 1},
  {"z", "Ganas de pilla-pilla (0 nunca, 1 siempre)", &cuerpo::Gustos::pilla, 0, 1, .1f},
  {"r", "Segundos de descanso", &cuerpo::Gustos::descanso, 3, 30, 1},
};
inline float limpia(const Mando& m, float v) { return v >= m.min && v <= m.max ? v : NAN; }

inline void carga(Preferences& aj, cuerpo::Gustos& g) {
  for (const Mando& m : MANDOS) { float v = limpia(m, aj.getFloat(m.id, NAN)); if (!isnan(v)) g.*m.dato = v; }
  g.persigue = aj.getBool("sigue", true); if (g.cadaMax < g.cadaMin) g.cadaMax = g.cadaMin;
}

inline String clave(Preferences& aj) {                    // una clave al azar para cada robot
  String c = aj.getString("clave", "");
  if (c.length() < 8) { c = ""; for (int i = 0; i < 8; i++) c += (char)('0' + esp_random() % 10); aj.putString("clave", c); }
  return c;
}

inline void pagina(const cuerpo::Gustos& g, const char* aviso) {
  String h = F("<!DOCTYPE html><html lang=es><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Pipo</title><style>body{font:18px sans-serif;background:#fbf0dc;color:#3a1710;max-width:520px;margin:auto;padding:16px}label{display:block;margin:14px 0}input[type=range]{width:100%;height:36px}button{font:700 18px sans-serif;min-height:48px;padding:0 22px;border:0;border-radius:24px;background:#0e1630;color:#fff}hr{margin:28px 0}</style><h1>Pipo</h1><p><b>");
  h += aviso; h += "</b></p><p>"; if (estado) h += estado();
  h += F("</p><form method=post action=/calibra><p>Para calibrarlo: ponlo en el suelo, liso y derecho, pulsa el botón y no lo toques en 4 segundos.</p><button>Calibrar</button></form><hr><form method=post action=/guarda>");
  for (const Mando& m : MANDOS) {
    h += "<label>"; h += m.texto; h += ": <output>"; h += String(g.*m.dato, m.paso < 1 ? 2 : 0); h += "</output><input type=range name="; h += m.id;
    h += " min=" + String(m.min, 2) + " max=" + String(m.max, 2) + " step=" + String(m.paso, 2) + " value=" + String(g.*m.dato, 2) + " oninput='previousElementSibling.value=value'></label>";
  }
  h += "<label><input type=checkbox name=sigue "; h += g.persigue ? "checked" : ""; h += F("> Si se aleja, va detrás</label><button>Guardar</button></form><hr><form method=post action=/programa enctype='multipart/form-data'><p>Programa nuevo del cuerpo (.bin)</p><input type=file name=f accept=.bin required> <button>Cargar</button></form><hr><p>Para salir, apágalo y enciéndelo.</p>");
  web.send(200, "text/html", h);
}

inline void abre(Preferences& aj, cuerpo::Gustos& g) {
  static cuerpo::Gustos* G; static Preferences* A; G = &g; A = &aj; String c = clave(aj);
  WiFi.mode(WIFI_AP); WiFi.softAP("Pipo", c.c_str(), 1, 0, 1);         // un solo móvil a la vez
  web.on("/", HTTP_GET, [] { pagina(*G, "Cambia lo que quieras y pulsa Guardar."); });
  web.on("/guarda", HTTP_POST, [] {
    for (const Mando& m : MANDOS) if (web.hasArg(m.id)) { float v = limpia(m, web.arg(m.id).toFloat()); if (!isnan(v)) { (*G).*m.dato = v; A->putFloat(m.id, v); } }
    G->persigue = web.hasArg("sigue"); A->putBool("sigue", G->persigue); if (G->cadaMax < G->cadaMin) G->cadaMax = G->cadaMin;
    pagina(*G, "Guardado.");
  });
  web.on("/calibra", HTTP_POST, [] { delay(2500); pagina(*G, calibra ? calibra() : "No puedo."); });
  web.on("/programa", HTTP_POST, [] {
    bool bien = !fallo && !Update.hasError(); web.send(200, "text/html", bien ? "<meta charset=utf-8><h1>Cargado. Pipo se reinicia.</h1>" : "<meta charset=utf-8><h1>No ha podido ser. Sigue con el programa de antes.</h1>");
    if (bien) { delay(800); ESP.restart(); }
  }, [] {
    HTTPUpload& u = web.upload();
    if (u.status == UPLOAD_FILE_START) { fallo = !Update.begin(UPDATE_SIZE_UNKNOWN); }
    else if (u.status == UPLOAD_FILE_WRITE) { if (!fallo && Update.write(u.buf, u.currentSize) != u.currentSize) fallo = true; }
    else if (u.status == UPLOAD_FILE_END) { if (!fallo && !Update.end(true)) fallo = true; }
    else if (u.status == UPLOAD_FILE_ABORTED) { Update.abort(); fallo = true; }
  });
  web.begin(); abierto = true; desde = millis();
  Serial.printf("Ajustes abiertos. WiFi: Pipo, clave: %s, pagina: http://192.168.4.1\n", c.c_str());
}
inline void atiende() { web.handleClient(); if (millis() - desde > 600000) ESP.restart(); }   // se cierra solo a los 10 minutos
}  // namespace ajustes
