# ESP-IDF toolchain, idf.py, esptool, and cross-compilers for ESP32.
# https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/tools/idf-docker-image.html
ARG IDF_VERSION=v5.3.2
FROM espressif/idf:${IDF_VERSION}

LABEL org.opencontainers.image.description="Build and flash environment for wt0-32-24"

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        git \
        usbutils \
        udev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /project

ENV ESPPORT=/dev/ttyUSB0
