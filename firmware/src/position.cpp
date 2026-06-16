#include "position.h"
#include "system_config.h"

/* ─────────────────────────────────────────────────────────────────────────
 * Coordenadas de demostración (campus Pontificia Universidad Javeriana,
 * Bogotá). El Buscador y el Objetivo se compilan con posiciones ligeramente
 * distintas para que nav_distance_m() y nav_bearing_deg() produzcan una
 * distancia y un rumbo no triviales (~150 m) que observar en el monitor serie.
 *
 * En el firmware completo estos valores provienen del GPS NEO-M8N en tiempo
 * real; sustituir position_get() por la lectura del GPS para uso en campo.
 * ───────────────────────────────────────────────────────────────────────── */
#if defined(NODE_ROLE_TARGET)
  #define DEMO_LAT   4.628400f
  #define DEMO_LON  -74.064100f
#else /* NODE_ROLE_SEARCHER */
  #define DEMO_LAT   4.627100f
  #define DEMO_LON  -74.064900f
#endif

bool position_get(float *lat_out, float *lon_out)
{
    if (lat_out) *lat_out = DEMO_LAT;
    if (lon_out) *lon_out = DEMO_LON;
    return true;   /* fix siempre válido en la demo */
}
