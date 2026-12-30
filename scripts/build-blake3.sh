#!/usr/bin/env bash
# Builds the official BLAKE3 C library from its pinned release, for Linux distributions that do not
# package it (Windows takes it from the MSYS2 repositories, see build-windows.sh).
#
# Environment overrides:  PREFIX  install prefix (default /usr/local, with sudo)
set -euo pipefail

VERSION=1.8.2
SHA256=6b51aefe515969785da02e87befafc7fdc7a065cd3458cf1141f29267749e81f
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORK="${HERE}/../third_party"
TARBALL="BLAKE3-${VERSION}.tar.gz"
URL="https://github.com/BLAKE3-team/BLAKE3/archive/refs/tags/${VERSION}.tar.gz"

SUDO=""
if [ -z "${PREFIX:-}" ]; then
  PREFIX=/usr/local
  SUDO=sudo
fi

mkdir -p "${WORK}"
cd "${WORK}"
if [ ! -f "${TARBALL}" ]; then
  echo ">> Downloading ${URL}"
  curl -fL --retry 3 -o "${TARBALL}" "${URL}"
fi
echo "${SHA256}  ${TARBALL}" | sha256sum -c -

rm -rf "BLAKE3-${VERSION}"
tar -xzf "${TARBALL}"
cmake -S "BLAKE3-${VERSION}/c" -B "BLAKE3-${VERSION}/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="${PREFIX}" -DBUILD_SHARED_LIBS=OFF -DCMAKE_POSITION_INDEPENDENT_CODE=ON
cmake --build "BLAKE3-${VERSION}/build"
${SUDO} cmake --install "BLAKE3-${VERSION}/build"
echo ">> BLAKE3 ${VERSION} installed in ${PREFIX}"
