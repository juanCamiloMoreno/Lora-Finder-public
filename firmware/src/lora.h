#ifndef LORA_H
#define LORA_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* ─────────────────────────────────────────────────────────────────────────
 * Driver LoRa — SX1262 vía RadioLib (Heltec WiFi LoRa 32 V4)
 *
 * Versión REDUCIDA (demostración pública): recepción por SONDEO (polling).
 * El firmware completo de la tesis usa una ISR sobre DIO1 + una tarea
 * FreeRTOS dedicada con cola de paquetes para minimizar la latencia de RX;
 * aquí se simplifica a llamadas no bloqueantes desde el loop para que el
 * flujo sea fácil de seguir. La API pública es la misma.
 * ───────────────────────────────────────────────────────────────────────── */

/* Inicializa el radio SX1262 con los parámetros de system_config.h. */
bool lora_init(void);

/* Transmite un paquete. Bloqueante hasta TX done (~100–500 ms). */
bool lora_send(const uint8_t *data, size_t len);

/* Pone el radio en modo recepción continua. */
bool lora_start_rx(void);

/* Recoge un paquete recibido (no bloqueante).
 * Retorna bytes leídos, 0 si no hay paquete, -1 en error.
 * rssi_out y snr_out pueden ser NULL si no interesan. */
int  lora_receive(uint8_t *buf, size_t max_len,
                  int16_t *rssi_out, float *snr_out);

/* true si el radio fue inicializado correctamente */
bool lora_is_ready(void);

/* Cambia el Spreading Factor en caliente y reinicia RX (sf: 7–12) */
bool    lora_set_sf(uint8_t sf);
uint8_t lora_get_sf(void);

#endif /* LORA_H */
