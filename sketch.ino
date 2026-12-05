// ==============================================================================
// sketch.ino - Versión autocontenida para Wokwi Web (wokwi.com)
// ==============================================================================

#ifndef CONFIG_INVERNADERO_H
#define CONFIG_INVERNADERO_H

// ==============================================================================
// 1. ASIGNACIÓN FÍSICA DE PINES (ESP32 DevKit C v4 / V1 - Simulación Wokwi)
//    Alineado con: integracionIA_IOT-/firmware/esp32_control/include/config_invernadero.h
// ==============================================================================
// Selección de sensores de aire y luz en Wokwi:
// 0 = Sensores nativos Wokwi (DHT22 en GPIO 15 + LDR en GPIO 32) -> diagram.json
// 1 = Custom Chips I2C de la tesis (SHT31 0x44 + BH1750 0x23 en GPIO 21/22) -> diagram-i2c-custom.json
#ifndef USE_I2C_CUSTOM_CHIPS
  #define USE_I2C_CUSTOM_CHIPS 0
#endif

// Bus I2C (LCD 20x4 en Wokwi; SHT31 + BH1750 en hardware físico o Custom Chips)
#define PIN_I2C_SDA           21
#define PIN_I2C_SCL           22

// Sensores de microclima y seguridad
#define PIN_DHT22_AIRE        15  // Temp. y HR del aire (equivalente nativo Wokwi a SHT31)
#define PIN_ONEWIRE_DS18B20    4  // Bus 1-Wire DS18B20 (Temperatura del suelo, pull-up 4.7k)
#define PIN_ADC_SUELO         34  // ADC1_CH6: Sensor capacitivo humedad de suelo v1.2
#define PIN_ADC_LUZ_LDR       32  // ADC1_CH4: Fotoresistor LDR en lux (equivalente a BH1750)
#define PIN_DIGITAL_FLOTADOR  35  // GPI solo entrada con pull-up 10k (Nivel agua tanque)

// Actuadores y etapa de potencia
#define PIN_SSR_CALEFACTOR    23  // SSR Calefactor 220V (Time-PWM ventana 2000 ms)
#define PIN_PWM_EXTRACTOR     19  // Extractor 12V MOSFET (PWM LEDC 25 kHz)
#define PIN_RELE_HUMIDIF      18  // Relé CH1: Humidificador ultrasónico
#define PIN_RELE_BOMBA        26  // Relé CH2: Bomba de riego 12V

// Diagnóstico e interfaz local
#define PIN_LED_ESTADO         2  // LED Heartbeat 1 Hz (onboard + externo)
#define PIN_BTN_FAILSAFE      27  // Botón físico cambio AUTO <-> SAFE (INPUT_PULLUP)
#define PIN_BUZZER_ALARMA     25  // Buzzer de alertas críticas

// Lógica de módulos relé:
// En Wokwi el módulo `wokwi-relay-module` es Active-HIGH (HIGH = encendido).
// En hardware físico con relé optoacoplado Active-LOW, cambiar a 1.
#define RELE_ACTIVE_LOW        0
#if RELE_ACTIVE_LOW
  #define RELE_ON_LEVEL       LOW
  #define RELE_OFF_LEVEL      HIGH
#else
  #define RELE_ON_LEVEL       HIGH
  #define RELE_OFF_LEVEL      LOW
#endif

// Contacto del flotador: LOW (cerrado a GND) = agua suficiente en tanque
#define PIN_FLOTADOR_AGUA_OK  LOW

// ==============================================================================
// 2. PARÁMETROS DE PWM Y TEMPORIZACIÓN
// ==============================================================================
#define PWM_LEDC_CHANNEL       0
#define PWM_LEDC_FREQ_HZ   25000  // 25 kHz (sin zumbido audible en extractores DC)
#define PWM_LEDC_RESOLUTION    8  // 8 bits (0..255)

#define SSR_VENTANA_TIEMPO_MS 2000  // Ventana Time-PWM para SSR del calefactor
#define PERIODO_PID_MS         100  // Lazo de control local a 10 Hz
#define PERIODO_DHT_MS        2000  // Frecuencia segura de lectura para DHT22 (0.5 Hz)
#define PERIODO_TELEMETRIA_MS 1000  // Publicación MQTT a 1 Hz
#define PERIODO_LCD_MS         500  // Refresco de pantalla LCD 20x4 a 2 Hz
#define WDT_TIMEOUT_SECONDS     10  // Hardware Watchdog de 10 s

// ==============================================================================
// 3. PARÁMETROS PID Y LÍMITES (CULTIVO DE PAPA - LA PAZ, 3600 msnm)
// ==============================================================================
#define DEFAULT_SETPOINT_TEMP  20.0f  // °C diurno óptimo para papa
#define DEFAULT_SETPOINT_HUM   75.0f  // % HR óptimo
#define DEFAULT_SETPOINT_SUELO 50.0f  // % humedad de sustrato objetivo (riego 45%-55%)

#define DEFAULT_KP              6.5f  // Ganancia proporcional
#define DEFAULT_KI              0.08f // Ganancia integral
#define DEFAULT_KD              1.2f  // Ganancia derivativa

#define PID_DEADBAND_TEMP       0.25f // Banda muerta ±0.25 °C
#define PID_CV_MIN           -100.0f  // Máxima extracción / enfriamiento
#define PID_CV_MAX            100.0f  // Máxima calefacción

// Umbrales de protección térmica (La Paz: heladas nocturnas y picos solares diurnos)
#define TEMP_EMERGENCIA_ALTA   35.0f  // °C: extracción forzada 100% + alarma
#define TEMP_PROTECCION_HELADA  5.0f  // °C: bloqueo de extractor + alarma

