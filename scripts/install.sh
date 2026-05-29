#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
LIB_DIR="${ROOT_DIR}/lib"
CC_BIN="${CC:-cc}"

log() {
  printf '[install] %s\n' "$*"
}

require_tool() {
  if ! command -v "$1" >/dev/null 2>&1; then
    log "missing required tool: $1"
    exit 1
  fi
}

jobs() {
  if command -v nproc >/dev/null 2>&1; then
    nproc
  else
    getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1
  fi
}

log "checking required tools"
require_tool cmake
require_tool "${CC_BIN}"

log "configuring and building winrun and libwinapi.so"
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}"
cmake --build "${BUILD_DIR}" -j"$(jobs)"

if [[ ! -f "${LIB_DIR}/libwinapi.so" ]]; then
  log "lib/libwinapi.so was not produced"
  exit 1
fi

log "checking libwinapi.so for unresolved symbols"
ldd -r "${LIB_DIR}/libwinapi.so" >/dev/null
log "libwinapi.so symbol check passed"

log "done"
log "run: WINRUN_DEBUG=1 ${BUILD_DIR}/winrun path/to/program.exe"
