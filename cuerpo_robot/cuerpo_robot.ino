// CUERPO DEL ROBOT, versión 6: motores, sensores, paradas de seguridad, seguir a la niña, carácter y ajustes por WiFi.
// Para tu ESP32 de 30 pines. Placa en Arduino IDE: "ESP32 Dev Module".
// Librería: "VL53L0X" de Pololu (Gestor de librerías).
//
// Se puede cargar YA, sin motores ni sensores: verá que faltan y no moverá nada.
// Abre el monitor serie a 115200 y escribe:
//   ?   qué está viendo y haciendo          n   como si le llamaran por su nombre
//   d   ensayo sin piezas: finge los sensores y NO mueve los motores (otra vez d para salir)
//   h   guarda "estoy bien puesto en el suelo" (hazlo una vez, con el robot quieto en el suelo)
//   1   prueba la rueda derecha             2   prueba la rueda izquierda (con las ruedas en el aire)
//   En el ensayo:  a  alguien se le acerca    t  le tocan la cara (repite para cosquillas)    r  un ruido fuerte
//                  p  tres palmadas (baila)   c  ella se tapa la cara y sale (cucu)           g  hacía mucho que no la veía
//                  m  estatuas: ella se mueve y se para varias veces
//   w   abre la WiFi de ajustes            k   enseña la clave de esa WiFi
//   x   para los motores hasta que escribas s        s   vuelve a dejarlo suelto
//
// Con el robot cerrado, la WiFi de ajustes se abre encendiéndolo TUMBADO boca arriba y esperando 5 segundos.
// Mientras no esté calibrado, la abre él solo a los 5 segundos de encenderse. Desde esa página se calibra.
//
// No tiene permiso para moverse hasta que lo hayas calibrado (con "h" o desde la página) y todos los sensores respondan.

#include <Wire.h>
#include <VL53L0X.h>
#include <Preferences.h>
#include <esp_random.h>
#include "logica.h"
#include "ajustes_wifi.h"
using namespace cuerpo;

// ---- Conexiones, las mismas que en los pasos de montaje ----
const int SDA_ = 21, SCL_ = 22;
const int XSHUT[5] = {18, 19, 23, 5, 15};      // frente, delante derecha, delante izquierda, atrás derecha, atrás izquierda
const int MOT_D1 = 25, MOT_D2 = 26, MOT_I1 = 27, MOT_I2 = 14, MOT_ON = 13;
const int ENC_DA = 32, ENC_DB = 33, ENC_IA = 36, ENC_IB = 39;
const int CARA_TX = 17, CARA_RX = 16;          // a IO35 y desde IO22 de la pantalla
const int VISTA_RX = 35, VISTA_TX = 4;         // desde D6 y hacia D7 de la cámara
const int PILA = 34;                           // mitad de la pila, por las dos resistencias de 100 k

// ---- Ajustes de tus motores ----
float PULSOS_VUELTA = 7 * 150;                 // imanes del encoder x reducción. Mira la etiqueta: 100 rpm suele ser 1:150
const float RUEDA = 0.072f * 3.14159f;         // lo que avanza en una vuelta, en metros
int signoD = 1, signoI = -1;                   // si una rueda gira al revés, cambia el signo
const int FUERZA_MAX = 200;                    // de 255: no dejar los motores a tope

VL53L0X ojo[5]; bool ojoBien[5]; float leido[5]; uint32_t visto[5];
Preferences aj; Logica L; Sentidos S; Ordenes O;
float nivel[4] = {0, 0, 0, 0}, g0[3] = {0, 0, 1}, acel[3] = {0, 0, 9.8f}, suave[3] = {0, 0, 9.8f};
bool imuBien = false, puesto = false, parado = false, ensayo = false; uint32_t imuVisto = 0, pidioNombre = 0, tLuz = 0; bool oyoRuido = false; float seAcerca = 0; bool oyoMimo = false; float oyoPalmas = 0, finge = -1; char queFinge = 0;
volatile int32_t pasosD = 0, pasosI = 0;
int prueba = 0; uint32_t finPrueba = 0;

void IRAM_ATTR encD() { pasosD += digitalRead(ENC_DB) ? 1 : -1; }
void IRAM_ATTR encI() { pasosI += digitalRead(ENC_IB) ? 1 : -1; }

