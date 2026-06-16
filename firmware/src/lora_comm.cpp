#include "lora_comm.h"
#include "lora.h"
#include "system_config.h"

#include <Arduino.h>
#include <string.h>
#include <stdio.h>
#include "mbedtls/aes.h"

static uint32_t _device_id = 0;
static uint32_t _tx_count  = 0;
static uint32_t _rx_count  = 0;

/* Último par detectado vía LoRa (alimentado por lora_comm_receive() para los
 * tipos que llevan posición: BEACON principalmente). */
static uint32_t _last_peer_id    = 0;
static uint32_t _last_peer_ms    = 0;
static int16_t  _last_peer_rssi  = 0;
static int32_t  _last_peer_lat_i = 0;
static int32_t  _last_peer_lon_i = 0;

/* ── Cifrado AES-128-CTR (acelerador hardware del ESP32-S3 vía mbedTLS) ───
 * Misma operación para cifrar y descifrar (CTR es simétrico, in-place).
 * Actúa sobre el buffer raw de 17 bytes antes de TX y después de RX.
 * ───────────────────────────────────────────────────────────────────────── */
#if LORA_CIPHER_ENABLED

/* ════════════════════════════════════════════════════════════════════════
 *  CLAVE Y NONCE DE EJEMPLO — VALORES REDACTADOS PARA LA PUBLICACIÓN
 *  ----------------------------------------------------------------------
 *  Estos NO son los valores usados en el despliegue de la tesis. Antes de
 *  usar el sistema en campo, sustituir por una clave de 128 bits generada
 *  de forma segura y mantenerla fuera del control de versiones.
 * ════════════════════════════════════════════════════════════════════════ */
static const uint8_t _AES_KEY[16] = {
    0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
    0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
};

/* Nonce fijo (16 bytes) — identifica esta aplicación en el espectro. */
static const uint8_t _AES_NONCE[16] = {
    0x4C, 0x6F, 0x52, 0x61, 0x46, 0x69, 0x6E, 0x64,  /* "LoRaFind" */
    0x65, 0x72, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00   /* "er"       */
};

static void _cipher(uint8_t *buf, size_t len)
{
    mbedtls_aes_context ctx;
    mbedtls_aes_init(&ctx);
    mbedtls_aes_setkey_enc(&ctx, _AES_KEY, 128);

    uint8_t nc[16];           /* nonce+counter — se consume durante el cifrado */
    uint8_t stream_block[16];
    size_t  nc_off = 0;
    memcpy(nc, _AES_NONCE, 16);

    mbedtls_aes_crypt_ctr(&ctx, len, &nc_off, nc, stream_block, buf, buf);
    mbedtls_aes_free(&ctx);
}
#endif

void lora_comm_init(void)
{
    uint64_t mac = ESP.getEfuseMac();
    _device_id = (uint32_t)(mac & 0xFFFFFFFFULL) ^
                 (uint32_t)((mac >> 32) & 0xFFFF);
    lora_start_rx();
}

void lora_comm_tick(void)
{
    /* SF12 tiene ToA ~1.5 s; re-armar RX cada 10 s evita reiniciar la
     * recepción en mitad de un paquete y perderlo junto con su RSSI. */
    static uint32_t _last_hb = 0;
    if (millis() - _last_hb >= 10000) {
        _last_hb = millis();
        lora_start_rx();
    }
}

uint32_t lora_comm_device_id(void) { return _device_id; }

bool    lora_comm_set_sf(uint8_t sf) { return lora_set_sf(sf); }
uint8_t lora_comm_get_sf(void)       { return lora_get_sf();   }

uint32_t lora_comm_get_tx_count(void) { return _tx_count; }
uint32_t lora_comm_get_rx_count(void) { return _rx_count; }

bool lora_comm_send(const lora_msg_t *msg)
{
    uint8_t buf[sizeof(lora_msg_t)];
    memcpy(buf, msg, sizeof(lora_msg_t));

#if LORA_CIPHER_ENABLED
    _cipher(buf, sizeof(buf));
#endif
    bool ok = lora_send(buf, sizeof(lora_msg_t));
    if (ok) {
        _tx_count++;
#if DEBUG_LOG
        Serial.printf("[TX] t=%lu | SF=%d | type=0x%02X\n",
                      (unsigned long)millis(), lora_get_sf(), msg->msg_type);
#endif
    }
    lora_start_rx();
    return ok;
}

bool lora_comm_receive(lora_msg_t *msg_out, int16_t *rssi_out, float *snr_out)
{
    uint8_t buf[sizeof(lora_msg_t)];
    int16_t rssi = 0;
    float   snr  = 0.0f;

    int n = lora_receive(buf, sizeof(buf), &rssi, &snr);
    if (n != (int)sizeof(lora_msg_t)) return false;

#if LORA_CIPHER_ENABLED
    _cipher(buf, sizeof(buf));
#endif
    memcpy(msg_out, buf, sizeof(lora_msg_t));

    if (rssi_out) *rssi_out = rssi;
    if (snr_out)  *snr_out  = snr;

    _rx_count++;
#if DEBUG_LOG
    Serial.printf("[RX] t=%lu | SF=%d | RSSI=%d | SNR=%.1f | type=0x%02X\n",
                  (unsigned long)millis(), lora_get_sf(),
                  (int)rssi, snr, msg_out->msg_type);
#endif

    /* Cachear el último par con posición útil (para navegación). */
    uint8_t t = msg_out->msg_type;
    if (t == (uint8_t)MSG_BEACON || t == (uint8_t)MSG_ACK || t == (uint8_t)MSG_STATUS) {
        _last_peer_id    = msg_out->sender_id;
        _last_peer_ms    = millis();
        _last_peer_rssi  = rssi;
        _last_peer_lat_i = msg_out->lat_i;
        _last_peer_lon_i = msg_out->lon_i;
    }
    return true;
}

bool lora_comm_last_peer(uint32_t *id_out, uint32_t *age_ms_out,
                         int16_t *rssi_out, int32_t *lat_i_out,
                         int32_t *lon_i_out)
{
    if (_last_peer_ms == 0) return false;
    if (id_out)     *id_out     = _last_peer_id;
    if (age_ms_out) *age_ms_out = millis() - _last_peer_ms;
    if (rssi_out)   *rssi_out   = _last_peer_rssi;
    if (lat_i_out)  *lat_i_out  = _last_peer_lat_i;
    if (lon_i_out)  *lon_i_out  = _last_peer_lon_i;
    return true;
}

const char *lora_node_label(uint32_t sender_id, char *buf)
{
    snprintf(buf, 6, "N%02X", (unsigned)(sender_id & 0xFFu));
    return buf;
}
