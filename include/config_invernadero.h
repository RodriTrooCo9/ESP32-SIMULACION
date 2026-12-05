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
