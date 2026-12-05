#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

firmware=.pio/build/esp32dev
temporal=$(mktemp -d)
trap 'rm -rf -- "$temporal"' EXIT

docker compose build simulador
if [[ -f include/mqtt.local.h ]]; then
    docker compose run --rm -T --no-deps \
        -v "$PWD/include/mqtt.local.h:/simulador/include/mqtt.local.h:ro" \
        --entrypoint sh simulador -ec '
            pio run -e esp32dev >&2
            tar -cf - .pio/build/esp32dev/firmware.bin .pio/build/esp32dev/firmware.elf
        ' | tar -xf - -C "$temporal"
else
    docker compose run --rm -T --no-deps --entrypoint tar simulador \
        -cf - "$firmware/firmware.bin" "$firmware/firmware.elf" | tar -xf - -C "$temporal"
fi

test -s "$temporal/$firmware/firmware.bin"
test -s "$temporal/$firmware/firmware.elf"
mkdir -p "$firmware"
mv -f -- "$temporal/$firmware/firmware.bin" "$temporal/$firmware/firmware.elf" "$firmware/"
printf '%s\n' 'Firmware disponible. Ejecuta Wokwi: Start Simulator en VS Code.'
