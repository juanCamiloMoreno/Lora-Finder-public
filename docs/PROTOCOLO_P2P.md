# Protocolo de Comunicación P2P — LoRa Finder (núcleo)

Resumen del protocolo tal como se implementa en esta versión reducida. La
especificación completa (versión 1.0) forma parte de la documentación de la
tesis.

## 1. Topología

- Comunicación **punto a punto** entre exactamente **2 nodos**.
- Sin gateway ni infraestructura: enlace LoRa directo.
- Banda ISM **915 MHz** (Región 2 — Américas). Configurable a 868 MHz (Europa).
- Ambos nodos ejecutan el mismo binario; el rol (Buscador / Objetivo) se
  decide dinámicamente.

## 2. Identificación de nodos

Cada nodo deriva un `sender_id` de 32 bits a partir del MAC de fábrica del
ESP32-S3 (`ESP.getEfuseMac()`), combinando los 6 bytes en 4. La función
`lora_node_label()` produce una etiqueta corta y estable (`"Nxx"`).

## 3. Tipos de mensaje (núcleo)

| Tipo | Código | Origen → Destino | Descripción |
|------|--------|------------------|-------------|
| `MSG_SEARCH_START` | `0x01` | Buscador → broadcast | Inicia la búsqueda |
| `MSG_ACK` | `0x02` | Objetivo → Buscador | Acepta la búsqueda (lleva posición) |
| `MSG_STATUS` | `0x03` | Buscador → Objetivo | Posición + rumbo del Buscador |
| `MSG_BEACON` | `0x04` | Objetivo → Buscador | Posición + rumbo del Objetivo |
| `MSG_SOS_ALERT` | `0x05` | Objetivo → Buscador | Emergencia |
| `MSG_SOS_CANCEL` | `0x06` | Objetivo → Buscador | Cancela SOS |
| `MSG_REUNITE_CONFIRM` | `0x07` | cualquiera | Confirmación de reunión |

> El firmware completo añade tipos auxiliares para chat de texto, mapa de
> búsqueda y campañas de medición de campo con barrido de Spreading Factor.

## 4. Estructura de la trama (17 bytes)

Trama empaquetada (`__attribute__((packed))`), idéntica para todos los tipos:

```c
typedef struct __attribute__((packed)) {
    uint8_t  msg_type;     // tipo de mensaje
    uint32_t sender_id;    // ID del emisor (4 bytes)
    int32_t  lat_i;        // latitud  × 1e6  (0 si sin GPS)
    int32_t  lon_i;        // longitud × 1e6  (0 si sin GPS)
    int16_t  heading_x10;  // rumbo × 10 (0–3599)
    uint8_t  bat_pct;      // % batería 0-100
    int8_t   rssi_last;    // último RSSI recibido (dBm)
} lora_msg_t;              // = 17 bytes
```

Las coordenadas viajan como enteros (grados × 1 000 000) para evitar coma
flotante en el aire y minimizar el **Time-on-Air**.

## 5. Cifrado

Los 17 bytes se cifran con **AES-128 en modo CTR** justo antes de transmitir y
se descifran tras recibir, de forma transparente para las capas superiores. En
el ESP32-S3, mbedTLS usa el acelerador AES por hardware. CTR es simétrico, por
lo que la misma rutina cifra y descifra. Puede desactivarse con
`LORA_CIPHER_ENABLED 0` para capturar tramas en claro durante depuración.

> La clave publicada en este repositorio es un **valor de ejemplo redactado**.

## 6. Secuencia típica

1. El Buscador emite `MSG_SEARCH_START` en broadcast y lo reintenta cada
   `SEARCH_RETRY_MS` hasta `SEARCH_MAX_RETRIES`.
2. El Objetivo recibe `SEARCH_START`, activa su posición y responde `MSG_ACK`
   (con sus coordenadas).
3. Establecido el enlace, el Buscador envía `MSG_STATUS` y el Objetivo emite
   `MSG_BEACON` cada `STATUS_INTERVAL_MS`.
4. En cada `BEACON`, el Buscador calcula distancia (Haversine) y rumbo hacia el
   Objetivo. Si la distancia ≤ `REUNITE_DIST_M`, declara reunión.

## 7. Configuración LoRa por defecto

| Parámetro | Valor | Constante |
|-----------|-------|-----------|
| Frecuencia | 915 MHz | `LORA_FREQUENCY` |
| Ancho de banda | 125 kHz | `LORA_BANDWIDTH` |
| Spreading Factor | 7 (7–12) | `LORA_SF` |
| Potencia TX | 22 dBm | `LORA_TX_POWER` |
| Coding Rate | 4/5 | (fijo en el driver) |