// Calibración Sensor Capacitivo de Suelo v1.2 (ADC 12 bits: 0..4095)
#define ADC_SUELO_AIRE_SECO    3100
#define ADC_SUELO_AGUA_SAT     1450

// Calibración LDR Wokwi (`wokwi-photoresistor-sensor`)
#define LDR_GAMMA               0.7f
#define LDR_RL10               50.0f  // kOhm a 10 lux

// ==============================================================================
// 4. CREDENCIALES DE RED WOKWI Y BROKER MQTT DE LA TESIS
// ==============================================================================
#define WIFI_SSID              "Wokwi-GUEST"
#define WIFI_PASSWORD          ""
#define WIFI_CHANNEL           6

// Configuración local opcional. El encabezado mqtt.local.h se excluye de Git.
#if __has_include("mqtt.local.h")
#include "mqtt.local.h"
#endif
#ifndef MQTT_BROKER_HOST
#define MQTT_BROKER_HOST       "host.wokwi.internal"
#endif
#ifndef MQTT_PORT
#define MQTT_PORT              1883
#endif
#ifndef MQTT_USERNAME
#define MQTT_USERNAME          ""
#endif
#ifndef MQTT_PASSWORD
#define MQTT_PASSWORD          ""
#endif
#define MQTT_CLIENT_ID         "esp32_wokwi_nodo01"

// Tópicos MQTT (contrato oficial de la tesis)
#define TOPIC_TELEMETRIA_CLIMA  "invernadero/telemetria/microclima"
#define TOPIC_TELEMETRIA_PID    "invernadero/telemetria/pid"
#define TOPIC_CONTROL_SP        "invernadero/control/setpoints"
#define TOPIC_CONTROL_GANANCIAS "invernadero/control/ganancias"
#define TOPIC_CONTROL_MODO      "invernadero/control/modo"
#define TOPIC_CONTROL_ESTADO    "invernadero/control/estado"
#define TOPIC_ALERTA            "invernadero/alerta"

#endif // CONFIG_INVERNADERO_H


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


// ==============================================================================
// main.cpp - Simulación Wokwi Completa del Nodo ESP32 (Invernadero de Papa)
// Proyecto de Tesis: Sistema Integrado IoT-PID-IA (La Paz, Bolivia - 3600 msnm)
// ==============================================================================

#include <Arduino.h>
#include <time.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <esp_task_wdt.h>

#if USE_I2C_CUSTOM_CHIPS
  #include <SHT31.h>
  #include <BH1750.h>
#else
  #include <DHT.h>
#endif

// ------------------------------------------------------------------------------
// Instancias de Hardware y Conectividad
// ------------------------------------------------------------------------------
WiFiClient espClient;
PubSubClient mqttClient(espClient);
#if USE_I2C_CUSTOM_CHIPS
  SHT31 sht31;
  BH1750 luxometro;
#else
  DHT dhtAire(PIN_DHT22_AIRE, DHT22);
#endif
OneWire oneWireBus(PIN_ONEWIRE_DS18B20);
DallasTemperature sensorSuelo(&oneWireBus);
LiquidCrystal_I2C lcd(0x27, 20, 4);

// ------------------------------------------------------------------------------
// Variables de Estado del Microclima y Filtros
// ------------------------------------------------------------------------------
float temp_aire_raw = 18.0f, temp_aire_filtrada = 18.0f;
float hum_aire_raw = 70.0f, hum_aire_filtrada = 70.0f;
float temp_suelo_filtrada = 15.0f;
float hum_suelo_pct = 55.0f;
float luz_lux_val = 12000.0f;
float vpd_kpa = 0.6f;
float punto_rocio = 12.0f;

bool sensores_ok = false;
bool agua_tanque_ok = true;
bool humidificador_activo = false;
bool bomba_riego_activa = false;
bool calefactor_activo = false;
bool alarma_critica_activa = false;
String motivo_alarma = "";

unsigned long ultima_lectura_valida = 0;
unsigned long t_ultima_lectura_dht = 0;
unsigned long t_conversion_suelo = 0;
portMUX_TYPE control_mux = portMUX_INITIALIZER_UNLOCKED;

// Filtro EMA
const float EMA_ALPHA_TEMP = 0.25f;
const float EMA_ALPHA_HUM = 0.25f;
const float EMA_ALPHA_SUELO = 0.15f;

// Filtro Hampel (ventana de 3 muestras para rechazo de picos)
float buffer_temp[3] = {18.0f, 18.0f, 18.0f};
uint8_t buffer_idx = 0;
bool filtro_inicializado = false;

// ------------------------------------------------------------------------------
// Variables del Controlador PID (Lazo Interno Rápido 10 Hz)
// ------------------------------------------------------------------------------
float setpoint_temperatura = DEFAULT_SETPOINT_TEMP;
float setpoint_humedad = DEFAULT_SETPOINT_HUM;
float kp = DEFAULT_KP;
float ki = DEFAULT_KI;
float kd = DEFAULT_KD;

float error_actual = 0.0f;
float termino_p = 0.0f;
float termino_i = 0.0f;
float termino_d = 0.0f;
float cv_salida = 0.0f;
float pwm_calefactor_pct = 0.0f;
float pwm_extractor_pct = 0.0f;
float pv_previa = 18.0f;
bool antiwindup_activo = false;
volatile bool modo_auto = true;  // Soporta AUTO y SAFE

// ------------------------------------------------------------------------------
// Temporizadores
// ------------------------------------------------------------------------------
unsigned long t_ultimo_pid = 0;
unsigned long t_inicio_ventana_ssr = 0;
unsigned long t_ultimo_intento_mqtt = 0;
unsigned long t_ultimo_heartbeat = 0;
unsigned long t_ultimo_lcd = 0;
unsigned long t_ultimo_btn = 0;
unsigned long t_ultima_alerta_mqtt = 0;
bool led_heartbeat_estado = false;
bool estado_btn_anterior = HIGH;

