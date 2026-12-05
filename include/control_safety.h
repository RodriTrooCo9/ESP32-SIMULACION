#ifndef CONTROL_SAFETY_H
#define CONTROL_SAFETY_H

#include <math.h>

inline bool lectura_aire_valida(float temperature, float humidity) {
    return isfinite(temperature) && isfinite(humidity) &&
           temperature >= -20.0f && temperature <= 60.0f &&
           humidity >= 0.0f && humidity <= 100.0f;
}

inline bool setpoints_validos(float temperature, float humidity) {
    return isfinite(temperature) && isfinite(humidity) &&
           temperature >= 5.0f && temperature <= 35.0f &&
           humidity >= 30.0f && humidity <= 95.0f;
}

inline bool ganancias_validas(float p, float i, float d) {
    return isfinite(p) && isfinite(i) && isfinite(d) &&
           p >= 0.0f && p <= 100.0f &&
           i >= 0.0f && i <= 10.0f &&
           d >= 0.0f && d <= 1000.0f;
}

inline bool control_habilitado(bool auto_mode, bool sensor_ok, unsigned long age_ms) {
    // DHT22 muestrea cada 2 s; toleramos hasta 5 s de antigüedad antes de disparar Fail-Safe
    return auto_mode && sensor_ok && age_ms <= 5000;
}

#endif // CONTROL_SAFETY_H
