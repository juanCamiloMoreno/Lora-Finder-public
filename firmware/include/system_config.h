#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

/* ─────────────────────────────────────────────────────────────────────────
 * Configuración del sistema — versión REDUCIDA (demostración pública)
 * Solo parámetros del núcleo: radio LoRa, navegación, cifrado y temporización
 * del protocolo P2P. Se omiten parámetros de display, IMU, e-paper, etc.
 * ───────────────────────────────────────────────────────────────────────── */

/* ── Rol del nodo en la demo ──────────────────────────────────────────────
 * El firmware completo asigna el rol en tiempo de ejecución (quien pulsa
 * [SELECT] es Buscador; quien recibe SEARCH_START es Objetivo). Para que la
 * demo sea reproducible con dos placas sin interacción, el rol se fija aquí
 * en compilación. Compilar una placa con NODE_ROLE_SEARCHER y otra con
 * NODE_ROLE_TARGET (ver platformio.ini, entornos `searcher` y `target`).
 * ─────────────────────────────────────────────────────────────────────────*/
#ifndef NODE_ROLE_SEARCHER
#ifndef NODE_ROLE_TARGET
#define NODE_ROLE_SEARCHER   1   /* por defecto, compilar como Buscador */
#endif
#endif

/* ── Debug Log ─────────────────────────────────────────────────────────── */
#define DEBUG_LOG           1   /* 1 → imprime [TX]/[RX] por Serial 115200 */

/* ── LoRa (SX1262) ────────────────────────────────────────────────────────
 * Banda ISM 915 MHz (Región 2 — Américas/Colombia). Cambiar a 868E6 (Europa)
 * o 433E6 según regulación local. */
#define LORA_FREQUENCY      915E6
#define LORA_BANDWIDTH      125E3
#define LORA_SF             7       /* Spreading Factor 7-12 (7 = más rápido) */
#define LORA_TX_POWER       22      /* dBm — máximo del SX1262 */

/* ── Cifrado LoRa (AES-128-CTR, acelerador hardware del ESP32-S3) ─────────
 * Cifra los 17 bytes del paquete justo antes de transmitir y los descifra
 * tras recibir, de forma transparente para las capas superiores.
 * Poner a 0 para depurar / capturar tramas en claro con un equipo propio.
 * La clave y el nonce se definen en lora_comm.cpp.
 * ───────────────────────────────────────────────────────────────────────── */
#define LORA_CIPHER_ENABLED  1

/* ── Protocolo P2P — temporización (ms) ──────────────────────────────────── */
#define SEARCH_RETRY_MS      3000    /* entre reintentos de SEARCH_START      */
#define SEARCH_MAX_RETRIES   5       /* intentos antes de declarar timeout    */
#define STATUS_INTERVAL_MS   2000    /* entre STATUS/BEACON periódicos        */
#define SIGNAL_LOST_MS       15000   /* sin paquete LoRa → señal perdida      */

/* ── Umbrales de "reunión" (objetivo encontrado) ─────────────────────────── */
#define REUNITE_DIST_M       20.0f   /* metros para considerar reunión        */
#define REUNITE_RSSI_DBM     (-60)   /* dBm (cuando no hay GPS)                */

#endif /* SYSTEM_CONFIG_H */