// ==============================================================================
// 1. FUNCIONES PSICROMÉTRICAS Y FILTRADO DE SENSORES
// ==============================================================================

float aplicar_filtro_hampel(float nueva_muestra) {
    buffer_temp[buffer_idx] = nueva_muestra;
    buffer_idx = (buffer_idx + 1) % 3;

    float a = buffer_temp[0], b = buffer_temp[1], c = buffer_temp[2];
    float mediana = (a > b) ? ((b > c) ? b : ((a > c) ? c : a))
                            : ((a > c) ? a : ((b > c) ? c : b));

    if (fabsf(nueva_muestra - mediana) > 3.5f) {
        return mediana;
    }
    return nueva_muestra;
}

float calcular_vpd(float temp, float hum) {
    float vp_sat = 0.61078f * expf((17.27f * temp) / (temp + 237.3f));
    float vp_act = vp_sat * (hum / 100.0f);
    float vpd = vp_sat - vp_act;
    return (vpd < 0.0f) ? 0.0f : vpd;
}

float calcular_punto_rocio(float temp, float hum) {
    const float a = 17.27f;
    const float b = 237.7f;
    float hum_acotada = (hum < 1.0f) ? 1.0f : hum;
    float alpha = ((a * temp) / (b + temp)) + logf(hum_acotada / 100.0f);
    return (b * alpha) / (a - alpha);
}

float leer_lux_ldr() {
    // Conversión oficial de Wokwi para `wokwi-photoresistor-sensor` en ADC de 12 bits (ESP32)
    int adc_val = analogRead(PIN_ADC_LUZ_LDR);
    adc_val = constrain(adc_val, 1, 4094);
    float voltage = (adc_val / 4095.0f) * 3.3f;
    float resistance = 2000.0f * voltage / (1.0f - voltage / 3.3f);
    if (resistance <= 1.0f) return 100000.0f;
    float lux = powf((LDR_RL10 * 1000.0f * powf(10.0f, LDR_GAMMA)) / resistance, 1.0f / LDR_GAMMA);
    return constrain(lux, 0.0f, 100000.0f);
}

void leer_sensores() {
    unsigned long ahora = millis();

    // 1. Aire: SHT31 (I2C Custom Chip) o DHT22 (nativo Wokwi)
#if USE_I2C_CUSTOM_CHIPS
    if (sht31.read(false) && lectura_aire_valida(sht31.getTemperature(), sht31.getHumidity())) {
        temp_aire_raw = sht31.getTemperature();
        hum_aire_raw = sht31.getHumidity();
        if (!filtro_inicializado) {
            buffer_temp[0] = buffer_temp[1] = buffer_temp[2] = temp_aire_raw;
            temp_aire_filtrada = temp_aire_raw;
            hum_aire_filtrada = hum_aire_raw;
            pv_previa = temp_aire_raw;
            filtro_inicializado = true;
        } else {
            float temp_sin_picos = aplicar_filtro_hampel(temp_aire_raw);
            temp_aire_filtrada = (EMA_ALPHA_TEMP * temp_sin_picos) +
                                 ((1.0f - EMA_ALPHA_TEMP) * temp_aire_filtrada);
            hum_aire_filtrada = (EMA_ALPHA_HUM * hum_aire_raw) +
                                ((1.0f - EMA_ALPHA_HUM) * hum_aire_filtrada);
        }
        sensores_ok = true;
        ultima_lectura_valida = ahora;
    } else {
        sensores_ok = false;
        Serial.println(F("[ERROR] Falla de lectura en sensor de aire SHT31 (I2C 0x44)"));
    }
#else
    if (!filtro_inicializado || (ahora - t_ultima_lectura_dht >= PERIODO_DHT_MS)) {
        t_ultima_lectura_dht = ahora;
        float t = dhtAire.readTemperature();
        float h = dhtAire.readHumidity();

        if (lectura_aire_valida(t, h)) {
            temp_aire_raw = t;
            hum_aire_raw = h;

            if (!filtro_inicializado) {
                buffer_temp[0] = buffer_temp[1] = buffer_temp[2] = t;
                temp_aire_filtrada = t;
                hum_aire_filtrada = h;
                pv_previa = t;
                filtro_inicializado = true;
            } else {
                float temp_sin_picos = aplicar_filtro_hampel(temp_aire_raw);
                temp_aire_filtrada = (EMA_ALPHA_TEMP * temp_sin_picos) +
                                     ((1.0f - EMA_ALPHA_TEMP) * temp_aire_filtrada);
                hum_aire_filtrada = (EMA_ALPHA_HUM * hum_aire_raw) +
                                    ((1.0f - EMA_ALPHA_HUM) * hum_aire_filtrada);
            }
            sensores_ok = true;
            ultima_lectura_valida = ahora;
        } else {
            sensores_ok = false;
            Serial.println(F("[ERROR] Falla de lectura en sensor de aire DHT22"));
        }
    }
#endif

    // 2. Suelo: DS18B20 (conversión asíncrona no bloqueante de 750 ms)
    if (ahora - t_conversion_suelo >= 750) {
        float temp_suelo_raw = sensorSuelo.getTempCByIndex(0);
        sensorSuelo.requestTemperatures();
        t_conversion_suelo = ahora;
        if (temp_suelo_raw > -50.0f && temp_suelo_raw < 80.0f) {
            temp_suelo_filtrada = (EMA_ALPHA_SUELO * temp_suelo_raw) +
                                  ((1.0f - EMA_ALPHA_SUELO) * temp_suelo_filtrada);
        }
    }

    // 3. Humedad de suelo: potenciómetro simulando sensor capacitivo v1.2 (ADC1_CH6)
    int adc_suelo = analogRead(PIN_ADC_SUELO);
    float hum_calc = map(adc_suelo, ADC_SUELO_AIRE_SECO, ADC_SUELO_AGUA_SAT, 0, 100);
    hum_suelo_pct = constrain(hum_calc, 0.0f, 100.0f);

    // 4. Intensidad luminosa: BH1750 (I2C Custom Chip) o LDR calibrado a lux
#if USE_I2C_CUSTOM_CHIPS
    luz_lux_val = luxometro.readLightLevel();
#else
    luz_lux_val = leer_lux_ldr();
#endif

    // 5. Nivel de agua en tanque (Flotador GPIO 35)
    agua_tanque_ok = (digitalRead(PIN_DIGITAL_FLOTADOR) == PIN_FLOTADOR_AGUA_OK);

    // 6. Cálculos psicrométricos derivados
    vpd_kpa = calcular_vpd(temp_aire_filtrada, hum_aire_filtrada);
    punto_rocio = calcular_punto_rocio(temp_aire_filtrada, hum_aire_filtrada);
}

