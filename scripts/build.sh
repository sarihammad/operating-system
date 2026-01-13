#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
ESP_DIR="${BUILD_DIR}/esp"

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" \
  -DCMAKE_TOOLCHAIN_FILE="${ROOT_DIR}/toolchain/uefi-clang.cmake" \
  -DCMAKE_BUILD_TYPE=Debug

cmake --build "${BUILD_DIR}"

mkdir -p "${ESP_DIR}/EFI/BOOT"
cp "${BUILD_DIR}/BOOTX64.EFI" "${ESP_DIR}/EFI/BOOT/BOOTX64.EFI"
