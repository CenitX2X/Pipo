// OJOS DEL ROBOT, versión 5: obedece al cuerpo por un cable y hace ruiditos por el altavoz
// Para la pantalla ESP32-2432S028R (la de 2,8" con uno o dos USB).
// No hace falta instalar ninguna librería: solo el soporte de ESP32 en Arduino IDE.
// Placa: "ESP32 Dev Module".
//
// Cómo probarlo:
//  - Toca la pantalla: te mira. Deja el dedo puesto: se ríe.
//  - Tapa el sensor de luz unos segundos: bosteza y se duerme. Destápalo: se despierta.
//  - Botón BOOT, pulsación corta: enseña el siguiente gesto.
//  - Botón BOOT 3 segundos: cambia los colores, por si salen invertidos.
//  - Botón BOOT 6 segundos: gira la cara media vuelta.
// Los dos últimos ajustes se guardan aunque lo desenchufes.
//
// Por el monitor serie (115200) también obedece:
//  g 2        pone el gesto número 2       m 0.5 -0.3   mira a la derecha y arriba
//  s          quita o pone los ruiditos
//  a          vuelve a vivir solo          ?            dice cómo está
//  l 150      cambia cuánta oscuridad hace falta para que se duerma

#include <SPI.h>
#include <Preferences.h>
#include <esp_random.h>
#include "cara.h"

// ---- Conexiones de la placa (ya vienen hechas, no hay que cablear nada) ----
const int TFT_CS = 15, TFT_DC = 2, TFT_SCLK = 14, TFT_MOSI = 13, TFT_MISO = 12, TFT_LUZ = 21;
const int TOQUE_IRQ = 36, TOQUE_MOSI = 32, TOQUE_MISO = 39, TOQUE_CLK = 25, TOQUE_CS = 33;
const int SENSOR_LUZ = 34, BOTON = 0;
const int LEDS[3] = {4, 16, 17}, ALTAVOZ = 26;

SPIClass bus(HSPI);
Preferences ajustes;
cara::Cara robot;
cara::Entradas entradas;

const int FRANJA = 16;                        // se pinta de 16 en 16 líneas para gastar poca memoria
uint16_t trozo[cara::ANCHO * FRANJA];
bool invertida = false, volteada = false;
int umbralLuz = 150;                          // sube este número si se duerme con luz
float luzClara = 4095;                        // lectura del sensor con la habitación iluminada
int luzCruda = 0;

// ---------------------------------------------------------------- Pantalla
void orden(uint8_t c, const uint8_t* datos = nullptr, int n = 0) {
  digitalWrite(TFT_DC, LOW); bus.write(c); digitalWrite(TFT_DC, HIGH);
  if (n) bus.writeBytes(datos, n);
}
#define ORDEN(c, ...) do { const uint8_t d_[] = {__VA_ARGS__}; orden(c, d_, sizeof(d_)); } while (0)

void orientaPantalla() {
  bus.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0)); digitalWrite(TFT_CS, LOW);
  ORDEN(0x36, (uint8_t)(volteada ? 0xE8 : 0x28));
  orden(invertida ? 0x21 : 0x20);
  digitalWrite(TFT_CS, HIGH); bus.endTransaction();
}

void ventana(int x0, int y0, int x1, int y1) {   // x1 e y1 incluidos
  ORDEN(0x2A, (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1);
  ORDEN(0x2B, (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1);
  orden(0x2C);
}

void pintaZona(int x0, int y0, int x1, int y1) {
  bus.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0)); digitalWrite(TFT_CS, LOW);
  ventana(x0, y0, x1 - 1, y1 - 1);
  for (int y = y0; y < y1; y += FRANJA) {
    int alto = min(FRANJA, y1 - y);
    robot.pinta(trozo, x0, y, x1 - x0, alto);
    bus.writePixels(trozo, (x1 - x0) * alto * 2);
  }
  digitalWrite(TFT_CS, HIGH); bus.endTransaction();
}