// ==============================================================================
// 2. CONTROLADOR PID SPLIT-RANGE, ENCLAVAMIENTOS Y FAIL-SAFE
// ==============================================================================

void publicar_alerta(const char* tipo, const char* detalle) {
    if (!mqttClient.connected()) return;
    unsigned long ahora = millis();
    if (ahora - t_ultima_alerta_mqtt < 5000) return;
    t_ultima_alerta_mqtt = ahora;

    JsonDocument doc;
    doc["nodo_id"] = MQTT_CLIENT_ID;
    doc["simulado"] = true;
    doc["timestamp"] = (int64_t)time(nullptr);
    doc["tipo"] = tipo;
    doc["detalle"] = detalle;
    doc["temp_aire"] = roundf(temp_aire_filtrada * 100.0f) / 100.0f;
    doc["hum_aire"] = roundf(hum_aire_filtrada * 100.0f) / 100.0f;
    doc["agua_ok"] = agua_tanque_ok;

    char buf[384];
    serializeJson(doc, buf);
    mqttClient.publish(TOPIC_ALERTA, buf);
}

// Compatibilidad PWM LEDC y Watchdog entre ESP32 Arduino Core 2.x (PlatformIO 6.6) y Core 3.x (Wokwi Web)
static inline void extractor_pwm_init() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcAttach(PIN_PWM_EXTRACTOR, PWM_LEDC_FREQ_HZ, PWM_LEDC_RESOLUTION);
    ledcWrite(PIN_PWM_EXTRACTOR, 0);
#else
    ledcSetup(PWM_LEDC_CHANNEL, PWM_LEDC_FREQ_HZ, PWM_LEDC_RESOLUTION);
    ledcAttachPin(PIN_PWM_EXTRACTOR, PWM_LEDC_CHANNEL);
    ledcWrite(PWM_LEDC_CHANNEL, 0);
#endif
}

static inline void extractor_pwm_write(uint32_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(PIN_PWM_EXTRACTOR, duty);
#else
    ledcWrite(PWM_LEDC_CHANNEL, duty);
#endif
}

static inline void wdt_init_safe() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    esp_task_wdt_config_t wdt_cfg = {
        .timeout_ms = WDT_TIMEOUT_SECONDS * 1000,
        .idle_core_mask = 0,
        .trigger_panic = true
    };
    esp_task_wdt_reconfigure(&wdt_cfg);
    esp_task_wdt_add(NULL);
#else
    esp_task_wdt_init(WDT_TIMEOUT_SECONDS, true);
    esp_task_wdt_add(NULL);
#endif
}

void apagar_actuadores() {
    digitalWrite(PIN_SSR_CALEFACTOR, RELE_OFF_LEVEL);
    extractor_pwm_write(0);
    digitalWrite(PIN_RELE_HUMIDIF, RELE_OFF_LEVEL);
    digitalWrite(PIN_RELE_BOMBA, RELE_OFF_LEVEL);
    calefactor_activo = false;
    humidificador_activo = false;
    bomba_riego_activa = false;
    pwm_calefactor_pct = 0.0f;
    pwm_extractor_pct = 0.0f;
    termino_i = 0.0f;
    cv_salida = 0.0f;
    pv_previa = temp_aire_filtrada;
}

void actualizar_buzzer() {
    if (alarma_critica_activa) {
        tone(PIN_BUZZER_ALARMA, 1200, 120);
    } else {
        noTone(PIN_BUZZER_ALARMA);
    }
}

