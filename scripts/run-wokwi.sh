#!/bin/sh
set -eu

if [ -z "${WOKWI_CLI_TOKEN:-}" ]; then
    echo "Define WOKWI_CLI_TOKEN para iniciar la simulación con Wokwi CLI." >&2
    exit 2
fi

exec wokwi-cli . "$@"
