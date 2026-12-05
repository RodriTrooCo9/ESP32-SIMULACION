#!/usr/bin/env python3
"""
Verificador MQTT y Puente Serial (RFC2217) <-> Mosquitto para el Simulador Wokwi.
Alineado con el contrato oficial de la tesis (integracionIA_IOT-).

Uso:
  1) Verificación en vivo contra Mosquitto (localhost:1883):
     python3 scripts/verificar_wokwi_mqtt.py --verify

  2) Enviar un comando remoto de prueba al ESP32 simulado:
     python3 scripts/verificar_wokwi_mqtt.py --setpoint 22.0 72.0
     python3 scripts/verificar_wokwi_mqtt.py --mode SAFE

  3) Puente bidireccional Wokwi RFC2217 (puerto 4000) <-> Mosquitto (puerto 1883):
     python3 scripts/verificar_wokwi_mqtt.py --bridge
"""

from __future__ import annotations

import argparse
import json
import os
import re
import socket
import sys
import time
from typing import Any

try:
    import paho.mqtt.client as mqtt
except ImportError:
    print(
        "[ERROR] Falta paho-mqtt. Ejecuta con el entorno virtual de la tesis:\n"
        "  ../integracionIA_IOT-/.venv/bin/python scripts/verificar_wokwi_mqtt.py --verify",
        file=sys.stderr,
    )
    sys.exit(1)

BROKER_HOST = os.getenv("MQTT_BROKER_HOST", "127.0.0.1")
BROKER_PORT = int(os.getenv("MQTT_BROKER_PORT", "1883"))
MQTT_USER = os.getenv("MQTT_USERNAME", "esp32_nodo")
MQTT_PASS = os.getenv("MQTT_PASSWORD", "")

TOPIC_CLIMA = "invernadero/telemetria/microclima"
TOPIC_PID = "invernadero/telemetria/pid"
TOPIC_SP = "invernadero/control/setpoints"
TOPIC_GANANCIAS = "invernadero/control/ganancias"
TOPIC_MODO = "invernadero/control/modo"
TOPIC_ESTADO = "invernadero/control/estado"
TOPIC_ALERTA = "invernadero/alerta"

TELEMETRIA_RE = re.compile(
    r"T=(?P<temp>-?\d+(?:\.\d+)?)C \(SP=(?P<sp_t>-?\d+(?:\.\d+)?)C\) \| "
    r"HR=(?P<hum>-?\d+(?:\.\d+)?)% \(SP=(?P<sp_h>-?\d+(?:\.\d+)?)%\) \| "
    r"Ts=(?P<ts>-?\d+(?:\.\d+)?)C \| Hs=(?P<hs>-?\d+(?:\.\d+)?)% \| "
    r"Lux=(?P<lux>-?\d+(?:\.\d+)?) \| VPD=(?P<vpd>-?\d+(?:\.\d+)?)kPa \| "
    r"PR=(?P<pr>-?\d+(?:\.\d+)?)C \| PID=(?P<cv>[+-]?\d+(?:\.\d+)?)% "
    r"\(CAL=(?P<cal>\d+(?:\.\d+)?)% EXT=(?P<ext>\d+(?:\.\d+)?)% "
    r"HUM=(?P<hum_on>[01]) BOMBA=(?P<bomba_on>[01])\) \| "
    r"AGUA=(?P<agua>\w+) \| MODO=(?P<modo>\w+)"
)


def make_client(client_id: str) -> mqtt.Client:
    if hasattr(mqtt, "CallbackAPIVersion"):
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=client_id)
    else:
        client = mqtt.Client(client_id=client_id)
    if MQTT_USER:
        client.username_pw_set(MQTT_USER, MQTT_PASS)
    return client


