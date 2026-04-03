#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SOURCE_DIR="${SOURCE_DIR:-${ROOT_DIR}/source}"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/x265_build}"
INSTALL_DIR="${INSTALL_DIR:-${ROOT_DIR}/x265_install}"
OUTPUT_ZIP="${OUTPUT_ZIP:-${ROOT_DIR}/x265_install.zip}"
MAKE_JOBS="${MAKE_JOBS:-32}"

if ! command -v cmake >/dev/null 2>&1; then
    echo "error: cmake not found in PATH"
    exit 1
fi
if ! command -v make >/dev/null 2>&1; then
    echo "error: make not found in PATH"
    exit 1
fi
if [[ ! -d "${SOURCE_DIR}" ]]; then
    echo "error: source directory not found: ${SOURCE_DIR}"
    exit 1
fi

mkdir -p "${BUILD_DIR}"
rm -rf "${INSTALL_DIR}"
mkdir -p "${INSTALL_DIR}"

cmake -S "${SOURCE_DIR}" -B "${BUILD_DIR}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DENABLE_PIC=ON \
  -DENABLE_ASSEMBLY=ON \
  -DCMAKE_VERBOSE_MAKEFILE=ON \
  -DCMAKE_C_FLAGS="${CMAKE_C_FLAGS:-} -O3 -march=armv8.2-a+sve+f64mm" \
  -DCMAKE_CXX_FLAGS="${CMAKE_CXX_FLAGS:-} -O3 -march=armv8.2-a+sve+f64mm" \
  -DHIGH_BIT_DEPTH=OFF \
  -DMAIN12=OFF \
  -DENABLE_TESTS=ON \
  -DENABLE_SHARED=ON \
  -DENABLE_LIBNUMA=OFF \
  -DCMAKE_INSTALL_PREFIX="${INSTALL_DIR}" \
  -DOPTIONAL_SVE_OPTIMIZE=ON \
  -DUSE_OPTIMAL_OPTIMIZE=ON

make -C "${BUILD_DIR}" -j "${MAKE_JOBS}"

make -C "${BUILD_DIR}" install

if [[ ! -d "${INSTALL_DIR}/include" || ! -d "${INSTALL_DIR}/lib" ]]; then
    echo "error: ${INSTALL_DIR} is missing include/ or lib/ after install"
    exit 1
fi

rm -f "${OUTPUT_ZIP}"
INSTALL_PARENT="$(cd "$(dirname "${INSTALL_DIR}")" && pwd)"
INSTALL_NAME="$(basename "${INSTALL_DIR}")"
(cd "${INSTALL_PARENT}" && cmake -E tar cf "${OUTPUT_ZIP}" --format=zip "${INSTALL_NAME}")

echo "Finished zip package: ${OUTPUT_ZIP}"
