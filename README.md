# Simulación Wokwi — Invernadero Inteligente de Papa (IoT–PID–IA, La Paz 3600 msnm)

Simulación interactiva en **Wokwi Simulator** del nodo embebido ESP32 diseñado para la tesis *"Prototipo de Sistema Integrado IoT–PID–Inteligencia Artificial para la Regulación Microclimática y Detección Temprana de Plagas en el Cultivo de Papa bajo Invernadero"*.

---

## 1. Estructura del proyecto

```text
simulador/
├── diagram.json                 # Circuito Wokwi organizado en 4 zonas limpias
├── platformio.ini               # Proyecto PlatformIO (ESP32 + librerías fijadas)
├── wokwi.toml                   # Configuración para Wokwi for VS Code / CLI
├── libraries.txt                # Librerías para importar directo en wokwi.com
├── sketch.ino                   # Versión autocontenida lista para pegar en wokwi.com
├── include/
│   ├── config_invernadero.h     # Pinout, calibración, parámetros PID y tópicos MQTT
│   └── control_safety.h         # Reglas de seguridad (rango sensores, setpoints, fail-safe)
└── src/
    └── main.cpp                 # Firmware completo (10 Hz PID, Hampel+EMA, LCD, MQTT, WDT)
```

---

## 2. Topología y Mapa de Pines (ESP32 DevKit C v4)

| Zona | Componente Wokwi | Equivalente Tesis | GPIO | Función |
| :--- | :--- | :--- | :---: | :--- |
| **Zona 1 · Sensores** | `wokwi-dht22` | SHT31 (Aire) | `GPIO 15` | Temperatura y humedad del aire (sliders en vivo) |
| **Zona 1 · Sensores** | `wokwi-ds18b20` + `R 4.7 kΩ` | DS18B20 sumergible | `GPIO 4` | Temperatura edáfica (suelo) por 1-Wire |
| **Zona 1 · Sensores** | `wokwi-slide-potentiometer` | Capacitivo suelo v1.2 | `GPIO 34` | Humedad del sustrato (`ADC1_CH6`) |
| **Zona 1 · Sensores** | `wokwi-photoresistor-sensor` | BH1750 (Lux) | `GPIO 32` | Intensidad luminosa en lux (`ADC1_CH4`) |
| **Zona 1 · Sensores** | `wokwi-slide-switch` + `R 10 kΩ` | Flotador / Boya tanque | `GPIO 35` | Nivel de agua (`LOW` = OK, `HIGH` = tanque vacío) |
| **Zona 3 · Actuadores** | `wokwi-relay-module` + LED Rojo | SSR Calefactor 220 V | `GPIO 23` | **Time-PWM** (ventana 2 s, rama `CV > 0%`) |
| **Zona 3 · Actuadores** | LED Cyan + `R 220 Ω` | MOSFET Extractor 12 V | `GPIO 19` | **PWM LEDC 25 kHz** (rama `CV < 0%` y HR alta) |
| **Zona 3 · Actuadores** | `wokwi-relay-module` + LED Verde | Relé CH1 Humidificador | `GPIO 18` | Histéresis ±2 % HR + enclavamiento flotador |
| **Zona 3 · Actuadores** | `wokwi-relay-module` + LED Amarillo | Relé CH2 Bomba riego | `GPIO 26` | Histéresis suelo 45–55 % + enclavamiento flotador |
| **Zona 4 · Diagnóstico** | `wokwi-lcd2004` (I2C `0x27`) | Panel local I2C | `GPIO 21 / 22` | Telemetría en vivo (T, HR, Ts, Hs, VPD, PID, Modo) |
| **Zona 4 · Diagnóstico** | LED Azul + `R 220 Ω` | LED Heartbeat | `GPIO 2` | Parpadeo 1 Hz + Watchdog activo |
| **Zona 4 · Diagnóstico** | `wokwi-pushbutton` (Rojo) | Parada Fail-Safe | `GPIO 27` | Alterna `AUTO` ↔ `SAFE` en vivo (Ensayo E8) |
| **Zona 4 · Diagnóstico** | `wokwi-buzzer` | Alarma sonora | `GPIO 25` | Alerta en `T ≥ 35 °C`, helada `T ≤ 5 °C` o tanque vacío |

---

## 3. Cómo ejecutarlo

