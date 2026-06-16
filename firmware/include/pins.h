#ifndef PINS_H
#define PINS_H

/* ─────────────────────────────────────────────────────────────────────────
 * Heltec WiFi LoRa 32 V4 (ESP32-S3 + SX1262)
 *
 * Versión REDUCIDA para la demostración pública: solo se incluyen los pines
 * del radio SX1262 (integrado en la placa) y del front-end de RF. El firmware
 * completo de la tesis define además los pines de OLED, GPS, IMU, batería,
 * botones, SD y e-paper.
 * ───────────────────────────────────────────────────────────────────────── */

/* SX1262 LoRa (integrado en la placa, bus SPI/FSPI) */
#define LORA_SCK     9
#define LORA_MISO    11
#define LORA_MOSI    10
#define LORA_CS      8
#define LORA_RST     12
#define LORA_DIO1    14
#define LORA_BUSY    13

/* GC1109 FEM — amplificador de potencia externo (28 dBm) de la Heltec V4.
 * VFEM = alimentación, CSD = enable, CPS = modo TX (HIGH antes de transmitir). */
#define FEM_VFEM     7
#define FEM_CSD      2
#define FEM_CPS      46

#endif /* PINS_H */