void ejecutar_control_pid(float dt) {
    alarma_critica_activa = false;
    motivo_alarma = "";

    // Guard Fail-Safe: modo SAFE o pérdida de sensor
    if (!control_habilitado(modo_auto, sensores_ok, millis() - ultima_lectura_valida)) {
        apagar_actuadores();
        if (!sensores_ok) {
            alarma_critica_activa = true;
            motivo_alarma = "FALLA SENSOR";
            publicar_alerta("FALLA_SENSOR", "Lectura invalida en sensor de aire");
        }
        actualizar_buzzer();
        return;
    }

    // Protección sobretemperatura crítica (>= 35 °C)
    if (temp_aire_raw >= TEMP_EMERGENCIA_ALTA) {
        apagar_actuadores();
        extractor_pwm_write(255);
        pwm_extractor_pct = 100.0f;
        cv_salida = -100.0f;
        alarma_critica_activa = true;
        motivo_alarma = "SOBRETEMP >=35C";
        publicar_alerta("SOBRETEMPERATURA", "Extraccion forzada al 100%");
        actualizar_buzzer();
        return;
    }

    // Lectura atómica de parámetros configurables
    float local_sp, local_hum, local_kp, local_ki, local_kd;
    portENTER_CRITICAL(&control_mux);
    local_sp = setpoint_temperatura;
    local_hum = setpoint_humedad;
    local_kp = kp;
    local_ki = ki;
    local_kd = kd;
    portEXIT_CRITICAL(&control_mux);

    error_actual = local_sp - temp_aire_filtrada;

    // Banda muerta para evitar desgaste de actuadores
    if (fabsf(error_actual) < PID_DEADBAND_TEMP) {
        error_actual = 0.0f;
    }

    // 1. Término Proporcional
    termino_p = local_kp * error_actual;

    // 2. Término Derivativo sobre la medida (Anti-Derivative Kick)
    float derivada_pv = (dt > 0.001f) ? (temp_aire_filtrada - pv_previa) / dt : 0.0f;
    termino_d = -local_kd * derivada_pv;
    pv_previa = temp_aire_filtrada;

    // 3. Término Integral con Anti-Windup (clamping condicional)
    bool saturado_alto = (cv_salida >= PID_CV_MAX && error_actual > 0.0f);
    bool saturado_bajo = (cv_salida <= PID_CV_MIN && error_actual < 0.0f);

    if (!saturado_alto && !saturado_bajo) {
        termino_i += local_ki * error_actual * dt;
        antiwindup_activo = false;
    } else {
        antiwindup_activo = true;
    }
    termino_i = constrain(termino_i, PID_CV_MIN, PID_CV_MAX);

    // Salida acotada [-100% .. +100%]
    cv_salida = constrain(termino_p + termino_i + termino_d, PID_CV_MIN, PID_CV_MAX);

    // Split-Range: positivo = calefacción, negativo = extracción
    if (cv_salida > 0.0f) {
        pwm_calefactor_pct = cv_salida;
        pwm_extractor_pct = 0.0f;
    } else if (cv_salida < 0.0f) {
        pwm_calefactor_pct = 0.0f;
        pwm_extractor_pct = fabsf(cv_salida);
    } else {
        pwm_calefactor_pct = 0.0f;
        pwm_extractor_pct = 0.0f;
    }

    // Control de humedad relativa con histéresis (±2% HR) y enclavamiento de flotador
    if (hum_aire_filtrada < local_hum - 2.0f) humidificador_activo = true;
    if (hum_aire_filtrada > local_hum + 2.0f || !agua_tanque_ok) humidificador_activo = false;
    if (hum_aire_filtrada > local_hum + 2.0f) {
        pwm_extractor_pct = max(pwm_extractor_pct, min(60.0f, (hum_aire_filtrada - local_hum) * 5.0f));
    }

    // Protección contra helada (<= 5 °C): nunca introducir aire helado del altiplano
    if (temp_aire_raw <= TEMP_PROTECCION_HELADA) {
        pwm_extractor_pct = 0.0f;
        alarma_critica_activa = true;
        motivo_alarma = "ALERTA HELADA";
        publicar_alerta("HELADA", "Temperatura <= 5C, extractor bloqueado");
    }

    // Evitar humidificación y extracción simultáneas
    if (pwm_extractor_pct > 0.0f) humidificador_activo = false;

    // Control de bomba de riego por humedad de suelo (histéresis 45%-55% + enclavamiento flotador)
    if (hum_suelo_pct < DEFAULT_SETPOINT_SUELO - 5.0f) bomba_riego_activa = true;
    if (hum_suelo_pct >= DEFAULT_SETPOINT_SUELO + 5.0f || !agua_tanque_ok) bomba_riego_activa = false;

    if (!agua_tanque_ok) {
        alarma_critica_activa = true;
        if (motivo_alarma.isEmpty()) motivo_alarma = "TANQUE VACIO";
        publicar_alerta("TANQUE_VACIO", "Flotador abierto: bomba y humidificador bloqueados");
    }

    // Salidas digitales a relés de humidificador y bomba
    digitalWrite(PIN_RELE_HUMIDIF, humidificador_activo ? RELE_ON_LEVEL : RELE_OFF_LEVEL);
    digitalWrite(PIN_RELE_BOMBA, bomba_riego_activa ? RELE_ON_LEVEL : RELE_OFF_LEVEL);

    // Salida PWM LEDC (25 kHz, 8 bits) para extractor 12V
    uint32_t duty_extractor = (uint32_t)((pwm_extractor_pct / 100.0f) * 255.0f);
    extractor_pwm_write(duty_extractor);

    // Salida Time-PWM (ventana 2000 ms) para calefactor SSR
    unsigned long t_actual = millis();
    if (t_actual - t_inicio_ventana_ssr >= SSR_VENTANA_TIEMPO_MS) {
        t_inicio_ventana_ssr = t_actual;
    }
    unsigned long tiempo_on_ssr = (unsigned long)((pwm_calefactor_pct / 100.0f) * SSR_VENTANA_TIEMPO_MS);
    calefactor_activo = (pwm_calefactor_pct > 0.5f) && ((t_actual - t_inicio_ventana_ssr) < tiempo_on_ssr);
    digitalWrite(PIN_SSR_CALEFACTOR, calefactor_activo ? RELE_ON_LEVEL : RELE_OFF_LEVEL);

    actualizar_buzzer();
}

// ==============================================================================
// 3. INTERFAZ VISUAL LCD 20x4 Y BOTÓN FÍSICO FAIL-SAFE
// ==============================================================================

