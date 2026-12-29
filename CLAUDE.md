# Pipo

Robot de juguete autónomo de unos 15 cm para una niña pequeña. Dos ruedas, bola loca delante y detrás, cuerpo impreso en 3D. El dueño programa a nivel de aficionado (Arduino): explica en español sencillo y deja los programas listos para Arduino IDE.

## Las tres placas
| Carpeta | Placa | Qué hace |
|---|---|---|
| `ojos_robot` | ESP32-2432S028R (pantalla ILI9341, 320×240) | Dibuja la cara, nota el dedo y la luz |
| `cuerpo_robot` | ESP32 DevKit V1 de 30 pines | Motores, sensores, seguridad y **todo el comportamiento** (`logica.h`) |
| `cabeza_robot` | Seeed XIAO ESP32S3 Sense | Oye su nombre, palmadas y ruidos; ve caras y movimiento |

Los nombres de carpeta y `.ino` tienen que coincidir. Soporte esp32 de Espressif 3.x. Única librería externa: `VL53L0X` de Pololu (cuerpo).
- `ojos_robot` y `cuerpo_robot`: ESP32 Dev Module. El cuerpo, con partición *Minimal SPIFFS (1.9MB APP with OTA)*.
- `cabeza_robot`: XIAO_ESP32S3 con *OPI PSRAM*.

## Cables del cuerpo (no los cambies: coinciden con el diseño 3D y el montaje)
I2C D21/D22 · XSHUT frente D18, delante dcha D19, delante izda D23, detrás dcha D5, detrás izda D15 · DRV8833 D25 D26 D27 D14, EEP D13 · codificadores D32 D33 / D36 D39 · pantalla D17→IO35, D16←IO22 · cabeza D4→D7, D35←D6 · pila D34 (mitad de la tensión). Libres: D2, D12, RX0, TX0.

## Mensajes por cable (115200, una línea cada uno)
- Cuerpo → pantalla: `>g GESTO CUENTA` (la cuenta cambia si el gesto es nuevo; si no, es un recordatorio), `>m x y`
- Pantalla → cuerpo: `<l luz`, `<t` toque, `<a` dedo puesto
- Cabeza → cuerpo: `<n` nombre, `<r` ruido fuerte, `<p segundos` tres palmadas, `<c x y metros` cara, `<v x` movimiento, `<k` cámara viva
- Cuerpo → cabeza: `>q 1` está quieto

Los números de gesto (`cara.h`, `enum Gesto`) y los `G_...` de `logica.h` tienen que ir iguales.

## Reglas que no se tocan sin hablarlo con el dueño
Es un juguete para una niña pequeña, así que la seguridad manda sobre el comportamiento:
- No se mueve sin calibrar (con `h` por USB o desde la página de ajustes; con el robot cerrado no hay USB), si falta un sensor, inclinado, en brazos, a oscuras, con la pila baja ni mientras le tocan la cara.
- Las paradas por escalón, obstáculo, golpe o rueda frenada van antes que cualquier juego.
- Solo retrocede por donde acaba de pasar (`vengo`): detrás no ve obstáculos.
- No subas `VEL_TOPE` ni `FUERZA_MAX`, ni quites `vigilante`: corta los motores si el programa se cuelga.
- Ni la voz ni las imágenes se guardan o salen de la placa. La WiFi solo se abre para ajustes, con clave y los motores sin corriente.
- No pone cara de pena para que la niña le haga caso.

## Probar
`pruebas/probar.sh` compila y pasa todo en el ordenador (necesita g++). Pásalo después de cada cambio: tiene que dar 0 caídas, 0 «motores encendidos cuando no debían» y ningún ERROR. Si añades un comportamiento, añade también su comprobación en `simulador.cpp`.

La lógica va en `.h` sin nada de Arduino, para poder probarla así. Nada se ha probado aún en placas de verdad ni se ha compilado para ESP32: dilo siempre que des algo por bueno.

## Trabajar con el otro chat
El mismo proyecto se sigue también en un chat de Claude, donde están el diseño 3D y el montaje. Los dos trabajan sobre la rama `main`:
- Haz `git pull` antes de empezar.
- Al terminar, pasa las pruebas y sube a `main` con un mensaje corto en español.
- Si cambia lo que ve el dueño (comandos, gestos, comportamiento), actualiza `LEEME.txt`.
