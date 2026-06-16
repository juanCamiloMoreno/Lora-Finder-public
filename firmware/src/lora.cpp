#include "lora.h"
#include "pins.h"
#include "system_config.h"

#include <RadioLib.h>
#include <SPI.h>
#include <Arduino.h>
#include <string.h>

/* ── SPI y RadioLib ─────────────────────────────────────────────────────────
 * El SX1262 está en el bus FSPI del ESP32-S3. RadioLib necesita el SPIClass
 * explícito cuando los pines no son los por defecto.
 * Module(cs, irq/DIO1, rst, busy, spi)
 * ─────────────────────────────────────────────────────────────────────────── */
static SPIClass _spi(FSPI);
static SX1262   _radio = new Module(LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY, _spi);

static bool          _ready      = false;
static bool          _in_rx      = false;
static uint8_t       _current_sf = LORA_SF;
static volatile bool _pkt_flag   = false;   /* lo activa la ISR de DIO1 */

/* ISR de "paquete recibido": solo marca el flag; la lectura real ocurre en
 * lora_receive(), llamado desde el loop (no en contexto de interrupción). */
static void IRAM_ATTR _on_rx(void) { _pkt_flag = true; }

/* ── GC1109 FEM (PA externo 28 dBm) de la Heltec V4 ─────────────────────────
 * VFEM = alimentación (HIGH = on); CSD = enable (HIGH = activo);
 * CPS = modo TX (HIGH antes de transmitir, LOW en reposo — es strapping pin).
 * ─────────────────────────────────────────────────────────────────────────── */
static void _fem_init(void)
{
    pinMode(FEM_VFEM, OUTPUT); digitalWrite(FEM_VFEM, HIGH);
    pinMode(FEM_CSD,  OUTPUT); digitalWrite(FEM_CSD,  HIGH);
    pinMode(FEM_CPS,  OUTPUT); digitalWrite(FEM_CPS,  LOW);
}
static void _fem_tx_enable(void)  { digitalWrite(FEM_CPS, HIGH); }
static void _fem_tx_disable(void) { digitalWrite(FEM_CPS, LOW);  }

bool lora_init(void)
{
    _fem_init();
    _spi.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);

    /* begin(freq_MHz, bw_kHz, sf, cr, syncWord, power_dBm, preamble) */
    int state = _radio.begin(
        LORA_FREQUENCY / 1e6f,
        LORA_BANDWIDTH / 1e3f,
        LORA_SF,
        5,                                  /* Coding Rate 4/5 */
        RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
        LORA_TX_POWER,
        8                                   /* longitud de preámbulo */
    );
    if (state != RADIOLIB_ERR_NONE) {
        Serial.printf("[lora] init error: %d\n", state);
        _ready = false;
        return false;
    }

    /* TCXO 1.8 V por DIO3 — imprescindible en la Heltec V4 para RX estable. */
    _radio.setTCXO(1.8f);
    /* DIO2 como switch de antena RF (requerido en la Heltec V4). */
    _radio.setDio2AsRfSwitch(true);

    _ready = true;
    Serial.printf("[lora] OK  %.3f MHz  BW=%.0f kHz  SF%d  %d dBm\n",
                  LORA_FREQUENCY / 1e6f, LORA_BANDWIDTH / 1e3f,
                  LORA_SF, LORA_TX_POWER);
    return true;
}

bool lora_send(const uint8_t *data, size_t len)
{
    if (!_ready || !data || len == 0) return false;

    _in_rx = false;
    _fem_tx_enable();
    int state = _radio.transmit((uint8_t *)data, len);
    _fem_tx_disable();

    if (state != RADIOLIB_ERR_NONE) {
        Serial.printf("[lora] TX error: %d\n", state);
        return false;
    }
    return true;
}

bool lora_start_rx(void)
{
    if (!_ready) return false;
    _radio.setPacketReceivedAction(_on_rx);
    int state = _radio.startReceive();
    if (state != RADIOLIB_ERR_NONE) {
        Serial.printf("[lora] RX start error: %d\n", state);
        return false;
    }
    _pkt_flag = false;
    _in_rx    = true;
    return true;
}

int lora_receive(uint8_t *buf, size_t max_len,
                 int16_t *rssi_out, float *snr_out)
{
    if (!_ready || !_in_rx || !buf) return -1;
    if (!_pkt_flag) return 0;            /* no llegó nada todavía */
    _pkt_flag = false;

    size_t len = _radio.getPacketLength();
    if (len == 0 || len > max_len) {
        _radio.startReceive();
        return 0;
    }

    int state = _radio.readData(buf, len);
    if (rssi_out) *rssi_out = (int16_t)_radio.getRSSI();
    if (snr_out)  *snr_out  = _radio.getSNR();

    _radio.startReceive();              /* re-armar RX para el siguiente */
    if (state != RADIOLIB_ERR_NONE) return 0;
    return (int)len;
}

bool lora_is_ready(void) { return _ready; }

bool lora_set_sf(uint8_t sf)
{
    if (!_ready || sf < 7 || sf > 12) return false;
    if (_radio.setSpreadingFactor(sf) != RADIOLIB_ERR_NONE) return false;
    _current_sf = sf;
    Serial.printf("[lora] SF cambiado a SF%d\n", sf);
    return lora_start_rx();
}

uint8_t lora_get_sf(void) { return _current_sf; }
