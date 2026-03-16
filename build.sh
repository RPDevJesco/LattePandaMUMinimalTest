#!/bin/bash
# =============================================================================
# build.sh - Build lp-efi-test using Docker
# =============================================================================
#
# Usage:
#   ./build.sh          — build BOOTX64.EFI only
#   ./build.sh image    — build BOOTX64.EFI + flashable .img
#   ./build.sh clean    — remove build/ directory

set -euo pipefail

IMAGE="lp-efi-test-builder"
TARGET="${1:-all}"

# Build the Docker image if needed
if ! docker image inspect "${IMAGE}" >/dev/null 2>&1; then
    echo "[INFO] Building Docker image..."
    docker build -t "${IMAGE}" .
else
    echo "[INFO] Using existing Docker image (run 'docker rmi ${IMAGE}' to rebuild)"
fi

echo "[INFO] Compiling (target: ${TARGET})..."
docker run --rm \
    -v "${PWD}:/src" \
    -w /src \
    "${IMAGE}" \
    make "${TARGET}"

echo ""
echo "[INFO] Output files:"
ls -lh build/