// ---------------------------------------------------------------- Motores
void motor(int p1, int p2, int f) {
  f = constrain(f, -FUERZA_MAX, FUERZA_MAX);
  analogWrite(p1, f > 0 ? f : 0); analogWrite(p2, f < 0 ? -f : 0);
}
void sueltaMotores() { digitalWrite(MOT_ON, LOW); motor(MOT_D1, MOT_D2, 0); motor(MOT_I1, MOT_I2, 0); }

void mueve(float dt) {
  static float iD = 0, iI = 0;
  if (O.suelta || parado || ensayo) { sueltaMotores(); iD = iI = 0; return; }
  digitalWrite(MOT_ON, HIGH);
  float eD = O.vD - S.vD, eI = O.vI - S.vI;
  if (O.vD == 0 && fabsf(S.vD) < .01f) iD = 0; else iD = constrain(iD + eD * dt * 1800, -160.f, 160.f);
  if (O.vI == 0 && fabsf(S.vI) < .01f) iI = 0; else iI = constrain(iI + eI * dt * 1800, -160.f, 160.f);
  motor(MOT_D1, MOT_D2, signoD * (int)(O.vD * 480 + eD * 260 + iD));
  motor(MOT_I1, MOT_I2, signoI * (int)(O.vI * 480 + eI * 260 + iI));
}

// ---------------------------------------------------------------- Sensores de distancia
void arrancaOjos() {
  for (int p : XSHUT) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  delay(20);
  for (int i = 0; i < 5; i++) {                // se despiertan de uno en uno para darles nombres distintos
    digitalWrite(XSHUT[i], HIGH); delay(10);
    ojo[i].setTimeout(60);
    ojoBien[i] = ojo[i].init();
    if (ojoBien[i]) { ojo[i].setAddress(0x30 + i); ojo[i].setMeasurementTimingBudget(20000); ojo[i].startContinuous(); visto[i] = millis(); }
    else digitalWrite(XSHUT[i], LOW);
  }
}
void leeOjos() {
  S.sensoresBien = imuBien && puesto && millis() - imuVisto < 100;
  for (int i = 0; i < 5; i++) {
    if (ojoBien[i] && (ojo[i].readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 7)) {
      uint16_t mm = ojo[i].readRangeContinuousMillimeters();
      if (!ojo[i].timeoutOccurred()) { leido[i] = mm > 2000 ? 9 : mm / 1000.f; visto[i] = millis(); }
    }
    if (!ojoBien[i] || millis() - visto[i] > 200) S.sensoresBien = false;     // uno que no contesta = no se mueve
    if (i) S.suelo[i - 1] = leido[i] - nivel[i - 1];
  }
  S.frente = leido[0];
}

