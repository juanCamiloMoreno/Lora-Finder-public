# Firmware — Demo del núcleo P2P

Versión reducida del firmware de **LoRa Finder** centrada en el núcleo de
comunicación punto a punto y el cálculo de navegación. Pensada para
demostrar y explicar el sistema; **no** es el firmware completo de campo.

## Qué incluye

| Archivo | Función |
|---------|---------|
| `src/lora_msg.h` | Protocolo: trama empaquetada de 17 bytes + tipos de mensaje del núcleo |
| `src/lora.{h,cpp}` | Driver SX1262 (RadioLib) — versión por sondeo |
| `src/lora_comm.{h,cpp}` | Capa de protocolo: IDs, TX/RX, cifrado AES-128-CTR |
| `src/navigation.{h,cpp}` | Distancia (Haversine) y rumbo entre coordenadas GPS |
| `src/position.{h,cpp}` | Proveedor de posición de demo (sustituye al GPS real) |
| `src/main.cpp` | Lógica de los roles Buscador/Objetivo |
| `include/system_config.h` | Parámetros de radio, cifrado y temporización |
| `include/pins.h` | Pines del radio y del front-end de RF |

## Qué se omitió respecto al firmware completo

Display OLED, brújula IMU (BNO085), alertas hápticas/sonoras, e-paper,
tarjeta SD, USB-MSC, WiFi, BLE / app iOS, máquina de estados extendida y los
modos de medición de campo. El driver de radio aquí usa **sondeo**; el
firmware completo usa una ISR sobre DIO1 + tarea FreeRTOS con cola de paquetes.

## Compilar y cargar

Requiere [PlatformIO](https://platformio.org/). Se necesitan **dos placas**
Heltec WiFi LoRa 32 V4: una se programa como Buscador y la otra como Objetivo.

```bash
# Placa 1 — Buscador
pio run -e searcher -t upload

# Placa 2 — Objetivo
pio run -e target -t upload

# Monitor serie (en cualquiera de las dos)
pio device monitor -b 115200
```

Al energizar ambas, el Buscador emite `SEARCH_START`; el Objetivo responde con
`ACK` y empieza a emitir `BEACON` con su posición. El Buscador imprime la
distancia y el rumbo hacia el Objetivo en cada baliza.

## Notas de seguridad

- La **clave AES** en `lora_comm.cpp` es un valor de ejemplo redactado, no el
  usado en el despliegue real. Genere una clave propia antes de cualquier uso
  en campo y manténgala fuera del control de versiones.
- Verifique la **banda de frecuencia** (`LORA_FREQUENCY` en `system_config.h`)
  según la regulación de su país: 915 MHz (Américas), 868 MHz (Europa).
