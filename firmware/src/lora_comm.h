#pragma once
#include "lora_msg.h"
#include <stdbool.h>
#include <stdint.h>

/* ─────────────────────────────────────────────────────────────────────────
 * Capa de protocolo sobre el driver LoRa de bajo nivel.
 * Serializa/deserializa lora_msg_t y aplica cifrado AES-128-CTR transparente.
 *
 * Versión REDUCIDA (demostración pública): se han eliminado los enganches a
 * BLE/LED/alertas hápticas del firmware completo; el núcleo del protocolo
 * (IDs, TX/RX, cifrado, último par detectado) se mantiene intacto.
 * ───────────────────────────────────────────────────────────────────────── */

/* Inicializar: calcula el device_id y pone el radio en RX continuo. */
void     lora_comm_init(void);

/* Latido periódico: re-arma RX cada 10 s — llamar en cada loop. */
void     lora_comm_tick(void);

/* Enviar un mensaje (bloqueante ~100-500 ms, luego vuelve a RX). */
bool     lora_comm_send(const lora_msg_t *msg);

/* Recoger un mensaje recibido (no bloqueante).
 * Devuelve true si hay paquete nuevo; rssi_out y snr_out pueden ser NULL. */
bool     lora_comm_receive(lora_msg_t *msg_out,
                           int16_t   *rssi_out,
                           float     *snr_out);

/* ID único de este dispositivo (derivado del MAC de la flash). */
uint32_t lora_comm_device_id(void);

/* Cambia el Spreading Factor en caliente (7–12) y reinicia RX. */
bool     lora_comm_set_sf(uint8_t sf);
uint8_t  lora_comm_get_sf(void);

/* Contadores globales de paquetes TX/RX exitosos desde el arranque. */
uint32_t lora_comm_get_tx_count(void);
uint32_t lora_comm_get_rx_count(void);

/* Último par LoRa detectado (BEACON/ACK/STATUS). Devuelve false si nunca se
 * vio ninguno. Cualquier puntero puede ser NULL. */
bool lora_comm_last_peer(uint32_t *id_out, uint32_t *age_ms_out,
                         int16_t *rssi_out, int32_t *lat_i_out,
                         int32_t *lon_i_out);

/* Etiqueta corta de un nodo a partir de su sender_id ("Nxx" con el byte bajo
 * en hex). Escribe en buf (mín. 6 bytes) y lo devuelve. */
const char *lora_node_label(uint32_t sender_id, char *buf);
