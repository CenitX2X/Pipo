// CABEZA DEL ROBOT, versión 3: el oído y la vista de Pipo.
// Para la Seeed XIAO ESP32S3 Sense. Sustituye a "oido_robot".
// Arduino IDE: placa "XIAO_ESP32S3", Herramientas > PSRAM > "OPI PSRAM". Soporte esp32 versión 3 o posterior.
// No necesita librerías. Ni la voz ni las imágenes se guardan o salen de la placa: no usa WiFi.
//
// Oído, por el monitor serie a 115200:
//   e   el próximo sonido es su nombre (6 veces o más)     o   el próximo es otra palabra (3 o más)
//   b   olvida las voces      x 0.9  más exigente           x 1.1  menos exigente
//   f -20   lo fuerte que tiene que ser un ruido para que se sorprenda (de -40 a -3; más cerca de 0 = más fuerte)
// Vista:
//   v   dibuja con letras lo que ve ahora mismo, para comprobar que está derecha
//   g   gira la imagen un cuarto de vuelta (repite v hasta que se vea del derecho)
//   c   avisa por aquí cada vez que vea una cara (otra vez c para callar)
//   ?   cómo está

#include <ESP_I2S.h>
#include <LittleFS.h>
#include <Preferences.h>
#include "esp_camera.h"
#include "nombre.h"
#include "susto.h"
#include "palmas.h"
#include "vista.h"

const int MIC_CLK = 42, MIC_DATO = 41, LUZ = 21, BOTON = 0;
const int CUERPO_RX = 44, CUERPO_TX = 43;      // D7 y D6, hacia tu ESP32
const float VOLUMEN = 4;                       // el micrófono de la placa suena bajito
const float CAMPO = 60;                        // grados que abarca la cámara a lo ancho

I2SClass mic; Preferences aj; oido::Oido pipo; susto::Susto golpe; palmas::Palmas palmadas; oido::Ejemplo* memoria; bool grabando = false;
const uint32_t FIRMA = 0x5049504F;             // para saber que el archivo es nuestro
vista::Vista ojos; uint8_t* girada = nullptr; volatile int giro = 0; volatile bool dibuja = false, cuenta1 = false, quieto = false; volatile float imagenes = 0;
bool hayVista = false; vista::Visto visto; volatile uint32_t vistoEn = 0; portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;

// ---------------------------------------------------------------- Vista (va en el otro núcleo)
bool arrancaCamara() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0; c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = 15; c.pin_d1 = 17; c.pin_d2 = 18; c.pin_d3 = 16; c.pin_d4 = 14; c.pin_d5 = 12; c.pin_d6 = 11; c.pin_d7 = 48;
  c.pin_xclk = 10; c.pin_pclk = 13; c.pin_vsync = 38; c.pin_href = 47; c.pin_sccb_sda = 40; c.pin_sccb_scl = 39; c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000; c.pixel_format = PIXFORMAT_GRAYSCALE; c.frame_size = FRAMESIZE_QVGA;
  c.fb_count = 2; c.fb_location = CAMERA_FB_IN_PSRAM; c.grab_mode = CAMERA_GRAB_LATEST;
  return esp_camera_init(&c) == ESP_OK;
}
// Pone la imagen del derecho. De lado usa solo el cuadrado del centro
const uint8_t* endereza(const uint8_t* g, int& w, int& h) {
  if (giro == 0) return g;
  if (giro == 2) { for (int i = 0, n = w * h; i < n; i++) girada[i] = g[n - 1 - i]; return girada; }
  int m = (w - h) / 2, n = h;
  for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) girada[y * n + x] = giro == 1 ? g[(n - 1 - x) * w + m + y] : g[x * w + m + n - 1 - y];
  w = n; return girada;
}
void dibujo(const uint8_t* g, int w, int h) {
  const char* T = " .:-=+*#%@"; char l[66]; int nc = 64, nf = 64 * h / w / 2;
  for (int j = 0; j < nf; j++) { for (int i = 0; i < nc; i++) l[i] = T[g[(j * h / nf) * w + i * w / nc] * 10 / 256]; l[nc] = 0; Serial.println(l); }
}
void tareaVista(void*) {
  for (;;) {
    uint32_t t = millis(); camera_fb_t* f = esp_camera_fb_get();
    if (!f) { delay(100); continue; }
    int w = f->width, h = f->height; const uint8_t* g = endereza(f->buf, w, h);
    vista::Visto v = ojos.mira(g, w, h, quieto, CAMPO * w / 320.f);
    if (dibuja) { dibuja = false; dibujo(g, w, h); }
    esp_camera_fb_return(f);
    portENTER_CRITICAL(&candado); visto = v; vistoEn = millis(); portEXIT_CRITICAL(&candado);
    imagenes = imagenes * .8f + .2f * 1000.f / max(1, (int)(millis() - t));
    delay(20);                                                        // deja respirar a la placa y que no se caliente
  }
}
void cuentaVista() {
  static uint32_t ultimo = 0; vista::Visto v; uint32_t en;
  portENTER_CRITICAL(&candado); v = visto; en = vistoEn; portEXIT_CRITICAL(&candado);
  if (en == ultimo) return; ultimo = en;
  if (v.cara) Serial1.printf("<c %.2f %.2f %.2f\n", v.x, v.y, v.metros); 
  if (v.mueve) Serial1.printf("<v %.2f\n", v.mx); else if (!v.cara) Serial1.print("<k\n");
  if (cuenta1 && v.cara) Serial.printf("cara: lado %.2f, altura %.2f, a %.1f m\n", v.x, v.y, v.metros);
}