### Opción A — Wokwi for VS Code + PlatformIO (integrado con Docker local)
1. Abre la carpeta `simulador/` en VS Code con las extensiones **PlatformIO IDE** y **Wokwi Simulator**.
2. Compila el firmware con PlatformIO (`Build`), lo cual genera `.pio/build/esp32dev/firmware.bin`.
3. Inicia la simulación (`F1` → `Wokwi: Start Simulator`).
4. Si tienes levantado el broker Mosquitto de `../integracionIA_IOT-` (`docker compose up -d`), el ESP32 se conectará automáticamente a `host.wokwi.internal:1883` y comenzará a publicar en Grafana / InfluxDB / FastAPI.

### Opción B — Wokwi Web (`https://wokwi.com`)
1. Crea un proyecto nuevo **ESP32 (Arduino)** en Wokwi Web.
2. Reemplaza `diagram.json` con [diagram.json](diagram.json), `sketch.ino` con [sketch.ino](sketch.ino) y agrega las librerías de [libraries.txt](libraries.txt).
3. *(Opcional)* Si no usas Wokwi IoT Gateway, puedes probar MQTT público cambiando `MQTT_BROKER_HOST` a `"broker.emqx.io"` y dejando usuario/clave vacíos; el lazo PID y la pantalla LCD funcionan igualmente en modo autónomo sin broker.

### Opción C — Modo Bus I2C Exacto de la Tesis (Custom Chips SHT31 `0x44` + BH1750 `0x23`)
Si deseas usar exactamente el bus I2C físico (`GPIO 21/22`) con las librerías `RobTillaart/SHT31` y `claws/BH1750`:
- Usa [diagram-i2c-custom.json](diagram-i2c-custom.json) junto con los chips en `chips/` (`sht31.chip.json`/`.c` y `bh1750.chip.json`/`.c`).
- Compila el entorno `esp32dev_i2c_custom` en [platformio.ini](platformio.ini) (define `-D USE_I2C_CUSTOM_CHIPS=1`).

### Opción D — Puente Serial RFC2217 ↔ Mosquitto Local y Verificación MQTT
Para validar la conexión con el broker Mosquitto de `../integracionIA_IOT-` (`localhost:1883`) o enlazar Wokwi por el puerto serie virtual `4000` sin necesidad de Wokwi IoT Gateway:
```bash
# Verificar telemetría y credenciales contra Mosquitto local
../integracionIA_IOT-/.venv/bin/python scripts/verificar_wokwi_mqtt.py --verify

# Puente bidireccional Wokwi (puerto 4000) <-> Mosquitto (1883)
../integracionIA_IOT-/.venv/bin/python scripts/verificar_wokwi_mqtt.py --bridge

# Enviar setpoints o modo remoto por MQTT
../integracionIA_IOT-/.venv/bin/python scripts/verificar_wokwi_mqtt.py --setpoint 22.0 72.0
../integracionIA_IOT-/.venv/bin/python scripts/verificar_wokwi_mqtt.py --mode SAFE
```

---

## 4. Escenarios de prueba recomendados para la defensa

1. **Noche fría en La Paz (`T = 12 °C`, `HR = 65 %`):** Sube el PID a `CV > 0%`; se activa el relé y LED rojo del **Calefactor SSR** en Time-PWM y el **Humidificador** (LED verde).
2. **Mediodía soleado (`T = 26 °C`, `HR = 82 %`):** El PID pasa a `CV < 0%`; se apaga el calefactor y el **Extractor PWM** (LED cyan) aumenta su brillo proporcionalmente.
3. **Sobretemperatura crítica (`T ≥ 35 °C`):** Bypass inmediato de seguridad: extractor al 100 %, buzzer activo, alerta en LCD (`! SOBRETEMP >=35C`) y publicación en `invernadero/alerta`.
4. **Helada (`T ≤ 5 °C`):** Bloqueo automático del extractor para no introducir aire helado, calefactor al 100 % y alerta `! ALERTA HELADA`.
5. **Tanque de agua vacío (mover switch `sw_flotador_agua`):** Corte inmediato del humidificador y bomba de riego aunque la humedad sea baja (`! TANQUE VACIO`).
6. **Fail-Safe manual (presionar botón rojo `AUTO/SAFE` o escribir `MODE SAFE` en Serial):** Apaga todos los actuadores inmediatamente y congela el integrador PID.

### Comandos disponibles en el Monitor Serial (115200 baud)
- `STATUS` — Muestra resumen completo de telemetría y actuadores.
- `SP 22 70` — Cambia setpoints a 22 °C y 70 % HR.
- `PID 6.5 0.08 1.2` — Ajusta ganancias `Kp`, `Ki`, `Kd` en caliente.
- `MODE SAFE` / `MODE AUTO` — Cambia el modo de operación.