// ---------------------------------------------------------------- Inclinación y sacudidas
bool imuPon(uint8_t r, uint8_t v) { Wire.beginTransmission(0x68); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
void leeImu(float dt) {
  if (!imuBien) return;
  Wire.beginTransmission(0x68); Wire.write(0x3B);
  if (Wire.endTransmission(false) || Wire.requestFrom(0x68, 14) != 14) return;
  int16_t d[7]; for (int16_t& v : d) { v = Wire.read() << 8; v |= Wire.read(); }
  float q = 0, m = 0, p = 0, gir = 0;
  for (int i = 0; i < 3; i++) {
    acel[i] = d[i] / 16384.f * 9.81f; float e = acel[i] - suave[i]; q += e * e;
    suave[i] += e * min(1.f, dt * 12); m += suave[i] * suave[i]; p += suave[i] * g0[i]; gir += d[4 + i] / 131.f * g0[i];
  }
  S.golpe = sqrtf(q); S.incl = m > 1 ? acosf(constrain(p / sqrtf(m), -1.f, 1.f)) * 57.3f : 90;
  if (fabsf(gir) > .8f) S.giro += gir * dt;
  imuVisto = millis();
}

const char* guardaPuesto() {                           // "estoy bien puesto en el suelo"
  float s[4] = {0, 0, 0, 0}, a[3] = {0, 0, 0}; bool bien = imuBien;
  for (int i = 0; i < 5; i++) bien &= ojoBien[i];
  if (!bien) return "No puedo: algun sensor no responde.";
  sueltaMotores();
  for (int k = 0; k < 50; k++) { delay(20); leeOjos(); leeImu(.02f); for (int i = 0; i < 4; i++) s[i] += leido[i + 1] / 50; for (int i = 0; i < 3; i++) a[i] += acel[i] / 50; }
  float m = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
  for (float v : s) if (v > .12f) bien = false;
  if (!bien || fabsf(m - 9.8f) > 1.2f) return "No me convence: ponlo en el suelo, quieto y derecho, y repite.";
  for (int i = 0; i < 4; i++) nivel[i] = s[i];
  for (int i = 0; i < 3; i++) g0[i] = a[i] / m;
  aj.putBytes("nivel", nivel, sizeof(nivel)); aj.putBytes("g0", g0, sizeof(g0)); aj.putBool("puesto", puesto = true);
  return "Calibrado. Apágalo y enciéndelo para que empiece.";
}
String resumen() {                             // para la página de ajustes: con el robot cerrado no hay otra forma de verlo
  const char* N[] = {"delante", "suelo delante derecha", "suelo delante izquierda", "suelo detrás derecha", "suelo detrás izquierda"};
  String h = puesto ? "Está calibrado." : "Todavía NO está calibrado: no se moverá.";
  h += " Pila: "; h += String(S.pila, 2); h += " V."; if (!imuBien) h += " No responde el sensor de inclinación.";
  for (int i = 0; i < 5; i++) { h += "<br>Sensor "; h += N[i]; if (ojoBien[i]) { h += ": "; h += String(leido[i] * 1000, 0); h += " mm"; } else h += ": NO RESPONDE"; }
  h += "<br>Pantalla: "; h += tLuz ? "bien" : "NO RESPONDE"; h += ". Cámara: "; h += S.ve ? "bien" : "no la veo"; return h;
}

// ---------------------------------------------------------------- Conversación con la pantalla y la cámara
void aLaCara() {
  static uint32_t t = 0; static int gesto = 0, cuenta = 0; static float x = 9, y = 9;
  if (O.gesto >= 0) { gesto = O.gesto; cuenta = (cuenta + 1) % 100; }      // la cuenta distingue un gesto nuevo de un recordatorio
  if (O.gesto >= 0 || millis() - t > 1000) { t = millis(); Serial2.printf(">g %d %d\n", gesto, cuenta); }
  if (fabsf(O.mx - x) + fabsf(O.my - y) > .12f && (O.mx || O.my)) { x = O.mx; y = O.my; Serial2.printf(">m %.2f %.2f\n", x, y); }
}
bool linea(Stream& de, char* buf, uint8_t& n, uint8_t max) {
  while (de.available()) { char c = de.read(); if (c == '\n' || c == '\r') { buf[n] = 0; bool hay = n > 0; n = 0; if (hay) return true; } else if (n < max - 1) buf[n++] = c; }
  return false;
}
void escucha() {
  static char a[32], b[32], c[32]; static uint8_t na = 0, nb = 0, nc = 0; static uint32_t tCara = 0, tCaricia = 0;
  float v = 0, y = 0, m = 9; static uint32_t tVista = 0, tMueve = 0, tQ = 0; static bool q = false;
  bool qq = !O.suelta && (fabsf(O.vI) + fabsf(O.vD) > .01f); if (qq != q || millis() - tQ > 500) { q = qq; tQ = millis(); Serial1.printf(">q %d\n", !q); }
  if (linea(Serial2, a, na, sizeof(a)) && a[0] == '<') {              // de la pantalla
    if (a[1] == 'l' && sscanf(a + 2, "%f", &v) == 1) { S.luz = constrain(v, 0.f, 1.f); tLuz = millis(); }
    if (a[1] == 't') oyoMimo = true;
    if (a[1] == 'a') tCaricia = millis();
  }
  if (linea(Serial1, b, nb, sizeof(b)) && b[0] == '<') {              // de la cabeza: oído y cámara
    if (b[1] == 'n') pidioNombre = millis();
    if (b[1] == 'r') oyoRuido = true;
    if (b[1] == 'p' && sscanf(b + 2, "%f", &v) == 1) oyoPalmas = constrain(v, .2f, 1.f);
    if (b[1] == 'c' && sscanf(b + 2, "%f %f %f", &v, &y, &m) == 3) { S.caraX = constrain(v, -1.f, 1.f); S.caraY = constrain(y, -1.f, 1.f); S.caraM = constrain(m, .1f, 9.f); tCara = millis(); }
    if (b[1] == 'v' && sscanf(b + 2, "%f", &v) == 1) { S.mueveX = constrain(v, -1.f, 1.f); tMueve = millis(); }
    if (b[1] == 'c' || b[1] == 'v' || b[1] == 'k') tVista = millis();
  }
  S.cara = tCara && millis() - tCara < 900; if (!S.cara) S.caraM = 9; S.mueve = tMueve && millis() - tMueve < 1200; S.ve = tVista && millis() - tVista < 3000;
  S.caricia = tCaricia && millis() - tCaricia < 600;
  if (linea(Serial, c, nc, sizeof(c))) switch (c[0]) {
    case 'n': pidioNombre = millis(); break;
    case 'r': oyoRuido = true; break;
    case 't': oyoMimo = true; break;
    case 'p': oyoPalmas = .5f; break;
    case 'c': case 'g': case 'm': if (ensayo) { queFinge = c[0]; finge = 0; if (c[0] == 'g') L.olvida(); if (c[0] == 'c') L.recuerda(); if (c[0] == 'm') L.empiezaEstatuas(); } break;
    case 'a': seAcerca = 2; break;
    case 'h': Serial.println(guardaPuesto()); break;
    case 'w': ajustes::abre(aj, L.g); break;
    case 'k': Serial.printf("WiFi: Pipo, clave: %s\n", ajustes::clave(aj).c_str()); break;
    case 'x': parado = true; sueltaMotores(); Serial.println("Parado."); break;
    case 's': parado = false; Serial.println("Suelto."); break;
    case 'd': ensayo = !ensayo; Serial.println(ensayo ? "Ensayo: escribe n, a, t, r, p, c, g o m y mira la cara. Lo que hace cada una esta en LEEME." : "Fin del ensayo."); break;
    case '1': case '2': if (ensayo) break; prueba = c[0] - '0'; finPrueba = millis() + 1500; pasosD = pasosI = 0; break;
    case '?': {
      static const char* E[] = {"dormido", "quieto", "buscando", "yendo", "delante", "paseo", "apartando", "suelto", "jugando", "bailando", "estatuas"};
      Serial.printf("%s%s, ultima parada: %s | bien puesto: %s | inclinacion %s %.0f grados\n", E[L.estado], parado ? " (parado por ti)" : "", L.motivo, puesto ? "si" : "NO, usa h", imuBien ? "" : "SIN SENSOR", S.incl);
      const char* N[] = {"frente", "del.der", "del.izq", "atr.der", "atr.izq"};
      for (int i = 0; i < 5; i++) Serial.printf("  %s: %s%.0f mm", N[i], ojoBien[i] ? "" : "NO RESPONDE ", leido[i] * 1000);
      Serial.printf("\n  ruedas %.2f y %.2f m/s, luz %.2f, camara %s, cara %s, pila %.2f V\n", S.vI, S.vD, S.luz, S.ve ? "si" : "no", S.cara ? "si" : "no", S.pila); }
  }
}

// ----------------------------------------------------------------
// Si el programa se queda colgado, esta tarea aparte deja los motores sin corriente
volatile uint32_t latido = 0;
void vigila() { if (millis() - latido > 300) digitalWrite(MOT_ON, LOW); }
void vigilante(void*) { for (;;) { vigila(); delay(20); } }

void setup() {
  pinMode(MOT_ON, OUTPUT); digitalWrite(MOT_ON, LOW);                  // lo primero: motores sin corriente
  for (int p : {MOT_D1, MOT_D2, MOT_I1, MOT_I2}) {
    pinMode(p, OUTPUT); digitalWrite(p, LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    analogWrite(p, 0); analogWriteFrequency(p, 20000);                 // 20 kHz: no se oye el pitido
#endif
  }
#if ESP_ARDUINO_VERSION_MAJOR < 3
  analogWriteFrequency(20000);
#endif
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, CARA_RX, CARA_TX);
  Serial1.begin(115200, SERIAL_8N1, VISTA_RX, VISTA_TX);
  pinMode(ENC_DA, INPUT_PULLUP); pinMode(ENC_DB, INPUT_PULLUP); pinMode(ENC_IA, INPUT); pinMode(ENC_IB, INPUT);
  attachInterrupt(digitalPinToInterrupt(ENC_DA), encD, RISING); attachInterrupt(digitalPinToInterrupt(ENC_IA), encI, RISING);
  aj.begin("cuerpo", false);
  puesto = aj.getBool("puesto", false); aj.getBytes("nivel", nivel, sizeof(nivel)); aj.getBytes("g0", g0, sizeof(g0));
  Wire.begin(SDA_, SCL_); Wire.setClock(400000); Wire.setTimeOut(20);
  imuBien = imuPon(0x6B, 0) && imuPon(0x1A, 3);
  arrancaOjos();
  L.semilla(esp_random());
  ajustes::calibra = guardaPuesto; ajustes::estado = resumen; ajustes::carga(aj, L.g); pinMode(PILA, INPUT); ajustes::clave(aj);
  xTaskCreatePinnedToCore(vigilante, "vigilante", 2048, nullptr, 5, nullptr, 0);
  Serial.println("Cuerpo del robot v6. Escribe ? para ver como estoy.");
}

void loop() {
  static uint32_t antes = micros(); static int32_t pD = 0, pI = 0;
  uint32_t ahora = micros(); if (ahora - antes < 20000) return;        // 50 veces por segundo
  float dt = min((ahora - antes) / 1e6f, .1f); antes = ahora; latido = millis();
  noInterrupts(); int32_t d = pasosD, i = pasosI; interrupts();
  float vD = signoD * (d - pD) / PULSOS_VUELTA * RUEDA / dt, vI = signoI * (i - pI) / PULSOS_VUELTA * RUEDA / dt; pD = d; pI = i;
  S.vD += (vD - S.vD) * .5f; S.vI += (vI - S.vI) * .5f;
  leeImu(dt); leeOjos(); escucha();
  { static uint8_t n = 0; if (++n >= 25) { n = 0; float v = analogReadMilliVolts(PILA) * .002f; S.pila = S.pila < 1 ? v : S.pila + (v - S.pila) * .1f; } }
  bool todos = imuBien; for (bool b : ojoBien) todos &= b;
  if (!puesto && todos && !ajustes::abierto && ahora > 5000000u) ajustes::abre(aj, L.g);      // sin calibrar no se mueve: abre los ajustes
  if (ajustes::abierto && !ensayo && !prueba) { sueltaMotores(); ajustes::atiende(); return; }
  { static float tumbado = 0; static bool yaNo = false;                 // encendido tumbado: ajustes
    if (!yaNo) { tumbado = imuBien && puesto && S.incl > 65 ? tumbado + dt : 0; if (tumbado > 5) { ajustes::abre(aj, L.g); return; } if (ahora > 25000000u || (S.incl < 30 && ahora > 8000000u)) yaNo = true; } }
  if (prueba) {                                                         // prueba suave de una rueda, en el aire
    if (millis() > finPrueba) { sueltaMotores(); Serial.printf("Pulsos: derecha %d, izquierda %d. Debe girar hacia delante y contar en positivo: %.0f\n", (int)pasosD, (int)pasosI, (float)(prueba == 1 ? signoD * pasosD : signoI * pasosI)); prueba = 0; pD = pasosD; pI = pasosI; }
    else { digitalWrite(MOT_ON, HIGH); if (prueba == 1) motor(MOT_D1, MOT_D2, signoD * 110); else motor(MOT_I1, MOT_I2, signoI * 110); }
    return;
  }
  if (ensayo) {                                                         // todo en orden y alguien a un metro
    static float f = 9; if (L.estado == BUSCANDO) f = 1; else if (L.estado == YENDO) f -= .2f * dt; else if (L.estado == JUGANDO) f += .12f * dt; else if (L.estado != DELANTE) f = 9;
    if (seAcerca > 0) { seAcerca -= dt; f = .22f; }
    if (finge >= 0) {                                                   // la niña de mentira
      finge += dt; S.ve = true; S.caraX = S.caraY = 0; S.caraM = .7f;
      if (queFinge == 'm') S.mueve = fmodf(finge, 7) < 3.5f; else S.cara = queFinge == 'g' || finge < 1.6f || finge > 3.2f;
      if (finge > (queFinge == 'm' ? 16 : 6)) finge = -1;
    }
    S.giro += (O.vD - O.vI) / .139f * dt * 57.3f;
    S.sensoresBien = true; S.incl = S.golpe = 0; S.frente = f; S.vI = O.vI; S.vD = O.vD; for (float& h : S.suelo) h = 0;
  }
  S.nombre = pidioNombre; pidioNombre = 0; S.ruido = oyoRuido; oyoRuido = false; S.mimo = oyoMimo; oyoMimo = false; S.palmas = oyoPalmas; oyoPalmas = 0;
  O = L.paso(dt, S);
  mueve(dt); aLaCara();
}