void actualizar_lcd() {
    char linea[21];

    // Fila 0: Temperatura y Humedad del aire vs Setpoint
    snprintf(linea, sizeof(linea), "T:%4.1f/%4.1fC HR:%2.0f%%",
             temp_aire_filtrada, setpoint_temperatura, hum_aire_filtrada);
    lcd.setCursor(0, 0);
    lcd.print(linea);
    for (int i = strlen(linea); i < 20; i++) lcd.print(' ');

    // Fila 1: Suelo (Temp + Humedad) y VPD
    snprintf(linea, sizeof(linea), "Ts:%4.1f Hs:%2.0f%% V:%.2f",
             temp_suelo_filtrada, hum_suelo_pct, vpd_kpa);
    lcd.setCursor(0, 1);
    lcd.print(linea);
    for (int i = strlen(linea); i < 20; i++) lcd.print(' ');

    // Fila 2: Salida PID y actuador térmico activo
    const char* act_str = "REPOSO";
    if (pwm_calefactor_pct > 0.5f) act_str = "CAL:ON";
    else if (pwm_extractor_pct > 0.5f) act_str = "EXT:ON";
    snprintf(linea, sizeof(linea), "PID:%+5.1f%% %s", cv_salida, act_str);
    lcd.setCursor(0, 2);
    lcd.print(linea);
    for (int i = strlen(linea); i < 20; i++) lcd.print(' ');

    // Fila 3: Modo, Estado MQTT y Alarma/Agua
    if (alarma_critica_activa) {
        snprintf(linea, sizeof(linea), "! %-18s", motivo_alarma.c_str());
    } else {
        snprintf(linea, sizeof(linea), "%-4s MQ:%s H2O:%s",
                 modo_auto ? "AUTO" : "SAFE",
                 mqttClient.connected() ? "OK" : "--",
                 agua_tanque_ok ? "OK" : "NO");
    }
    lcd.setCursor(0, 3);
    lcd.print(linea);
    for (int i = strlen(linea); i < 20; i++) lcd.print(' ');
}

void verificar_boton_failsafe() {
    bool lectura = digitalRead(PIN_BTN_FAILSAFE);
    if (lectura == LOW && estado_btn_anterior == HIGH && (millis() - t_ultimo_btn > 250)) {
        t_ultimo_btn = millis();
        modo_auto = !modo_auto;
        Serial.print(F("[FAIL-SAFE] Boton presionado -> Modo actual: "));
        Serial.println(modo_auto ? F("AUTO") : F("SAFE (actuadores apagados)"));
    }
    estado_btn_anterior = lectura;
}

// ==============================================================================
// 4. COMUNICACIÓN MQTT Y CONSOLA SERIAL INTERACTIVA
// ==============================================================================

void callback_mqtt(char* topic, byte* payload, unsigned int length) {
    char mensaje_str[length + 1];
    memcpy(mensaje_str, payload, length);
    mensaje_str[length] = '\0';

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, mensaje_str);
    if (error) {
        Serial.print(F("[ERROR] JSON invalido en topico: "));
        Serial.println(topic);
        return;
    }

    const time_t now = time(nullptr);
    if (doc["expires_at"].is<int64_t>()) {
        const int64_t expiry = doc["expires_at"].as<int64_t>();
        if (now >= 1700000000 && (expiry < now || expiry > now + 300)) {
            Serial.println(F("[MQTT] Comando vencido o fuera de ventana"));
            return;
        }
    }

    String received(topic);
    bool accepted = false;

    if (received == TOPIC_CONTROL_SP) {
        if (!doc["sp_temperatura"].is<float>() || !doc["sp_humedad"].is<float>()) return;
        float t = doc["sp_temperatura"], h = doc["sp_humedad"];
        if (!setpoints_validos(t, h)) return;
        portENTER_CRITICAL(&control_mux);
        setpoint_temperatura = t;
        setpoint_humedad = h;
        portEXIT_CRITICAL(&control_mux);
        accepted = true;
    } else if (received == TOPIC_CONTROL_GANANCIAS) {
        if (!doc["kp"].is<float>() || !doc["ki"].is<float>() || !doc["kd"].is<float>()) return;
        float p = doc["kp"], i = doc["ki"], d = doc["kd"];
        if (!ganancias_validas(p, i, d)) return;
        portENTER_CRITICAL(&control_mux);
        kp = p; ki = i; kd = d;
        portEXIT_CRITICAL(&control_mux);
        accepted = true;
    } else if (received == TOPIC_CONTROL_MODO) {
        String mode = doc["modo"] | "";
        if (mode != "AUTO" && mode != "SAFE") return;
        modo_auto = (mode == "AUTO");
        accepted = true;
    }

    if (accepted) {
        JsonDocument ack;
        ack["command_id"] = doc["command_id"] | "";
        ack["estado"] = "RECIBIDO";
        ack["sp_temperatura"] = setpoint_temperatura;
        ack["sp_humedad"] = setpoint_humedad;
        ack["modo"] = modo_auto ? "AUTO" : "SAFE";
        ack["timestamp"] = (int64_t)now;
        char response[256];
        serializeJson(ack, response);
        mqttClient.publish(TOPIC_CONTROL_ESTADO, response);
    }
}

