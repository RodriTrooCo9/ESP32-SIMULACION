FROM python:3.11-slim-bookworm AS firmware

RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates curl git \
    && rm -rf /var/lib/apt/lists/* \
    && pip install --no-cache-dir platformio==6.1.18

WORKDIR /simulador
COPY platformio.ini wokwi.toml diagram*.json ./
COPY include/ include/
COPY src/ src/
COPY chips/ chips/
RUN pio run -e esp32dev -e esp32dev_i2c_custom

FROM firmware AS simulation
ARG TARGETARCH
ARG WOKWI_CLI_VERSION=v0.29.1
RUN set -eu; \
    case "$TARGETARCH" in amd64) suffix=x64 ;; arm64) suffix=arm64 ;; *) exit 1 ;; esac; \
    curl -fsSL --retry 3 "https://github.com/wokwi/wokwi-cli/releases/download/${WOKWI_CLI_VERSION}/wokwi-cli-linuxstatic-${suffix}" -o /usr/local/bin/wokwi-cli; \
    chmod 0755 /usr/local/bin/wokwi-cli; \
    wokwi-cli --version
COPY --chmod=755 scripts/run-wokwi.sh /usr/local/bin/run-wokwi
ENTRYPOINT ["run-wokwi"]
CMD ["--timeout", "60000", "--timeout-exit-code", "0"]

FROM debian:bookworm-slim AS camera
RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates curl ffmpeg \
    && rm -rf /var/lib/apt/lists/*
COPY --chmod=755 scripts/capturar-camara.sh /usr/local/bin/capturar-camara
ENTRYPOINT ["capturar-camara"]
