#!/usr/bin/env bash
set -euo pipefail

IMAGE="cymra-linux-build"
PRESET="${1:-linux-debug}"

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

echo "Building Cymra for Linux: ${PRESET}"

docker run --rm \
    -v "${SCRIPT_DIR}:/workspace" \
    -w /workspace \
    "${IMAGE}" \
    bash -c "
        cmake --preset '${PRESET}' &&
        cmake --build --preset '${PRESET}' &&
        ctest --test-dir 'builds/linux/${PRESET#linux-}' --output-on-failure
    "

echo "Linux build completed."