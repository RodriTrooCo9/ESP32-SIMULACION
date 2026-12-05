# ESP32-SIMULACION

Simula en Wokwi el nodo ESP32 del invernadero de papa del proyecto IoT–PID–IA. El firmware lee sensores virtuales de aire, suelo, luz y nivel de agua. Ejecuta un PID de temperatura a 10 Hz, representa el calefactor, extractor, humidificador y bomba con relés y LEDs, y muestra el estado en una pantalla LCD. Incluye un modo de seguridad y comunicación MQTT.

La simulación permite probar el firmware, el cableado virtual y el intercambio de mensajes con una instancia de pruebas. Las lecturas y el comportamiento de los actuadores son virtuales. Dos cámaras externas pueden enviar imágenes de follaje y trampas amarillas al servicio de visión. La inferencia, el panel y el almacenamiento pertenecen al [proyecto de integración](https://github.com/RodriTrooCo9/integracionIA_IOT-).

## Requisitos

- Git y Docker con el complemento Docker Compose v2. El primer build descarga PlatformIO, su toolchain y Wokwi CLI.
- Un token de [Wokwi CI](https://wokwi.com/dashboard/ci) para la ejecución sin interfaz gráfica. La compilación funciona sin token.
- VS Code con la extensión Wokwi para mover sensores y ver la LCD. Para acceder desde Wokwi a Mosquitto local, usa el [gateway privado](https://docs.wokwi.com/guides/esp32-wifi#the-private-gateway) o el [gateway incluido en Wokwi para VS Code](https://docs.wokwi.com/vscode/project-config#iot-gateway-esp32-wifi).

## Compilar y ejecutar en Docker

```bash
git clone https://github.com/RodriTrooCo9/ESP32-SIMULACION.git
cd ESP32-SIMULACION
docker compose build
```

La imagen compila `esp32dev` para el circuito principal y `esp32dev_i2c_custom` para la variante SHT31/BH1750. En Bash, introduce el token sin mostrarlo en pantalla ni dejar su valor en el historial:

```bash
read -rsp 'Token de Wokwi CI: ' WOKWI_CLI_TOKEN; printf '\n'
export WOKWI_CLI_TOKEN
docker compose run --rm -T simulador
```

El contenedor usa el servicio de emulación de Wokwi CI e inicia el firmware ESP32 con `diagram.json`, emite el monitor serie y termina después de 60 segundos simulados. Busca `Sistema inicializado. Lazo PID operando a 10 Hz.` Para una prueba de arranque que falle si falta ese mensaje:

```bash
docker compose run --rm -T simulador --timeout 30000 --expect-text 'Sistema inicializado'
```

Para una sesión con consola, omite `-T`, agrega `--interactive` a los argumentos de Wokwi y escribe `STATUS`.

## Abrir y ejecutar en VS Code

1. Abre en VS Code la carpeta que contiene `wokwi.toml` y comprueba que esté instalada la extensión **Wokwi Simulator**.
2. Ejecuta la tarea de compilación con **Ctrl+Shift+B** en Linux y Windows o **⇧⌘B** en macOS. Selecciona **Wokwi: preparar firmware con Docker** si VS Code muestra varias tareas. La tarea requiere Bash y Docker en el entorno del terminal. En Windows puedes usar VS Code conectado a WSL con Docker habilitado.
3. Cuando termine la tarea, abre la paleta y selecciona **Wokwi: Start Simulator**. En el panel de Wokwi también puedes pulsar **Start Simulation**.

La tarea copia `firmware.bin` y `firmware.elf` desde Docker a `.pio/build/esp32dev/`, donde los busca `wokwi.toml`. Si aparece el error `firmware binary ... not found in workspace`, vuelve a ejecutar la tarea y comprueba que abriste la carpeta correcta. También puedes prepararlo desde Bash:

```bash
bash scripts/preparar-vscode.sh
```

## Conectar con la plataforma IoT–PID–IA

El chat de Codex referenciado revisó el stack [integracionIA_IOT-](https://github.com/RodriTrooCo9/integracionIA_IOT-), publicado en [v0.8.0](https://github.com/RodriTrooCo9/integracionIA_IOT-/releases/tag/v0.8.0). El vínculo técnico es el broker **Mosquitto**. El simulador puede producir telemetría para las pruebas del stack de integración, aunque el panel Django del chat revisado toma sus gráficas principales del gemelo digital.

1. En una **instancia de pruebas** de `integracionIA_IOT-`, prepara el entorno según su README y ejecuta `docker compose up -d`. Mosquitto publica el puerto TCP `1883` del equipo anfitrión. El broker requiere una cuenta MQTT autorizada, como `esp32_nodo` en la configuración de ese proyecto.
2. En este repositorio, copia `include/mqtt.local.h.example` a `include/mqtt.local.h`. Completa el usuario y la contraseña del broker de pruebas. Conserva `host.wokwi.internal` para el gateway local y ajusta el puerto si cambiaste el mapeo. El encabezado está excluido de Git y del contexto de construcción Docker.
3. Ejecuta la tarea **Wokwi: preparar firmware con Docker** o el comando `bash scripts/preparar-vscode.sh`. La tarea detecta el encabezado local, lo monta temporalmente y recompila el firmware que leerá VS Code.
4. Inicia **Wokwi: Start Simulator** en VS Code con acceso local al broker. Confirma `[MQTT] Conectando ... OK.` en el monitor serie y suscríbete con un usuario MQTT que tenga permisos de lectura. Por ejemplo, con Mosquitto 2.x instalado en el anfitrión:

   ```bash
   mosquitto_sub -h localhost -p 1883 -u "$MQTT_USERNAME" -P "$MQTT_PASSWORD" -v \
     -t invernadero/telemetria/microclima -t invernadero/telemetria/pid
   ```

   Usa las credenciales de lectura en esas variables. Busca mensajes con `nodo_id: esp32_wokwi_nodo01` y `simulado: true`. Telegraf consume los tópicos de microclima y PID para InfluxDB y Grafana. Puedes consultar el estado del backend con `curl -fsS http://localhost:8000/api/v1/health`.

| Dirección | Tópicos MQTT |
| --- | --- |
| Wokwi → Mosquitto | `invernadero/telemetria/microclima`, `invernadero/telemetria/pid`, `invernadero/alerta` |
| Mosquitto → Wokwi | `invernadero/control/setpoints`, `invernadero/control/ganancias`, `invernadero/control/modo` |
| Confirmación de Wokwi | `invernadero/control/estado` |

Los tópicos de control son compartidos con el firmware físico. Haz pruebas de control remoto en un broker aislado. El script `scripts/verificar_wokwi_mqtt.py --verify` requiere `paho-mqtt` y comprueba el broker publicando mensajes de prueba. La suscripción directa del paso 4 permite comprobar la telemetría emitida por Wokwi.

## Cámaras para reconocimiento

El diagrama de Wokwi identifica dos cámaras externas. La simulación del ESP32 y la captura de imágenes funcionan por rutas separadas. El servicio Docker `camara` toma un fotograma de una cámara RTSP, una fuente HTTP compatible con FFmpeg o un dispositivo USB de Linux. FastAPI recibe la imagen e identifica la cámara de origen.

```mermaid
flowchart LR
    ESP["ESP32 en Wokwi"] -->|Microclima y PID| MQTT["Mosquitto"]
    F["CAM 1 · Follaje"] --> C["Docker · captura de un fotograma"]
    T["CAM 2 · Trampa amarilla"] --> C
    C -->|JPEG y nodo_camara| API["FastAPI · reconocimiento"]
    API --> H["Historial de detecciones"]
```

| Cámara | Ubicación | ID | Tipo de imagen |
| --- | --- | --- | --- |
| CAM 1 | Follaje y hojas del cultivo | `cam_follaje_01` | `HOJA_FOLLAJE` |
| CAM 2 | Trampa amarilla | `cam_trampa_02` | `TRAMPA_AMARILLA` |

Desde la carpeta de `integracionIA_IOT-`, coloca tus pesos entrenados compatibles en `data/models/yolo11n_papa.pt` y define `API_KEY` y `VISION_DEMO_MODE=false` en el entorno de ese proyecto. La imagen base de FastAPI necesita el argumento `INSTALL_VISION=true` para instalar las dependencias de reconocimiento.

```bash
docker compose build --build-arg INSTALL_VISION=true fastapi_server
docker compose up -d fastapi_server
```

Vuelve a la carpeta del simulador. Usa la misma clave del backend como `VISION_API_KEY`. El valor predeterminado de `VISION_API_BASE` apunta a FastAPI en el anfitrión, en el puerto `8000`. Si está en otro servidor, indica su URL base hasta `/api/v1`.

```bash
docker compose build camara
read -rsp 'Clave API del backend: ' VISION_API_KEY; printf '\n'
read -rsp 'URL RTSP o HTTP de la cámara de follaje: ' CAM_FOLLAJE_URL; printf '\n'
read -rsp 'URL RTSP o HTTP de la cámara de trampas: ' CAM_TRAMPA_URL; printf '\n'
export VISION_API_KEY

CAMARA_FUENTE="$CAM_FOLLAJE_URL" docker compose run --rm -T camara cam_follaje_01 HOJA_FOLLAJE
CAMARA_FUENTE="$CAM_TRAMPA_URL" docker compose run --rm -T camara cam_trampa_02 TRAMPA_AMARILLA
```

En Linux, para una cámara USB, cambia la fuente y pasa el dispositivo al contenedor:

```bash
docker run --rm --device /dev/video0 \
  --add-host host.docker.internal:host-gateway \
  -e CAMARA_FUENTE=/dev/video0 -e VISION_API_KEY \
  -e "VISION_API_BASE=${VISION_API_BASE:-http://host.docker.internal:8000/api/v1}" \
  esp32-simulacion-camara:local cam_follaje_01 HOJA_FOLLAJE
```

Cada ejecución captura y envía una imagen mediante `POST /api/v1/vision/inferir`. Para revisar los resultados, consulta `GET /api/v1/vision/historial`. Un HTTP `401` indica que debes revisar la clave y un `503` puede indicar que la API o el modelo de visión aún no están configurados.

## Estructura del proyecto

```text
ESP32-SIMULACION/
├── .github/workflows/ci.yml      # Validaciones de GitHub Actions
├── .vscode/tasks.json           # Tarea para preparar Wokwi desde VS Code
├── chips/                       # Modelos de los sensores I2C personalizados
├── include/                     # Pinout, red, parámetros y límites de seguridad
├── scripts/
│   ├── capturar-camara.sh       # Captura JPEG y envío a FastAPI
│   ├── preparar-vscode.sh       # Compilación en Docker y copia del firmware
│   ├── run-wokwi.sh             # Arranque de Wokwi CLI en Docker
│   └── verificar_wokwi_mqtt.py  # Herramientas de diagnóstico MQTT
├── src/main.cpp                 # Firmware ESP32 del simulador
├── compose.yaml                 # Servicios simulador y camara
├── diagram.json                 # Circuito Wokwi y referencias a las cámaras
├── diagram-i2c-custom.json      # Variante SHT31/BH1750
├── Dockerfile                   # Imágenes de simulación y captura
├── libraries.txt                # Bibliotecas para Wokwi Web
├── platformio.ini               # Entornos de compilación de firmware
├── README.md
├── sketch.ino                   # Firmware autocontenido para Wokwi Web
└── wokwi.toml                   # Configuración y rutas de firmware de Wokwi
```

Para abrir la variante web, copia `sketch.ino`, `libraries.txt` y `diagram.json` a un proyecto ESP32 Arduino en Wokwi Web. Para usar la variante con chips personalizados, selecciona su diagrama y sus binarios y prepara los chips fuente según la [documentación de Custom Chips](https://docs.wokwi.com/chips-api/getting-started).

## GitFlow y GitHub Actions

- `main` contiene las versiones publicadas. `develop` integra los cambios.
- Crea `feature/<nombre>` desde `develop` y abre un pull request hacia `develop`.
- Crea `release/<versión>` desde `develop`. Abre un pull request hacia `main`, etiqueta el merge como `vX.Y.Z` y devuelve el commit de publicación a `develop`.
- Crea `hotfix/<nombre>` desde `main`. Integra la corrección en `main` y en `develop`.

El [pipeline de GitHub Actions](https://github.com/RodriTrooCo9/ESP32-SIMULACION/actions) construye la imagen, valida los archivos y comprueba ambos binarios en pushes de GitFlow, etiquetas de versión y pull requests a `main` o `develop`. Espera el check **Docker y firmware** antes de fusionar. Si configuras el secreto de Actions `WOKWI_CLI_TOKEN`, el mismo check exige el mensaje de arranque de Wokwi. Sin ese secreto, Actions informa que la emulación se omitió.

Referencia del flujo de ramas [GitFlow de Vincent Driessen](https://nvie.com/posts/a-successful-git-branching-model/).

## Topología y Mapa de Pines (ESP32 DevKit C v4)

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

## Escenarios de prueba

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