void reconectar_mqtt() {
    if (mqttClient.connected()) return;
    unsigned long ahora = millis();
    if (ahora - t_ultimo_intento_mqtt > 5000) {
        t_ultimo_intento_mqtt = ahora;
        Serial.print(F("[MQTT] Conectando a "));
        Serial.print(MQTT_BROKER_HOST);
        Serial.print(F(":"));
        Serial.print(MQTT_PORT);
        Serial.print(F("... "));

        bool conectado = (strlen(MQTT_USERNAME) > 0)
            ? mqttClient.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD)
            : mqttClient.connect(MQTT_CLIENT_ID);

        if (conectado) {
            Serial.println(F("OK."));
            mqttClient.subscribe(TOPIC_CONTROL_SP);
            mqttClient.subscribe(TOPIC_CONTROL_GANANCIAS);
            mqttClient.subscribe(TOPIC_CONTROL_MODO);
        } else {
            Serial.print(F("Fallo rc="));
            Serial.print(mqttClient.state());
            Serial.println(F(" (PID sigue activo en modo autonomo local)"));
        }
    }
}

void publicar_telemetria() {
    if (!mqttClient.connected()) return;

    JsonDocument doc_clima;
    doc_clima["nodo_id"] = MQTT_CLIENT_ID;
    doc_clima["simulado"] = true;
    doc_clima["zona"] = "zona_a_central";
    doc_clima["timestamp"] = (int64_t)time(nullptr);
    doc_clima["uptime_ms"] = (uint64_t)millis();
    doc_clima["temp_aire"] = roundf(temp_aire_filtrada * 100.0f) / 100.0f;
    doc_clima["hum_aire"] = roundf(hum_aire_filtrada * 100.0f) / 100.0f;
    doc_clima["temp_suelo"] = roundf(temp_suelo_filtrada * 100.0f) / 100.0f;
    doc_clima["hum_suelo"] = roundf(hum_suelo_pct * 10.0f) / 10.0f;
    doc_clima["luz_lux"] = roundf(luz_lux_val);
    doc_clima["vpd_kpa"] = roundf(vpd_kpa * 1000.0f) / 1000.0f;
    doc_clima["punto_rocio"] = roundf(punto_rocio * 100.0f) / 100.0f;
    doc_clima["agua_ok"] = agua_tanque_ok;
    doc_clima["sensores_ok"] = sensores_ok;

    char buffer_clima[512];
    serializeJson(doc_clima, buffer_clima);
    mqttClient.publish(TOPIC_TELEMETRIA_CLIMA, buffer_clima);

    JsonDocument doc_pid;
    doc_pid["nodo_id"] = MQTT_CLIENT_ID;
    doc_pid["simulado"] = true;
    doc_pid["timestamp"] = (int64_t)time(nullptr);
    doc_pid["variable"] = "TEMPERATURA";
    doc_pid["sp_temp"] = setpoint_temperatura;
    doc_pid["sp_hum"] = setpoint_humedad;
    doc_pid["pv_temp"] = roundf(temp_aire_filtrada * 100.0f) / 100.0f;
    doc_pid["error"] = roundf(error_actual * 100.0f) / 100.0f;
    doc_pid["cv_salida"] = roundf(cv_salida * 10.0f) / 10.0f;
    doc_pid["termino_p"] = roundf(termino_p * 10.0f) / 10.0f;
    doc_pid["termino_i"] = roundf(termino_i * 10.0f) / 10.0f;
    doc_pid["termino_d"] = roundf(termino_d * 10.0f) / 10.0f;
    doc_pid["modo"] = modo_auto ? "AUTO" : "SAFE";
    doc_pid["pwm_calefactor"] = roundf(pwm_calefactor_pct * 10.0f) / 10.0f;
    doc_pid["pwm_extractor"] = roundf(pwm_extractor_pct * 10.0f) / 10.0f;
    doc_pid["humidificador"] = humidificador_activo;
    doc_pid["bomba_riego"] = bomba_riego_activa;
    doc_pid["antiwindup_activo"] = antiwindup_activo;

    char buffer_pid[512];
    serializeJson(doc_pid, buffer_pid);
    mqttClient.publish(TOPIC_TELEMETRIA_PID, buffer_pid);
}

void imprimir_estado_serial() {
    Serial.printf(
        "[TELEMETRIA] T=%.1fC (SP=%.1fC) | HR=%.1f%% (SP=%.0f%%) | Ts=%.1fC | Hs=%.0f%% | "
        "Lux=%.0f | VPD=%.2fkPa | PR=%.1fC | PID=%+.1f%% (CAL=%.0f%% EXT=%.0f%% HUM=%d BOMBA=%d) | "
        "AGUA=%s | MODO=%s\n",
        temp_aire_filtrada, setpoint_temperatura,
        hum_aire_filtrada, setpoint_humedad,
        temp_suelo_filtrada, hum_suelo_pct,
        luz_lux_val, vpd_kpa, punto_rocio,
        cv_salida, pwm_calefactor_pct, pwm_extractor_pct,
        humidificador_activo ? 1 : 0, bomba_riego_activa ? 1 : 0,
        agua_tanque_ok ? "OK" : "VACIO",
        modo_auto ? "AUTO" : "SAFE"
    );
}

