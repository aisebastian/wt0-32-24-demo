#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KNOWN_COMMANDS="build-image set-target clean build flash monitor flash-monitor menuconfig shell"

APP=""
if [[ $# -ge 1 ]] && [[ ! " $KNOWN_COMMANDS " =~ " $1 " ]] \
   && [[ -f "$ROOT_DIR/apps/$1/CMakeLists.txt" ]]; then
    APP="$1"
    shift
fi

APP="${APP:-${IDF_APP:-wt0-32-24-demo}}"
APP_DIR="$ROOT_DIR/apps/$APP"
APP_CONTAINER_DIR="/project/apps/$APP"
BUILD_APP_DIR="$ROOT_DIR/build/apps/$APP"
BUILD_OUT_DIR="$ROOT_DIR/build/out/$APP"
BUILD_CACHE_DIR="$ROOT_DIR/build/.cache"
IDF_BUILD_DIR="../../build/apps/$APP"

IMAGE="${IDF_IMAGE:-wt0-32-24-idf:v5.3.2}"
ESPPORT="${ESPPORT:-/dev/ttyUSB0}"
export DOCKER_UID="${DOCKER_UID:-$(id -u)}"
export DOCKER_GID="${DOCKER_GID:-$(id -g)}"

if [[ ! -d "$APP_DIR" || ! -f "$APP_DIR/CMakeLists.txt" ]]; then
    echo "Unknown app: $APP (expected $APP_DIR/CMakeLists.txt)" >&2
    exit 1
fi

app_default_target() {
    local defaults_file="$APP_DIR/sdkconfig.defaults"
    if [[ -f "$defaults_file" ]]; then
        local target
        target="$(sed -n 's/^CONFIG_IDF_TARGET="\(.*\)"/\1/p' "$defaults_file" | head -n 1)"
        if [[ -n "$target" ]]; then
            echo "$target"
            return
        fi
    fi
    echo "esp32s2"
}

run_idf() {
    docker compose -f "$ROOT_DIR/docker-compose.yml" run --rm \
        -e ESPPORT="$ESPPORT" \
        idf bash -c "cd '$APP_CONTAINER_DIR' && $*"
}

idf_py() {
    run_idf "idf.py -B '$IDF_BUILD_DIR' $*"
}

case "${1:-shell}" in
    build-image)
        docker compose -f "$ROOT_DIR/docker-compose.yml" build
        ;;
    set-target)
        shift
        idf_py "set-target ${1:-esp32s2}"
        ;;
    clean)
        shift || true
        rm -rf "$BUILD_APP_DIR" "$BUILD_OUT_DIR" "$BUILD_CACHE_DIR" \
            "$ROOT_DIR/.cache" \
            "$APP_DIR/.cache" \
            "$APP_DIR/build" "$APP_DIR/out"

        if [[ -d "$ROOT_DIR/build/out" ]] && [[ -z "$(ls -A "$ROOT_DIR/build/out" 2>/dev/null)" ]]; then
            rmdir "$ROOT_DIR/build/out"
        fi
        if [[ -d "$ROOT_DIR/build/apps" ]] && [[ -z "$(ls -A "$ROOT_DIR/build/apps" 2>/dev/null)" ]]; then
            rmdir "$ROOT_DIR/build/apps"
        fi
        if [[ -d "$ROOT_DIR/build" ]] && [[ -z "$(ls -A "$ROOT_DIR/build" 2>/dev/null)" ]]; then
            rmdir "$ROOT_DIR/build"
        fi

        if [[ "${1:-}" == "--full" ]]; then
            rm -rf "$APP_DIR/sdkconfig" "$APP_DIR/sdkconfig.old" \
                "$APP_DIR/managed_components" "$APP_DIR/dependencies.lock"
        fi
        ;;
    build)
        if [[ ! -f "$APP_DIR/sdkconfig" ]]; then
            idf_py "set-target $(app_default_target)"
        fi
        idf_py "build"
        ;;
    flash)
        shift
        idf_py "-p $ESPPORT flash $*"
        ;;
    monitor)
        shift
        idf_py "-p $ESPPORT monitor $*"
        ;;
    flash-monitor)
        shift
        idf_py "-p $ESPPORT flash monitor $*"
        ;;
    menuconfig)
        idf_py "menuconfig"
        ;;
    shell)
        docker compose -f "$ROOT_DIR/docker-compose.yml" run --rm \
            -e ESPPORT="$ESPPORT" \
            idf bash -c "cd '$APP_CONTAINER_DIR' && exec bash"
        ;;
    *)
        idf_py "$*"
        ;;
esac