void arrancaPantalla() {
  pinMode(TFT_CS, OUTPUT); digitalWrite(TFT_CS, HIGH); pinMode(TFT_DC, OUTPUT);
  bus.begin(TFT_SCLK, TFT_MISO, TFT_MOSI, -1);
  bus.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0)); digitalWrite(TFT_CS, LOW);
  orden(0x01); digitalWrite(TFT_CS, HIGH); delay(150); digitalWrite(TFT_CS, LOW);
  ORDEN(0xCF, 0x00, 0xC1, 0x30); ORDEN(0xED, 0x64, 0x03, 0x12, 0x81); ORDEN(0xE8, 0x85, 0x00, 0x78);
  ORDEN(0xCB, 0x39, 0x2C, 0x00, 0x34, 0x02); ORDEN(0xF7, 0x20); ORDEN(0xEA, 0x00, 0x00);
  ORDEN(0xC0, 0x10); ORDEN(0xC1, 0x00); ORDEN(0xC5, 0x30, 0x30); ORDEN(0xC7, 0xB7);
  ORDEN(0x3A, 0x55); ORDEN(0xB1, 0x00, 0x1A); ORDEN(0xB6, 0x08, 0x82, 0x27); ORDEN(0xF2, 0x00); ORDEN(0x26, 0x01);
  ORDEN(0xE0, 0x0F, 0x2A, 0x28, 0x08, 0x0E, 0x08, 0x54, 0xA9, 0x43, 0x0A, 0x0F, 0x00, 0x00, 0x00, 0x00);
  ORDEN(0xE1, 0x00, 0x15, 0x17, 0x07, 0x11, 0x06, 0x2B, 0x56, 0x3C, 0x05, 0x10, 0x0F, 0x3F, 0x3F, 0x0F);
  orden(0x11); digitalWrite(TFT_CS, HIGH); delay(130); digitalWrite(TFT_CS, LOW);
  orden(0x29);
  digitalWrite(TFT_CS, HIGH); bus.endTransaction();
  orientaPantalla();
}

// ---------------------------------------------------------------- Dedo en la pantalla
uint16_t toqueLee(uint8_t que) {
  uint16_t v = 0;
  for (int i = 7; i >= 0; i--) { digitalWrite(TOQUE_MOSI, (que >> i) & 1); digitalWrite(TOQUE_CLK, HIGH); delayMicroseconds(1); digitalWrite(TOQUE_CLK, LOW); delayMicroseconds(1); }
  for (int i = 0; i < 16; i++) { digitalWrite(TOQUE_CLK, HIGH); delayMicroseconds(1); digitalWrite(TOQUE_CLK, LOW); v = v << 1 | digitalRead(TOQUE_MISO); delayMicroseconds(1); }
  return (v >> 3) & 0xFFF;
}

void leeToque() {
  static uint8_t seguidas = 0;
  if (digitalRead(TOQUE_IRQ)) { seguidas = 0; entradas.toque = false; return; }
  if (seguidas < 2) { seguidas++; return; }         // dos lecturas seguidas, para no hacer caso al ruido
  digitalWrite(TOQUE_CS, LOW);
  toqueLee(0x91); uint16_t x = toqueLee(0xD1), y = toqueLee(0x91); toqueLee(0xD0); toqueLee(0x90);
  digitalWrite(TOQUE_CS, HIGH);
  if (x < 60 || x > 4040) return;
  float s = volteada ? -1 : 1;
  entradas.toque = true;
  entradas.tx = s * constrain((x - 1950) / 1750.f, -1.f, 1.f);
  entradas.ty = s * constrain((y - 2020) / 1780.f, -1.f, 1.f);
}

// ---------------------------------------------------------------- Luz de la habitación
void leeLuz(float dt) {
  static float suave = -1;
  luzCruda = analogRead(SENSOR_LUZ);                 // sube cuando hay menos luz
  suave = suave < 0 ? luzCruda : suave + (luzCruda - suave) * min(1.f, dt * 4);
  if (suave < luzClara) luzClara = suave;            // aprende cómo es "con luz"
  else if (!robot.duerme()) luzClara += (suave - luzClara) * dt * 0.004f;   // y se adapta muy despacio
  entradas.luz = 1 - constrain((suave - luzClara) / umbralLuz, 0.f, 1.f) * 0.9f;
}