def verify_broker() -> int:
    received: dict[str, dict[str, Any]] = {}
    client = make_client("wokwi_verifier_tesis")

    def on_connect(c, userdata, flags, rc, *args):
        if rc == 0:
            c.subscribe(TOPIC_CLIMA)
            c.subscribe(TOPIC_PID)
            c.subscribe(TOPIC_ESTADO)
            c.subscribe(TOPIC_ALERTA)

    def on_message(c, userdata, msg):
        try:
            received[msg.topic] = json.loads(msg.payload.decode("utf-8"))
        except Exception:
            pass

    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(BROKER_HOST, BROKER_PORT, keepalive=30)
    client.loop_start()
    time.sleep(0.5)

    now = int(time.time())
    payload_clima = {
        "nodo_id": "esp32_wokwi_nodo01",
        "zona": "zona_a_central",
        "timestamp": now,
        "uptime_ms": 12000,
        "temp_aire": 16.5,
        "hum_aire": 68.0,
        "temp_suelo": 15.0,
        "hum_suelo": 55.0,
        "luz_lux": 12000,
        "vpd_kpa": 0.601,
        "punto_rocio": 10.58,
        "agua_ok": True,
        "sensores_ok": True,
    }
    payload_pid = {
        "nodo_id": "esp32_wokwi_nodo01",
        "timestamp": now,
        "variable": "TEMPERATURA",
        "sp_temp": 20.0,
        "sp_hum": 75.0,
        "pv_temp": 16.5,
        "error": 3.5,
        "cv_salida": 22.8,
        "termino_p": 22.75,
        "termino_i": 0.05,
        "termino_d": 0.0,
        "modo": "AUTO",
        "pwm_calefactor": 22.8,
        "pwm_extractor": 0.0,
        "humidificador": True,
        "bomba_riego": False,
        "antiwindup_activo": False,
    }

    client.publish(TOPIC_CLIMA, json.dumps(payload_clima), qos=1)
    client.publish(TOPIC_PID, json.dumps(payload_pid), qos=1)

    deadline = time.time() + 3.0
    while time.time() < deadline and not ({TOPIC_CLIMA, TOPIC_PID} <= received.keys()):
        time.sleep(0.1)

    client.loop_stop()
    client.disconnect()

    ok = {TOPIC_CLIMA, TOPIC_PID} <= received.keys()
    print(f"[VERIFICACION MQTT] Broker: {BROKER_HOST}:{BROKER_PORT}")
    print(f"  - {TOPIC_CLIMA}: {'OK' if TOPIC_CLIMA in received else 'FALTA'}")
    print(f"  - {TOPIC_PID}: {'OK' if TOPIC_PID in received else 'FALTA'}")
    return 0 if ok else 1


def send_command(topic: str, payload: dict[str, Any]) -> int:
    payload["timestamp"] = int(time.time())
    payload["expires_at"] = int(time.time()) + 120
    payload.setdefault("command_id", f"wokwi-cmd-{int(time.time())}")
    client = make_client("wokwi_cmd_sender")
    client.connect(BROKER_HOST, BROKER_PORT, keepalive=15)
    client.loop_start()
    info = client.publish(topic, json.dumps(payload), qos=1)
    info.wait_for_publish(timeout=3.0)
    client.loop_stop()
    client.disconnect()
    print(f"[CMD ENVIADO] {topic} -> {json.dumps(payload)}")
    return 0


