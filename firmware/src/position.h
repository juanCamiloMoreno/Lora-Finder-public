#pragma once
#include <stdbool.h>

/* ─────────────────────────────────────────────────────────────────────────
 * Proveedor de posición — SUSTITUTO de demostración.
 *
 * El firmware completo de la tesis lee la posición de un GPS u-blox NEO-M8N
 * por UART (parser TinyGPSPlus). Para que esta demo sea reproducible en una
 * mesa sin cobertura GPS, aquí se devuelven coordenadas fijas configuradas en
 * compilación (ver DEMO_LAT / DEMO_LON en position.cpp). Así se puede observar
 * el protocolo P2P y el cálculo de distancia/rumbo entre dos placas reales sin
 * depender de la señal satelital.
 * ───────────────────────────────────────────────────────────────────────── */

/* Devuelve true si hay una posición válida; escribe lat/lon en grados. */
bool position_get(float *lat_out, float *lon_out);
