#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build-coverage"
REPORT_DIR="${ROOT_DIR}/coverage-report"

if ! command -v lcov >/dev/null 2>&1; then
    echo "Installing lcov..."
    sudo apt-get install -y lcov
fi

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -DENABLE_COVERAGE=ON
cmake --build "${BUILD_DIR}"

lcov --zerocounters --directory "${BUILD_DIR}"

ctest --test-dir "${BUILD_DIR}" --output-on-failure

mkdir -p "${REPORT_DIR}"

lcov \
    --capture \
    --directory "${BUILD_DIR}" \
    --base-directory "${ROOT_DIR}" \
    --output-file "${REPORT_DIR}/coverage.info" \
    --ignore-errors mismatch

lcov \
    --remove "${REPORT_DIR}/coverage.info" \
    "${ROOT_DIR}/test/*" \
    "${ROOT_DIR}/build*/*" \
    "*/_deps/*" \
    "/usr/*" \
    --output-file "${REPORT_DIR}/coverage_filtered.info" \
    --ignore-errors unused

genhtml \
    "${REPORT_DIR}/coverage_filtered.info" \
    --output-directory "${REPORT_DIR}/html" \
    --ignore-errors inconsistent

lcov \
    --summary "${REPORT_DIR}/coverage_filtered.info"

echo "Coverage reports generated:"
echo "  Info: ${REPORT_DIR}/coverage_filtered.info"
echo "  HTML: ${REPORT_DIR}/html/index.html"
