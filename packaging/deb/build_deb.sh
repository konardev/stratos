#!/usr/bin/env bash
set -euo pipefail
# Build an installable Debian/Ubuntu .deb package containing stratos, stratos-core,
# libstratos.so, libstratos_core.so, C11/C++20 headers, CMake config, and pkg-config files.
# Usage: build_deb.sh <version> <arch: amd64|arm64> <stage_dir> <out_deb>

VER="${1#v}"
ARCH="$2"
STAGE="$3"
OUT_DEB="$4"

if [ "$ARCH" = "arm64" ]; then
  MULTIARCH="aarch64-linux-gnu"
else
  MULTIARCH="x86_64-linux-gnu"
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

ROOT="$WORK/pkg"
mkdir -p \
  "$ROOT/DEBIAN" \
  "$ROOT/usr/bin" \
  "$ROOT/usr/include" \
  "$ROOT/usr/lib/$MULTIARCH/pkgconfig" \
  "$ROOT/usr/lib/$MULTIARCH/cmake/Stratos" \
  "$ROOT/usr/share/doc/stratos"

install -m 0755 "$STAGE/stratos" "$ROOT/usr/bin/stratos"
install -m 0755 "$STAGE/stratos-core" "$ROOT/usr/bin/stratos-core"
install -m 0644 "$STAGE/libstratos.so" "$ROOT/usr/lib/$MULTIARCH/libstratos.so"
install -m 0644 "$STAGE/libstratos_core.so" "$ROOT/usr/lib/$MULTIARCH/libstratos_core.so"
install -m 0644 "$STAGE/stratos.h" "$ROOT/usr/include/stratos.h"
install -m 0644 "$STAGE/stratos_core.h" "$ROOT/usr/include/stratos_core.h"
install -m 0644 "$STAGE/stratos.hpp" "$ROOT/usr/include/stratos.hpp"
install -m 0644 "$STAGE/StratosConfig.cmake" "$ROOT/usr/lib/$MULTIARCH/cmake/Stratos/StratosConfig.cmake"
install -m 0644 "$STAGE/LICENSE" "$ROOT/usr/share/doc/stratos/copyright"
install -m 0644 "$STAGE/README.md" "$ROOT/usr/share/doc/stratos/README.md"

sed -e "s|@PREFIX@|/usr|g" -e "s|\${exec_prefix}/lib|\${exec_prefix}/lib/$MULTIARCH|g" -e "s|@VERSION@|$VER|g" \
  packaging/stratos.pc.in > "$ROOT/usr/lib/$MULTIARCH/pkgconfig/stratos.pc"
sed -e "s|@PREFIX@|/usr|g" -e "s|\${exec_prefix}/lib|\${exec_prefix}/lib/$MULTIARCH|g" -e "s|@VERSION@|$VER|g" \
  packaging/stratos_core.pc.in > "$ROOT/usr/lib/$MULTIARCH/pkgconfig/stratos_core.pc"

INSTALLED_KB="$(du -sk "$ROOT/usr" | awk '{print $1}')"
cat > "$ROOT/DEBIAN/control" <<EOF
Package: stratos
Version: ${VER}
Section: utils
Priority: optional
Architecture: ${ARCH}
Installed-Size: ${INSTALLED_KB}
Maintainer: STRATOS Contributors <https://github.com/konardev/stratos>
Homepage: https://github.com/konardev/stratos
Description: Pure-Blood zero-unsafe lossless compression CLI & C11 library (Full + Core tiers)
 STRATOS replaces LZ4, Zstd, and libbsc with a single memory-safe pure-Blood
 engine (zero unsafe, zero external C dependencies). Includes both the flagship
 stratos / libstratos (Full tier) and lean stratos-core / libstratos_core (Core tier),
 C11 ABI v1.3 headers, C++20 RAII header, CMake config, and pkg-config files.
EOF

cat > "$ROOT/DEBIAN/triggers" <<'EOF'
activate-noawait ldconfig
EOF

dpkg-deb --build --root-owner-group "$ROOT" "$OUT_DEB"
dpkg-deb -I "$OUT_DEB"
