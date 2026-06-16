# LoRa Finder — Demo pública del núcleo P2P

Versión **reducida y pública** del proyecto de Trabajo de Grado **LoRa Finder**,
un sistema de localización punto a punto basado en **LoRa** para entornos de
alta afluencia (conciertos, festivales, eventos masivos) donde la red celular
puede estar saturada o no disponible.

Este repositorio recoge el **núcleo de comunicación LoRa y de navegación** —el
aporte central de la tesis— en una forma compacta y fácil de explicar. El
firmware completo (con todos los periféricos y modos de operación) no se
publica aquí; ver [«Alcance de esta versión»](#alcance-de-esta-versión).

---

## El sistema en una frase

Dos nodos portátiles e idénticos se comunican directamente por LoRa P2P (sin
gateway ni infraestructura). Uno actúa de **Buscador** y el otro de **Objetivo**;
el Buscador calcula la **distancia y el rumbo** hacia el Objetivo a partir de
las posiciones GPS intercambiadas.

| Nodo | Rol | Descripción |
|------|-----|-------------|
| **Buscador** (Seeker) | Localiza | Inicia la búsqueda; muestra dirección, distancia e intensidad de señal hacia el Objetivo |
| **Objetivo** (Target) | Es localizado | Al ser activado, transmite su posición GPS de forma periódica |

Ambos nodos corren el **mismo firmware**; el rol se decide en tiempo de
ejecución (en esta demo se fija en compilación para hacerla reproducible).

---

## Flujo del protocolo

```
   BUSCADOR (Seeker)                       OBJETIVO (Target)
   ─────────────────                       ─────────────────
        │  ── MSG_SEARCH_START (broadcast) ──▶  │
        │  ◀────────── MSG_ACK ───────────────  │  (activa posición)
        │  ── MSG_STATUS (mi posición) ──────▶  │
        │  ◀──────── MSG_BEACON (su posición) ─ │
        │                                       │
        ▼                                       │
   distancia + rumbo (Haversine)                │
   → "Objetivo a 152 m, rumbo 38° (NE)"         │
```

Especificación completa en [`docs/PROTOCOLO_P2P.md`](docs/PROTOCOLO_P2P.md).
Diagramas UML (FSM, secuencias, casos de uso) en [`docs/diagramas/`](docs/diagramas/).

---

## Estructura del repositorio

```
lora-finder-public/
├── README.md
├── LICENSE
├── docs/
│   ├── ARQUITECTURA.md        # capas del firmware reducido
│   ├── PROTOCOLO_P2P.md       # mensajes, trama de 17 bytes, cifrado
│   └── diagramas/             # .puml: FSM nodo A/B, secuencias, casos de uso
├── hardware/
│   └── BOM.md                 # lista de materiales del nodo
└── firmware/
    ├── platformio.ini         # entornos `searcher` y `target`
    ├── README.md              # cómo compilar y cargar
    ├── include/               # pins.h, system_config.h
    └── src/                   # núcleo: lora_msg, lora, lora_comm, navigation, main
```

---

## Cómo ejecutar la demo

Necesitas **dos placas Heltec WiFi LoRa 32 V4** y [PlatformIO](https://platformio.org/):

```bash
cd firmware
pio run -e searcher -t upload   # placa Buscador
pio run -e target   -t upload   # placa Objetivo
pio device monitor -b 115200    # observar el intercambio
```

Detalles en [`firmware/README.md`](firmware/README.md).

---

## Alcance de esta versión

Para mantener el repositorio claro y publicable, se incluye **solo el núcleo**:

**Incluido:** protocolo de mensajes P2P, driver del radio SX1262, capa de
comunicación con cifrado AES-128-CTR, cálculo de distancia/rumbo y la lógica
de los dos roles.

**Omitido** (presente en el firmware privado de la tesis): display OLED,
brújula IMU BNO085, alertas hápticas/sonoras, e-paper, tarjeta SD, USB-MSC,
WiFi, BLE y app iOS, máquina de estados extendida y los modos de medición de
campo (barrido de Spreading Factor, registro en SD, etc.).

Además, la **clave de cifrado** se ha sustituido por un valor de ejemplo y se
usa un **proveedor de posición simulado** en lugar del driver del GPS real,
para que la demo funcione sobre una mesa sin cobertura satelital.

---

## Contexto académico

| | |
|---|---|
| **Universidad** | Pontificia Universidad Javeriana — Bogotá |
| **Programa** | Maestría en Ingeniería del Internet de las Cosas |
| **Asignatura** | Trabajo de Grado I-II (IoT) |
| **Estudiante** | Juan Camilo Moreno Zornosa |
| **Director** | Ing. Gustavo Adolfo Ramírez Espinosa, PhD |
| **Periodo** | 2026-I |

## Licencia

Esta versión pública reducida se distribuye bajo la **PolyForm Noncommercial
License 1.0.0** (ver [`LICENSE`](LICENSE)): uso, estudio, modificación y
redistribución libres para cualquier fin **no comercial** (investigación,
docencia, proyectos personales), conservando el aviso de copyright.

El **desarrollo completo** del sistema (firmware integral, app iOS y modos de
medición de campo) se mantiene bajo **licencia propietaria privada**,
reservando los derechos de explotación comercial. Para usos comerciales o
acceso al desarrollo completo, contactar al autor.
