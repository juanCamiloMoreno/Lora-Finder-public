# Lista de materiales (BOM) — Nodo LoRa Finder

Cada nodo del sistema es idéntico. Se necesitan **dos** para una demostración.

| Componente | Modelo | Interfaz | Función |
|------------|--------|----------|---------|
| MCU + LoRa + OLED | Heltec WiFi LoRa 32 V4 (ESP32-S3 + SX1262) | — | Procesamiento, comunicación, display |
| GPS | u-blox NEO-M8N | UART | Posición geográfica |
| IMU 9-DoF | BNO085 (módulo GY-BNO085) | I²C (Wire1) | Orientación por fusión sensorial |
| Buzzer | Activo 3.3 V | GPIO | Alertas sonoras |
| Motor vibración | Coin 3 V | GPIO + MOSFET | Alertas hápticas |
| Batería | Li-Po 3.7 V 1000 mAh | JST 1.25 mm | Alimentación |

> Para ejecutar **solo la demo de comunicación P2P** de este repositorio basta
> con las dos placas Heltec WiFi LoRa 32 V4 y sus antenas; el GPS, la IMU y los
> actuadores no son necesarios (la posición se simula en `firmware/src/position.cpp`).

## Parámetros de radio

| Parámetro | Valor |
|-----------|-------|
| Frecuencia | 915 MHz (Américas) — configurable a 868 MHz (Europa) |
| Ancho de banda | 125 kHz |
| Spreading Factor | 7 (ajustable 7–12) |
| Potencia TX | 22 dBm (+ FEM externo GC1109) |

Verifique siempre la **regulación de uso del espectro** en su país antes de
transmitir.