// ---------------------------------------------------------------- Ruiditos (cortos y suaves)
bool sonido = true, nuevoGesto = false;
struct Nota { uint16_t tono, ms; };                    // tono 0 = silencio
const Nota R_FELIZ[] = {{660, 70}, {880, 110}, {0, 0}}, R_RISA[] = {{880, 55}, {0, 35}, {990, 55}, {0, 35}, {880, 55}, {0, 35}, {1100, 90}, {0, 0}},
           R_SORPRESA[] = {{700, 50}, {1050, 130}, {0, 0}}, R_CURIOSA[] = {{520, 90}, {780, 120}, {0, 0}}, R_PENA[] = {{520, 150}, {390, 230}, {0, 0}},
           R_BOSTEZO[] = {{600, 160}, {500, 160}, {400, 260}, {0, 0}};
void suena(float dt) {
  static int antes = -1; static const Nota* n = nullptr; static float queda = 0;
  if (robot.gesto != antes || nuevoGesto) {
    antes = robot.gesto; nuevoGesto = false; const Nota* r = nullptr;
    switch (antes) { case cara::FELIZ: r = R_FELIZ; break; case cara::RISA: case cara::CARCAJADA: r = R_RISA; break; case cara::SORPRESA: r = R_SORPRESA; break;
                     case cara::CURIOSA: r = R_CURIOSA; break; case cara::PENA: r = R_PENA; break; case cara::BOSTEZO: r = R_BOSTEZO; break; default: break; }
    if (r && sonido) { n = r; queda = 0; }
  }
  if (!n || (queda -= dt) > 0) return;
  if (!n->ms) { noTone(ALTAVOZ); n = nullptr; return; }
  if (n->tono) tone(ALTAVOZ, n->tono); else noTone(ALTAVOZ);
  queda = n->ms / 1000.f; n++;
}

// ---------------------------------------------------------------- Botón BOOT
void leeBoton(float dt) {
  static float t = 0; static uint8_t hecho = 0;
  if (digitalRead(BOTON) == LOW) {
    t += dt;
    if (t > 3 && hecho == 0) { hecho = 1; invertida = !invertida; }
    else if (t > 6 && hecho == 1) { hecho = 2; invertida = !invertida; volteada = !volteada; }
    else return;
    ajustes.putBool("inv", invertida); ajustes.putBool("giro", volteada);
    orientaPantalla(); pintaZona(0, 0, cara::ANCHO, cara::ALTO);
  } else {
    if (t > 0.04f && !hecho) robot.pon((cara::Gesto)((robot.gesto + 1) % cara::N_GESTOS), 4);
    t = 0; hecho = 0;
  }
}

// ---------------------------------------------------------------- Órdenes por el cable
void obedece(char* s) {
  float a = 0, b = 0;
  if (s[0] == 'g' && sscanf(s + 1, "%f", &a) == 1 && a >= 0 && a < cara::N_GESTOS) { robot.automatico = false; robot.pon((cara::Gesto)(int)a); }
  else if (s[0] == 'm' && sscanf(s + 1, "%f %f", &a, &b) == 2) robot.mira(a, b, 3);
  else if (s[0] == 'l' && sscanf(s + 1, "%f", &a) == 1 && a >= 20) { umbralLuz = (int)a; ajustes.putInt("luz", umbralLuz); }
  else if (s[0] == 's') { sonido = !sonido; ajustes.putBool("son", sonido); }
  else if (s[0] == 'a') { robot.automatico = true; robot.pon(cara::NEUTRA, 0.1f); }
  else if (s[0] != '?') return;
  Serial.printf("gesto %d, solo %d, luz %.2f (sensor %d, con luz %.0f, umbral %d), dedo %d\n",
                robot.gesto, robot.automatico, entradas.luz, luzCruda, luzClara, umbralLuz, entradas.toque);
}

