#!/bin/sh
set -eu

if [ "$#" -ne 2 ]; then
    echo "Uso: capturar-camara ID {HOJA_FOLLAJE|TRAMPA_AMARILLA}" >&2
    exit 2
fi
case "$2" in
    HOJA_FOLLAJE|TRAMPA_AMARILLA) ;;
    *) echo "Tipo de imagen inválido: $2" >&2; exit 2 ;;
esac
: "${CAMARA_FUENTE:?Define CAMARA_FUENTE con la URL o dispositivo de la cámara}"
: "${VISION_API_KEY:?Define VISION_API_KEY con la clave del backend}"

temporal=$(mktemp -d)
trap 'rm -rf -- "$temporal"' EXIT

case "$CAMARA_FUENTE" in
    rtsp://*) set -- "$@" -rtsp_transport tcp ;;
    /dev/video*) set -- "$@" -f v4l2 ;;
esac
id=$1
tipo=$2
shift 2

if ! timeout 20 ffmpeg -nostdin -loglevel error "$@" -i "$CAMARA_FUENTE" \
    -frames:v 1 -c:v mjpeg -threads 1 -q:v 3 "$temporal/captura.jpg" 2>/dev/null ||
    [ ! -s "$temporal/captura.jpg" ]; then
    echo "No se pudo capturar un fotograma. Revisa la fuente, la red y el acceso a la cámara." >&2
    exit 1
fi

curl --silent --show-error --fail-with-body --max-time 60 \
    --header "X-API-Key: $VISION_API_KEY" \
    --form "imagen=@$temporal/captura.jpg;type=image/jpeg" \
    --form-string "nodo_camara=$id" \
    --form-string "tipo_origen=$tipo" \
    "${VISION_API_BASE%/}/vision/inferir"
