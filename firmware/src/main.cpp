/* ─────────────────────────────────────────────────────────────────────────
 * LoRa Finder — DEMO del núcleo de comunicación P2P
 *
 * Versión reducida con fines de demostración para el Trabajo de Grado.
 * Muestra el ciclo esencial del sistema entre dos placas Heltec WiFi LoRa 32 V4:
 *
 *   BUSCADOR (Seeker)            OBJETIVO (Target)
 *   ──────────────────          ──────────────────
 *   SEARCH_START  ───────────▶  (recibe, responde)
 *                 ◀───────────  ACK
 *   STATUS (posición) ───────▶
 *                 ◀───────────  BEACON (posición)
 *   → calcula distancia y rumbo (Haversine) hacia el Objetivo
 *
 * Toda la salida se imprime por el monitor serie (115200 baud). El firmware
 * completo añade OLED, brújula IMU, alertas hápticas, e-paper, BLE/app iOS y
 * modos de medición de campo; aquí se omiten para centrar la atención en el
 * protocolo y el cálculo de navegación.
 * ───────────────────────────────────────────────────────────────────────── */
#include <Arduino.h>
#include "system_config.h"
#include "lora_comm.h"
#include "lora_msg.h"
#include "navigation.h"
#include "position.h"

/* Construye un lora_msg_t con la posición actual de este nodo. */
static lora_msg_t make_msg(uint8_t type)
{
    lora_msg_t m = {};
    m.msg_type  = type;
    m.sender_id = lora_comm_device_id();

    float lat, lon;
    if (position_get(&lat, &lon)) {
        m.lat_i = (int32_t)(lat * 1e6f);
        m.lon_i = (int32_t)(lon * 1e6f);
    }
    m.bat_pct = 100;   /* en la demo no se lee batería */
    return m;
}

/* Imprime distancia y rumbo desde nuestra posición hacia la del par. */
static void report_navigation(int32_t peer_lat_i, int32_t peer_lon_i, int16_t rssi)
{
    float my_lat, my_lon;
    if (!position_get(&my_lat, &my_lon)) {
        Serial.println("[nav] sin posición propia todavía");
        return;
    }
    float peer_lat = peer_lat_i / 1e6f;
    float peer_lon = peer_lon_i / 1e6f;

    float dist    = nav_distance_m(my_lat, my_lon, peer_lat, peer_lon);
    float bearing = nav_bearing_deg(my_lat, my_lon, peer_lat, peer_lon);

    Serial.printf("[nav] Objetivo a %.0f m  rumbo %.0f° (%s)  RSSI %d dBm\n",
                  dist, bearing, nav_cardinal(bearing), (int)rssi);

    if (dist <= REUNITE_DIST_M) {
        Serial.println("[nav] *** REUNIÓN: objetivo encontrado ***");
    }
}

/* ════════════════════════════════════════════════════════════════════════
 *  ROL BUSCADOR (Seeker)
 * ════════════════════════════════════════════════════════════════════════*/
#if defined(NODE_ROLE_SEARCHER)

static bool     _linked       = false;   /* ¿el Objetivo respondió ACK?     */
static uint32_t _last_tx_ms   = 0;
static uint8_t  _retries      = 0;

static void run_searcher(void)
{
    uint32_t now = millis();

    if (!_linked) {
        /* Fase ACTIVATING: reenviar SEARCH_START hasta recibir ACK. */
        if (now - _last_tx_ms >= SEARCH_RETRY_MS) {
            _last_tx_ms = now;
            lora_msg_t m = make_msg(MSG_SEARCH_START);
            lora_comm_send(&m);
            Serial.printf("[seeker] SEARCH_START enviado (intento %u/%u)\n",
                          ++_retries, SEARCH_MAX_RETRIES);
            if (_retries >= SEARCH_MAX_RETRIES)
                Serial.println("[seeker] sin respuesta — el Objetivo no está en rango");
        }
    } else {
        /* Fase SEARCHING: enviar STATUS periódico con nuestra posición. */
        if (now - _last_tx_ms >= STATUS_INTERVAL_MS) {
            _last_tx_ms = now;
            lora_msg_t m = make_msg(MSG_STATUS);
            lora_comm_send(&m);
        }
    }

    /* Recepción */
    lora_msg_t rx; int16_t rssi; float snr;
    if (lora_comm_receive(&rx, &rssi, &snr)) {
        if (rx.msg_type == MSG_ACK && !_linked) {
            _linked = true;
            Serial.println("[seeker] ACK recibido — enlace establecido");
            report_navigation(rx.lat_i, rx.lon_i, rssi);
        } else if (rx.msg_type == MSG_BEACON) {
            report_navigation(rx.lat_i, rx.lon_i, rssi);
        } else if (rx.msg_type == MSG_SOS_ALERT) {
            Serial.println("[seeker] !!! SOS recibido del Objetivo !!!");
            report_navigation(rx.lat_i, rx.lon_i, rssi);
        }
    }
}

/* ════════════════════════════════════════════════════════════════════════
 *  ROL OBJETIVO (Target)
 * ════════════════════════════════════════════════════════════════════════*/
#else  /* NODE_ROLE_TARGET */

static bool     _searching  = false;   /* ¿nos están buscando?              */
static uint32_t _last_tx_ms = 0;

static void run_target(void)
{
    uint32_t now = millis();

    /* Recepción */
    lora_msg_t rx; int16_t rssi; float snr;
    if (lora_comm_receive(&rx, &rssi, &snr)) {
        if (rx.msg_type == MSG_SEARCH_START) {
            if (!_searching) {
                _searching = true;
                Serial.println("[target] SEARCH_START recibido — activando posición");
            }
            /* Confirmar inmediatamente con ACK (incluye nuestra posición). */
            lora_msg_t ack = make_msg(MSG_ACK);
            lora_comm_send(&ack);
            Serial.println("[target] ACK enviado");
        } else if (rx.msg_type == MSG_STATUS) {
            Serial.printf("[target] STATUS del Buscador  RSSI %d dBm\n", (int)rssi);
        }
    }

    /* Mientras nos buscan: emitir BEACON periódico con nuestra posición. */
    if (_searching && now - _last_tx_ms >= STATUS_INTERVAL_MS) {
        _last_tx_ms = now;
        lora_msg_t b = make_msg(MSG_BEACON);
        lora_comm_send(&b);
    }
}
#endif

/* ════════════════════════════════════════════════════════════════════════
 *  Arduino setup() / loop()
 * ════════════════════════════════════════════════════════════════════════*/
void setup()
{
    Serial.begin(115200);
    for (uint32_t t = millis(); !Serial && (millis() - t) < 1000; ) delay(10);

#if defined(NODE_ROLE_SEARCHER)
    Serial.println("\n=== LoRa Finder DEMO — rol BUSCADOR (Seeker) ===");
#else
    Serial.println("\n=== LoRa Finder DEMO — rol OBJETIVO (Target) ===");
#endif

    if (!lora_init()) {
        Serial.println("[main] ERROR: lora_init falló — revise el radio");
    }
    lora_comm_init();

    char label[6];
    Serial.printf("[main] device_id=0x%08lX  etiqueta=%s\n",
                  (unsigned long)lora_comm_device_id(),
                  lora_node_label(lora_comm_device_id(), label));
}

void loop()
{
    lora_comm_tick();   /* re-arma RX periódicamente */

#if defined(NODE_ROLE_SEARCHER)
    run_searcher();
#else
    run_target();
#endif

    delay(20);
}