// El cuerpo (la otra placa) habla por IO35 y escucha por IO22. Sus líneas empiezan por '>'
uint32_t oyoCuerpo = 0;
void leeCuerpo() {
  static char linea[40]; static uint8_t n = 0; static uint32_t t = 0; static bool tocaba = false;
  static bool dedo = false; static uint32_t tDedo = 0; if (entradas.toque && !tocaba) { dedo = true; tDedo = millis(); }
  tocaba = entradas.toque;
  while (Serial2.available()) {
    char c = Serial2.read(); float a = 0, b = 0;
    if (c != '\n' && c != '\r') { if (n < sizeof(linea) - 1) linea[n++] = c; continue; }
    linea[n] = 0; n = 0;
    if (linea[0] != '>') continue;
    if (linea[1] == 'g' && sscanf(linea + 2, "%f %f", &a, &b) >= 1 && a >= 0 && a < cara::N_GESTOS) {
      oyoCuerpo = millis(); robot.automatico = false;
      static int ultimo = -1, cuenta = -1; if ((int)a != ultimo || (int)b != cuenta) { ultimo = (int)a; cuenta = (int)b; nuevoGesto = true; robot.pon((cara::Gesto)ultimo, ultimo == cara::DORMIDA ? 0 : 3); }
      else if (ultimo == cara::DORMIDA && !robot.duerme()) robot.pon(cara::DORMIDA);
    } else if (linea[1] == 'm' && sscanf(linea + 2, "%f %f", &a, &b) == 2) robot.mira(a, b, 1.5f);
  }
  if (oyoCuerpo && millis() - oyoCuerpo > 4000) { oyoCuerpo = 0; robot.automatico = true; robot.pon(cara::NEUTRA, 0.1f); }   // sin cuerpo, vive sola
  if (millis() - t > 200) { t = millis(); Serial2.printf("<l %.2f\n", entradas.luz); if (dedo) Serial2.print("<t\n"); dedo = false; if (entradas.toque && millis() - tDedo > 800) Serial2.print("<a\n"); }   // <t toque, <a caricia
}

void leeCable() {
  static char linea[40]; static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { linea[n] = 0; if (n) obedece(linea); n = 0; }
    else if (n < sizeof(linea) - 1) linea[n++] = c;
  }
}

// ----------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 35, 22);
  for (int p : LEDS) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }     // apaga la luz de colores
  pinMode(TFT_LUZ, OUTPUT); digitalWrite(TFT_LUZ, LOW);                 // pantalla a oscuras hasta tener la cara
  pinMode(BOTON, INPUT_PULLUP);
  pinMode(TOQUE_IRQ, INPUT); pinMode(TOQUE_MISO, INPUT);
  pinMode(TOQUE_MOSI, OUTPUT); pinMode(TOQUE_CLK, OUTPUT); digitalWrite(TOQUE_CLK, LOW);
  pinMode(TOQUE_CS, OUTPUT); digitalWrite(TOQUE_CS, HIGH);
  ajustes.begin("cara", false);
  invertida = ajustes.getBool("inv", false); volteada = ajustes.getBool("giro", false); umbralLuz = ajustes.getInt("luz", 150); sonido = ajustes.getBool("son", true);
  pinMode(ALTAVOZ, OUTPUT); digitalWrite(ALTAVOZ, LOW);
  robot.semilla(esp_random());
  arrancaPantalla();
  robot.paso(0.01f, entradas);
  pintaZona(0, 0, cara::ANCHO, cara::ALTO);
  robot.pon(cara::FELIZ, 2);                                            // saluda al encenderse
  Serial.println("Ojos del robot v5. Escribe ? para ver como estoy.");
}

void loop() {
  static uint32_t antes = micros(), cuenta = 0, desde = millis();
  static float brillo = 0;
  uint32_t ahora = micros(); float dt = (ahora - antes) / 1e6f; antes = ahora;
  leeToque(); leeLuz(dt); leeBoton(dt); leeCable(); leeCuerpo();
  robot.paso(dt, entradas); suena(dt);
  int x0, y0, x1, y1; robot.zona(x0, y0, x1, y1);
  pintaZona(x0, y0, x1, y1);
  // La pantalla baja el brillo a oscuras y casi se apaga al dormirse
  float quiero = robot.duerme() ? 28 : 90 + 165 * entradas.luz;
  brillo += (quiero - brillo) * min(1.f, dt * 2.5f);
  analogWrite(TFT_LUZ, (int)brillo);
  cuenta++;
  if (millis() - desde > 10000) { Serial.printf("%.0f imagenes por segundo\n", cuenta * 1000.f / (millis() - desde)); cuenta = 0; desde = millis(); }
}
