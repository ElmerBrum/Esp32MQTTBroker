#!/usr/bin/env bash
set -euo pipefail

# Script de automacao (setup, compilacao, upload e monitor serial)
# para a placa Guition JC4827W543 (ESP32-S3, Display 4.3" 480x272 NV3041A QSPI).
#
# Uso:
#   ./scripts/build.sh setup
#   ./scripts/build.sh compile
#   ./scripts/build.sh all
#   ./scripts/build.sh all -p /dev/ttyACM0
#   ./scripts/build.sh monitor -p /dev/ttyACM0
#   ./scripts/build.sh clean
#
# Nota sobre Flash de 16 MB:
#   O FQBN padrao utiliza FlashSize=4M por compatibilidade ampla.
#   Em variantes JC4827W543 com 16 MB de Flash, voce pode sobrescrever com:
#     -f "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=huge_app,CDCOnBoot=cdc"

export PATH="${HOME}/.local/bin:${PATH}"

ACTION="${1:-compile}"
if [[ $# -gt 0 ]]; then
  shift
fi

PORT=""
FQBN="esp32:esp32:esp32s3:PSRAM=opi,FlashSize=4M,PartitionScheme=huge_app,CDCOnBoot=cdc"
BAUD="115200"

while [[ $# -gt 0 ]]; do
  case "$1" in
    -p|--port)
      PORT="$2"
      shift 2
      ;;
    -f|--fqbn)
      FQBN="$2"
      shift 2
      ;;
    -b|--baud)
      BAUD="$2"
      shift 2
      ;;
    *)
      echo "[ERRO] Argumento desconhecido: $1" >&2
      echo "Uso: $0 {setup|compile|upload|monitor|all|clean} [-p PORT] [-f FQBN] [-b BAUD]" >&2
      exit 1
      ;;
  esac
done

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
SKETCH_DIR="${REPO_ROOT}/firmware/central_hub"
BUILD_DIR="${REPO_ROOT}/build"
SECRETS_FILE="${SKETCH_DIR}/secrets.h"
SECRETS_EXAMPLE="${SKETCH_DIR}/secrets.h.example"

ESP32_BOARD_URL="https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json"
REQUIRED_LIBRARIES=(
  "GFX Library for Arduino"
  "PicoMQTT"
  "ArduinoJson"
)

check_arduino_cli() {
  if ! command -v arduino-cli >/dev/null 2>&1; then
    echo "[ERRO] 'arduino-cli' nao encontrado no PATH." >&2
    echo "Instale em ~/.local/bin via https://arduino.github.io/arduino-cli/latest/installation/" >&2
    exit 1
  fi
}

check_secrets() {
  if [[ ! -f "${SECRETS_FILE}" ]]; then
    echo "[ERRO] Arquivo de credenciais nao encontrado: ${SECRETS_FILE}" >&2
    echo "Execute: cp \"${SECRETS_EXAMPLE}\" \"${SECRETS_FILE}\" e preencha suas credenciais Wi-Fi/MQTT." >&2
    exit 1
  fi
}

check_port() {
  if [[ -z "${PORT}" ]]; then
    shopt -s nullglob
    local detected_ports=(/dev/ttyACM* /dev/ttyUSB*)
    shopt -u nullglob

    if [[ ${#detected_ports[@]} -eq 1 ]]; then
      PORT="${detected_ports[0]}"
      echo "Porta serial detectada automaticamente: ${PORT}"
      return 0
    fi

    echo "[ERRO] Informe a porta serial com -p (ex.: -p /dev/ttyACM0 ou -p /dev/ttyUSB0)." >&2
    echo "Portas detectadas pelo arduino-cli:" >&2
    arduino-cli board list >&2 || true
    echo "Dica WSL2: verifique se a placa foi anexada com '.\\scripts\\wsl-usb.ps1 -Action attach' no Windows." >&2
    exit 1
  fi
}

do_setup() {
  check_arduino_cli
  echo "=== Configurando ambiente Arduino SDK (ESP32-S3 + Bibliotecas) ==="
  arduino-cli core update-index --additional-urls "${ESP32_BOARD_URL}"
  arduino-cli core install esp32:esp32 --additional-urls "${ESP32_BOARD_URL}"
  arduino-cli lib update-index
  for lib in "${REQUIRED_LIBRARIES[@]}"; do
    echo ">> Instalando biblioteca: ${lib}"
    arduino-cli lib install "${lib}"
  done
  echo "=== Setup concluido com sucesso! ==="
}

do_compile() {
  check_arduino_cli
  check_secrets
  mkdir -p "${BUILD_DIR}"
  echo "=== Compilando firmware para ${FQBN} ==="
  arduino-cli compile \
    --fqbn "${FQBN}" \
    --warnings default \
    --output-dir "${BUILD_DIR}" \
    "${SKETCH_DIR}"
  echo "=== Compilacao concluida! Artefatos em: ${BUILD_DIR} ==="
}

do_upload() {
  check_arduino_cli
  check_port
  if [[ ! -d "${BUILD_DIR}" ]] || [[ -z "$(ls -A "${BUILD_DIR}" 2>/dev/null)" ]]; then
    echo "[AVISO] Diretorio de build vazio; compilando antes do upload..."
    do_compile
  fi
  echo "=== Gravando firmware no JC4827W543 (${PORT}) ==="
  echo "Dica ESP32-S3: se o USB CDC nativo nao reiniciar automaticamente, segure BOOT, aperte RST e solte BOOT."
  arduino-cli upload \
    -p "${PORT}" \
    --fqbn "${FQBN}" \
    --input-dir "${BUILD_DIR}" \
    "${SKETCH_DIR}"
  echo "=== Upload concluido com sucesso! ==="
}

do_monitor() {
  check_arduino_cli
  check_port
  echo "=== Abrindo Monitor Serial (${PORT} @ ${BAUD} bps) ==="
  arduino-cli monitor -p "${PORT}" --config "baudrate=${BAUD}"
}

do_clean() {
  if [[ -d "${BUILD_DIR}" ]]; then
    rm -rf "${BUILD_DIR}"
    echo "Diretorio de build removido: ${BUILD_DIR}"
  else
    echo "Nada para limpar (${BUILD_DIR} nao existe)."
  fi
}

case "${ACTION}" in
  setup)   do_setup ;;
  compile) do_compile ;;
  upload)  do_upload ;;
  monitor) do_monitor ;;
  all)     do_compile && do_upload ;;
  clean)   do_clean ;;
  *)
    echo "Uso: $0 {setup|compile|upload|monitor|all|clean} [-p PORT] [-f FQBN] [-b BAUD]" >&2
    exit 1
    ;;
esac