void procesar_consola_serial() {
    if (!Serial.available()) return;
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.isEmpty()) return;

    if (cmd.equalsIgnoreCase("STATUS")) {
        imprimir_estado_serial();
    } else if (cmd.equalsIgnoreCase("MODE AUTO")) {
        modo_auto = true;
        Serial.println(F("[CMD] Modo cambiado a AUTO"));
    } else if (cmd.equalsIgnoreCase("MODE SAFE")) {
        modo_auto = false;
        Serial.println(F("[CMD] Modo cambiado a SAFE (actuadores apagados)"));
    } else if (cmd.startsWith("SP ") || cmd.startsWith("sp ")) {
        float t = 0, h = 0;
        if (sscanf(cmd.c_str() + 3, "%f %f", &t, &h) == 2 && setpoints_validos(t, h)) {
            portENTER_CRITICAL(&control_mux);
            setpoint_temperatura = t;
            setpoint_humedad = h;
            portEXIT_CRITICAL(&control_mux);
            Serial.printf("[CMD] Nuevos setpoints -> T=%.1fC, HR=%.1f%%\n", t, h);
        } else {
            Serial.println(F("[CMD] Uso: SP <temp 5..35> <hum 30..95>"));
        }
    } else if (cmd.startsWith("PID ") || cmd.startsWith("pid ")) {
        float p = 0, i = 0, d = 0;
        if (sscanf(cmd.c_str() + 4, "%f %f %f", &p, &i, &d) == 3 && ganancias_validas(p, i, d)) {
            portENTER_CRITICAL(&control_mux);
            kp = p; ki = i; kd = d;
            portEXIT_CRITICAL(&control_mux);
            Serial.printf("[CMD] Nuevas ganancias PID -> Kp=%.2f Ki=%.3f Kd=%.2f\n", p, i, d);
        } else {
            Serial.println(F("[CMD] Uso: PID <kp> <ki> <kd>"));
        }
    } else {
        Serial.println(F("[HELP] Comandos: STATUS | MODE AUTO | MODE SAFE | SP <T> <HR> | PID <Kp> <Ki> <Kd>"));
    }
}

void tarea_red(void*) {
    unsigned long last_publish = 0;
    while (true) {
        if (WiFi.status() == WL_CONNECTED) {
            reconectar_mqtt();
            mqttClient.loop();
            if (millis() - last_publish >= PERIODO_TELEMETRIA_MS) {
                last_publish = millis();
                publicar_telemetria();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// ==============================================================================
// 5. SETUP Y BUCLE PRINCIPAL (10 Hz + HARDWARE WATCHDOG)
// ==============================================================================

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println(F("\n================================================================"));
    Serial.println(F(" WOKWI SIMULATOR - INVERNADERO PAPA IoT-PID-IA (La Paz 3600m)"));
    Serial.println(F(" Comandos Serial: STATUS | MODE AUTO | MODE SAFE | SP T HR | PID"));
    Serial.println(F("================================================================"));

    // Niveles seguros antes de habilitar salidas
    digitalWrite(PIN_SSR_CALEFACTOR, RELE_OFF_LEVEL);
    digitalWrite(PIN_RELE_HUMIDIF, RELE_OFF_LEVEL);
    digitalWrite(PIN_RELE_BOMBA, RELE_OFF_LEVEL);

    pinMode(PIN_LED_ESTADO, OUTPUT);
    pinMode(PIN_SSR_CALEFACTOR, OUTPUT);
    pinMode(PIN_RELE_HUMIDIF, OUTPUT);
    pinMode(PIN_RELE_BOMBA, OUTPUT);
    pinMode(PIN_BUZZER_ALARMA, OUTPUT);
    pinMode(PIN_ADC_SUELO, INPUT);
    pinMode(PIN_ADC_LUZ_LDR, INPUT);
    pinMode(PIN_DIGITAL_FLOTADOR, INPUT);      // Pull-up externo 10k en GPIO 35
    pinMode(PIN_BTN_FAILSAFE, INPUT_PULLUP);   // Botón a GND

    // PWM LEDC 25 kHz (8 bits) para extractor 12V
    extractor_pwm_init();

    // Buses I2C, DHT22 y 1-Wire
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    lcd.init();
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Invernadero Papa IoT");
    lcd.setCursor(0, 1);
    lcd.print("PID-IA La Paz 3600m");
    lcd.setCursor(0, 2);
    lcd.print("Iniciando sensores..");

#if USE_I2C_CUSTOM_CHIPS
    sht31.begin();
    luxometro.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
#else
    dhtAire.begin();
#endif
    sensorSuelo.begin();
    sensorSuelo.setWaitForConversion(false);
    sensorSuelo.requestTemperatures();
    t_conversion_suelo = millis();

    // WiFi virtual Wokwi + NTP + MQTT
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
    configTime(0, 0, "pool.ntp.org", "time.google.com");

    mqttClient.setServer(MQTT_BROKER_HOST, MQTT_PORT);
    mqttClient.setCallback(callback_mqtt);
    mqttClient.setBufferSize(1024);
    mqttClient.setSocketTimeout(1);

    // Watchdog de hardware (10 s)
    wdt_init_safe();

    t_inicio_ventana_ssr = millis();
    xTaskCreatePinnedToCore(tarea_red, "mqtt", 6144, nullptr, 1, nullptr, 0);

    Serial.println(F("[OK] Sistema inicializado. Lazo PID operando a 10 Hz."));
}

void loop() {
    esp_task_wdt_reset();

    verificar_boton_failsafe();
    procesar_consola_serial();

    unsigned long ahora = millis();

    // Lazo rápido local de control PID a 10 Hz
    if (ahora - t_ultimo_pid >= PERIODO_PID_MS) {
        float dt = (ahora - t_ultimo_pid) / 1000.0f;
        t_ultimo_pid = ahora;
        leer_sensores();
        ejecutar_control_pid(dt);
    }

    // Refresco de pantalla LCD 20x4 (2 Hz)
    if (ahora - t_ultimo_lcd >= PERIODO_LCD_MS) {
        t_ultimo_lcd = ahora;
        actualizar_lcd();
    }

    // Heartbeat LED (1 Hz) + log periódico cada 2 s en Serial
    if (ahora - t_ultimo_heartbeat >= 500) {
        t_ultimo_heartbeat = ahora;
        led_heartbeat_estado = !led_heartbeat_estado;
        digitalWrite(PIN_LED_ESTADO, led_heartbeat_estado ? HIGH : LOW);

        static uint8_t ticks = 0;
        if (++ticks >= 4) {
            ticks = 0;
            imprimir_estado_serial();
        }
    }
}