// ---------------------------------------------------------------- Oído
void guarda() {
  File f = LittleFS.open("/voces.bin", "w"); if (!f) { Serial.println("No he podido guardar."); return; }
  uint32_t cab[2] = {FIRMA, (uint32_t)pipo.nej};
  f.write((const uint8_t*)cab, sizeof(cab)); f.write((const uint8_t*)memoria, sizeof(oido::Ejemplo) * pipo.nej); f.close();
}
void carga() {
  File f = LittleFS.open("/voces.bin", "r"); uint32_t cab[2]; if (!f) return;
  if (f.read((uint8_t*)cab, sizeof(cab)) == sizeof(cab) && cab[0] == FIRMA && cab[1] <= (uint32_t)oido::MAXE) {
    size_t n = sizeof(oido::Ejemplo) * cab[1]; if (f.read((uint8_t*)memoria, n) == n) { pipo.nej = cab[1]; pipo.ajusta(); }
  }
  f.close();
}
void cuenta(int& si, int& no) { si = no = 0; for (int i = 0; i < pipo.nej; i++) (memoria[i].bueno ? si : no)++; }
void escucha1(int bueno) { pipo.aprende(bueno); grabando = true; digitalWrite(LUZ, LOW); Serial.println(bueno ? "Di: Pipo" : "Di otra palabra"); }

void ordenes() {
  static char l[24], m[16]; static uint8_t n = 0, k = 0; static bool antes = true; int si, no;
  bool b = digitalRead(BOTON); if (!b && antes && !grabando) escucha1(1); antes = b;
  while (Serial1.available()) {                                       // el cuerpo dice si está quieto: ">q 1"
    char c = Serial1.read(); if (c != '\n') { if (k < sizeof(m) - 1) m[k++] = c; continue; }
    m[k] = 0; if (k >= 4 && m[0] == '>' && m[1] == 'q') quieto = m[3] == '1'; k = 0;
  }
  while (Serial.available()) {
    char c = Serial.read(); if (c != '\n' && c != '\r') { if (n < sizeof(l) - 1) l[n++] = c; continue; }
    l[n] = 0; if (!n) continue; n = 0; float v;
    if (l[0] == 'e') escucha1(1); else if (l[0] == 'o') escucha1(0);
    else if (l[0] == 'b') { pipo.olvida(); guarda(); Serial.println("Olvidado."); }
    else if (l[0] == 'x' && sscanf(l + 1, "%f", &v) == 1 && v > .5f && v < 1.6f) { pipo.exigencia = v; aj.putFloat("x", v); Serial.printf("Exigencia %.2f\n", v); }
    else if (l[0] == 'f' && sscanf(l + 1, "%f", &v) == 1 && v >= -40 && v <= -3) { golpe.minimo = v; aj.putFloat("f", v); Serial.printf("Ruido fuerte: desde %.0f dB\n", v); }
    else if (l[0] == 'v') { if (hayVista) dibuja = true; else Serial.println("No encuentro la camara."); }
    else if (l[0] == 'g') { giro = (giro + 1) % 4; aj.putInt("giro", giro); Serial.printf("Giro %d. Escribe v para verlo.\n", (int)giro); }
    else if (l[0] == 'c') cuenta1 = !cuenta1;
    else if (l[0] == '?') { cuenta(si, no); Serial.printf("Voces: %d de Pipo y %d de otras palabras. Exigencia %.2f. Volumen %.0f dB, fondo %.0f dB. Ruido mas fuerte desde la ultima vez %.0f dB (se sorprende desde %.0f)\nCamara: %s, giro %d, %.1f imagenes por segundo\n", si, no, pipo.exigencia, pipo.nivel, pipo.ruido, golpe.maximo, golpe.minimo, hayVista ? "bien" : "NO RESPONDE", (int)giro, (float)imagenes); golpe.maximo = -90; }
  }
}

