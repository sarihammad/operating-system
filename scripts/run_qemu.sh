#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
ESP_DIR="${BUILD_DIR}/esp"

if [[ -z "${OVMF_CODE:-}" || -z "${OVMF_VARS:-}" ]]; then
  echo "Set OVMF_CODE and OVMF_VARS to your OVMF firmware paths." >&2
  echo "Example: export OVMF_CODE=/path/to/OVMF_CODE.fd" >&2
  echo "         export OVMF_VARS=/path/to/OVMF_VARS.fd" >&2
  exit 1
fi

qemu-system-x86_64 \
  -machine q35 \
  -m 256M \
  -drive if=pflash,format=raw,readonly=on,file="${OVMF_CODE}" \
  -drive if=pflash,format=raw,file="${OVMF_VARS}" \
  -drive format=raw,file=fat:rw:"${ESP_DIR}" \
  -serial stdio \
  -display none
