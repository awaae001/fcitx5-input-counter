#!/usr/bin/env bash
set -euo pipefail

version=$1
out=$2

repo=$(cd "$(dirname "$0")/../.." && pwd)
build=/tmp/fcitx5-input-counter-build
stage=/tmp/fcitx5-input-counter-stage
workdir=/home/builder/pkg

cxx_flags=()
if [ "$(uname -m)" = x86_64 ]; then
    cxx_flags=(-DCMAKE_CXX_FLAGS="-march=x86-64 -mtune=generic")
fi

cmake -S "$repo" -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DBUILD_TESTING=OFF \
    "${cxx_flags[@]}"
cmake --build "$build"
rm -rf "$stage"
DESTDIR="$stage" cmake --install "$build"
install -Dm644 "$repo/LICENSE" \
    "$stage/usr/share/licenses/fcitx5-input-counter/LICENSE"

id builder >/dev/null 2>&1 || useradd -m builder
rm -rf "$workdir"
mkdir -p "$workdir" "$out"

cat > "$workdir/PKGBUILD" <<EOF
pkgname=fcitx5-input-counter
pkgver=${version}
pkgrel=1
pkgdesc='Fcitx 5 addon that records character input statistics'
arch=('x86_64' 'aarch64')
url='https://github.com/awaae001/fcitx5-input-counter'
license=('MIT')
depends=(
    'fcitx5>=5.1.13'
    'glibc'
    'hicolor-icon-theme'
    'icu'
    'libgcc'
    'libstdc++'
    'qt6-base'
    'sqlite'
)
options=(!debug)
source=()
sha256sums=()

package() {
    cp -a '${stage}/.' "\$pkgdir/"
}
EOF

chown -R builder:builder /home/builder
su - builder -c "cd '$workdir' && makepkg -f"
cp "$workdir"/*.pkg.tar.* "$out/"