void setup() {
  Serial.begin(115200); Serial1.begin(115200, SERIAL_8N1, CUERPO_RX, CUERPO_TX);
  pinMode(LUZ, OUTPUT); digitalWrite(LUZ, HIGH); pinMode(BOTON, INPUT_PULLUP);
  aj.begin("oido", false); pipo.exigencia = aj.getFloat("x", 1.0f); golpe.minimo = aj.getFloat("f", -20); giro = aj.getInt("giro", 0) & 3;
  // La vista usa la memoria rápida; las voces y las imágenes, la grande
  uint16_t* suma = (uint16_t*)malloc((vista::Vista::MAXW + 1) * (vista::Vista::MAXH + 1) * 2);
  if (!suma) suma = (uint16_t*)ps_malloc((vista::Vista::MAXW + 1) * (vista::Vista::MAXH + 1) * 2);
  girada = (uint8_t*)ps_malloc(320 * 240);
  memoria = (oido::Ejemplo*)ps_malloc(sizeof(oido::Ejemplo) * oido::MAXE);
  while (!memoria || !suma || !girada) { Serial.println("Falta memoria: activa Herramientas > PSRAM > OPI PSRAM."); delay(3000); }
  pipo.empieza(memoria);
  if (LittleFS.begin(true)) carga();
  mic.setPinsPdmRx(MIC_CLK, MIC_DATO);
  while (!mic.begin(I2S_MODE_PDM_RX, oido::HZ, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) { Serial.println("No encuentro el microfono."); delay(3000); }
  ojos.minVotos = 4; ojos.empieza(suma);
  hayVista = arrancaCamara();
  if (hayVista) xTaskCreatePinnedToCore(tareaVista, "vista", 12288, nullptr, 1, nullptr, 0);
  else Serial.println("No encuentro la camara: seguire solo con el oido.");
  Serial.println("Cabeza de Pipo v3. Escribe ? para ver como estoy.");
}

void loop() {
  static int16_t s[256]; static uint32_t ultimo = 0; int si, no;
  ordenes(); if (hayVista) cuentaVista();
  int n = mic.readBytes((char*)s, sizeof(s)) / 2;
  for (int i = 0; i < n; i++) s[i] = constrain((int)(s[i] * VOLUMEN), -32000, 32000);
  if (golpe.oye(s, n) && quieto && !grabando) { Serial1.print("<r\n"); Serial.printf("ruido fuerte (%.0f dB)\n", golpe.nivel); }   // andando, sus motores hacen ruido
  float ritmo = palmadas.oye(s, n);
  if (ritmo > 0 && quieto && !grabando) { Serial1.printf("<p %.2f\n", ritmo); Serial.printf("tres palmadas, cada %.2f s\n", ritmo); }
  oido::Oyo r = pipo.oye(s, n);
  if (r == oido::APRENDIDO || r == oido::MUY_CORTO) {
    grabando = false; digitalWrite(LUZ, HIGH);
    if (r == oido::APRENDIDO) { guarda(); cuenta(si, no); Serial.printf("Aprendido. Llevo %d de Pipo y %d de otras palabras.\n", si, no); }
    else Serial.println("No lo he oido bien. Repite la orden y dilo otra vez.");
  } else if (r == oido::NOMBRE && millis() - ultimo > 1500) {
    ultimo = millis(); Serial1.print("<n\n"); Serial.printf("PIPO!  (parecido %.1f, limite %.1f, otra palabra %.1f)\n", pipo.dNombre, pipo.limite, pipo.dOtra);
  } else if (r == oido::OTRA) Serial.printf("otra cosa (parecido %.1f, limite %.1f)\n", pipo.dNombre, pipo.limite);
}
