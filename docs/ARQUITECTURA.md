# Arquitectura del firmware (versión reducida)

Esta demo conserva las tres capas del núcleo de comunicación del firmware
completo, eliminando los periféricos y la lógica de aplicación que no son
necesarios para explicar el protocolo P2P.

## Capas

```
┌───────────────────────────────────────────────────────────┐
│  main.cpp        Lógica de rol (Buscador / Objetivo)        │  Aplicación
│                  + report_navigation()                      │
├───────────────────────────────────────────────────────────┤
│  lora_comm.cpp   Capa de protocolo                          │  Protocolo
│                  device_id · TX/RX · cifrado AES · last_peer│
├───────────────────────────────────────────────────────────┤
│  lora.cpp        Driver SX1262 (RadioLib)                   │  Radio
│                  init · send · receive · set_sf · FEM       │
└───────────────────────────────────────────────────────────┘
        navigation.cpp  ── Haversine: distancia y rumbo (apoyo a la app)
        position.cpp    ── posición (demo; sustituye al GPS NEO-M8N)
```

### Capa de radio — `lora.{h,cpp}`

Envuelve el transceptor **SX1262** mediante RadioLib: inicialización (TCXO,
switch de antena DIO2, front-end GC1109), transmisión bloqueante y recepción.
En esta versión la recepción es por **sondeo**: una ISR sobre DIO1 marca un
flag y `lora_receive()` lee el paquete desde el loop. El firmware completo usa
en cambio una **tarea FreeRTOS dedicada** con cola de paquetes para minimizar
la latencia de RX.

### Capa de protocolo — `lora_comm.{h,cpp}`

Serializa y deserializa `lora_msg_t`, aplica **cifrado AES-128-CTR**
transparente, deriva el `device_id`, lleva contadores de TX/RX y cachea el
último par detectado (para alimentar el cálculo de navegación). Es
independiente del hardware salvo por su dependencia del driver de radio.

### Capa de aplicación — `main.cpp`

Implementa la máquina de estados mínima de cada rol:

- **Buscador:** `ACTIVATING` (reenvía `SEARCH_START` hasta `ACK`) →
  `SEARCHING` (envía `STATUS`, procesa `BEACON`, calcula distancia/rumbo).
- **Objetivo:** espera `SEARCH_START`, responde `ACK` y emite `BEACON`
  periódico con su posición.

La FSM completa de la tesis añade estados de proximidad, pérdida de señal,
batería baja y emergencia (ver [`diagramas/`](diagramas/)).

## Mapa: módulos del firmware completo omitidos aquí

| Módulo | Rol en el firmware completo |
|--------|-----------------------------|
| `drivers/display` | OLED SSD1306 128×64 |
| `drivers/compass` | IMU BNO085 (rumbo por fusión sensorial) |
| `drivers/gps`     | u-blox NEO-M8N (posición real) |
| `drivers/alert`   | Buzzer + motor de vibración |
| `drivers/eink`    | E-paper WeAct 3.7" (dashboard) |
| `drivers/sdcard` · `drivers/usbmsc` | Registro y exportación de datos |
| `drivers/wifi` · `drivers/ble` | Pruebas de campo y app iOS |
| `fsm/*` | Máquina de estados extendida y modos de medición |
| `core/rtos` · `core/led_manager` | Tareas FreeRTOS y LED RGB |
