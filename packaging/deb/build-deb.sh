#!/usr/bin/env bash
set -euo pipefail

version=$1
arch=$2
staging=$3
out=$4

repo=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

mkdir -p "$work/pkg/DEBIAN" "$work/debian" "$out"
cp -a "$staging/usr" "$work/pkg/"
install -Dm644 "$repo/LICENSE" \
    "$work/pkg/usr/share/doc/fcitx5-input-counter/copyright"

cat > "$work/debian/control" <<'EOF'
Source: fcitx5-input-counter
Section: utils
Priority: optional
Maintainer: awaae001 <awaae001@qq.com>
Standards-Version: 4.7.0
Homepage: https://github.com/awaae001/fcitx5-input-counter

Package: fcitx5-input-counter
Architecture: any
EOF

viewer="$work/pkg/usr/bin/fcitx5-input-counter-viewer"
addon=$(find "$work/pkg/usr/lib" -path '*/fcitx5/inputcounter.so' -print -quit)
shlibs=$(cd "$work" && dpkg-shlibdeps -O "$viewer" "$addon" |
    sed 's/^shlibs:Depends=//')
size=$(du -sk "$work/pkg/usr" | cut -f1)

cat > "$work/pkg/DEBIAN/control" <<EOF
Package: fcitx5-input-counter
Version: ${version}-1
Architecture: ${arch}
Maintainer: awaae001 <awaae001@qq.com>
Installed-Size: ${size}
Depends: fcitx5 (>= 5.1.13), fcitx5-modules, ${shlibs}
Section: utils
Priority: optional
Homepage: https://github.com/awaae001/fcitx5-input-counter
Description: Fcitx 5 addon that records character input statistics
 Counts committed grapheme clusters by hour in a local SQLite database
 and includes a Qt statistics viewer.
EOF

dpkg-deb --root-owner-group --build "$work/pkg" \
    "$out/fcitx5-input-counter_${version}-1_${arch}.deb"