def run_serial_bridge(serial_host: str, serial_port: int) -> int:
    print(f"[BRIDGE] Conectando a Mosquitto {BROKER_HOST}:{BROKER_PORT} y Wokwi RFC2217 {serial_host}:{serial_port}...")
    sock = socket.create_connection((serial_host, serial_port), timeout=5.0)
    sock.settimeout(0.5)

    client = make_client("wokwi_serial_bridge")

    def on_connect(c, userdata, flags, rc, *args):
        if rc == 0:
            c.subscribe(TOPIC_SP)
            c.subscribe(TOPIC_GANANCIAS)
            c.subscribe(TOPIC_MODO)
            print("[BRIDGE] Suscrito a comandos MQTT -> reenvío a Serial Wokwi activo.")

    def on_message(c, userdata, msg):
        try:
            data = json.loads(msg.payload.decode("utf-8"))
        except Exception:
            return
        cmd_line = None
        if msg.topic == TOPIC_SP and "sp_temperatura" in data and "sp_humedad" in data:
            cmd_line = f"SP {data['sp_temperatura']} {data['sp_humedad']}\n"
        elif msg.topic == TOPIC_GANANCIAS and all(k in data for k in ("kp", "ki", "kd")):
            cmd_line = f"PID {data['kp']} {data['ki']} {data['kd']}\n"
        elif msg.topic == TOPIC_MODO and "modo" in data:
            cmd_line = f"MODE {data['modo']}\n"
        if cmd_line:
            sock.sendall(cmd_line.encode("utf-8"))
            print(f"[BRIDGE MQTT->WOKWI] {cmd_line.strip()}")

    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(BROKER_HOST, BROKER_PORT, keepalive=30)
    client.loop_start()

    buf = ""
    try:
        while True:
            try:
                chunk = sock.recv(1024).decode("utf-8", errors="ignore")
                if not chunk:
                    break
                buf += chunk
                while "\n" in buf:
                    line, buf = buf.split("\n", 1)
                    m = TELEMETRIA_RE.search(line)
                    if m:
                        now = int(time.time())
                        clima = {
                            "nodo_id": "esp32_wokwi_nodo01",
                            "zona": "zona_a_central",
                            "timestamp": now,
                            "temp_aire": float(m.group("temp")),
                            "hum_aire": float(m.group("hum")),
                            "temp_suelo": float(m.group("ts")),
                            "hum_suelo": float(m.group("hs")),
                            "luz_lux": float(m.group("lux")),
                            "vpd_kpa": float(m.group("vpd")),
                            "punto_rocio": float(m.group("pr")),
                            "agua_ok": m.group("agua") == "OK",
                            "sensores_ok": True,
                        }
                        pid = {
                            "nodo_id": "esp32_wokwi_nodo01",
                            "timestamp": now,
                            "variable": "TEMPERATURA",
                            "sp_temp": float(m.group("sp_t")),
                            "sp_hum": float(m.group("sp_h")),
                            "pv_temp": float(m.group("temp")),
                            "cv_salida": float(m.group("cv")),
                            "pwm_calefactor": float(m.group("cal")),
                            "pwm_extractor": float(m.group("ext")),
                            "humidificador": m.group("hum_on") == "1",
                            "bomba_riego": m.group("bomba_on") == "1",
                            "modo": m.group("modo"),
                        }
                        client.publish(TOPIC_CLIMA, json.dumps(clima), qos=1)
                        client.publish(TOPIC_PID, json.dumps(pid), qos=1)
                        print(f"[BRIDGE WOKWI->MQTT] T={clima['temp_aire']}C HR={clima['hum_aire']}% PID={pid['cv_salida']}%")
            except socket.timeout:
                continue
    except KeyboardInterrupt:
        print("\n[BRIDGE] Detenido por el usuario.")
    finally:
        client.loop_stop()
        client.disconnect()
        sock.close()
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Verificador y puente MQTT para Simulador Wokwi")
    parser.add_argument("--verify", action="store_true", help="Verifica publicación y recepción en Mosquitto")
    parser.add_argument("--bridge", action="store_true", help="Puente Serial RFC2217 (4000) <-> Mosquitto (1883)")
    parser.add_argument("--serial-host", default="127.0.0.1", help="Host RFC2217 de Wokwi")
    parser.add_argument("--serial-port", type=int, default=4000, help="Puerto RFC2217 de Wokwi")
    parser.add_argument("--setpoint", nargs=2, type=float, metavar=("TEMP", "HUM"), help="Publica nuevos setpoints")
    parser.add_argument("--mode", choices=["AUTO", "SAFE"], help="Publica cambio de modo AUTO/SAFE")
    args = parser.parse_args()

    if args.verify:
        return verify_broker()
    if args.setpoint:
        return send_command(TOPIC_SP, {"sp_temperatura": args.setpoint[0], "sp_humedad": args.setpoint[1]})
    if args.mode:
        return send_command(TOPIC_MODO, {"modo": args.mode})
    if args.bridge:
        return run_serial_bridge(args.serial_host, args.serial_port)

    parser.print_help()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
