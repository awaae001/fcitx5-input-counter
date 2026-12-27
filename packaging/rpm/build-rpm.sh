#!/usr/bin/env bash
set -euo pipefail

version=$1
out=$2

repo=$(cd "$(dirname "$0")/../.." && pwd)
build=/tmp/fcitx5-input-counter-build
stage=/tmp/fcitx5-input-counter-stage
topdir=/home/builder/rpmbuild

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
rm -rf "$topdir"
mkdir -p "$topdir"/{BUILD,RPMS,SOURCES,SPECS,SRPMS} "$out"

files=$(
    cd "$stage"
    find . -mindepth 1 -type d -printf 'dir /%P\n'
    find . -mindepth 1 ! -type d ! -path './usr/share/licenses/*' \
        -printf 'file /%P\n' |
        sed 's/^file //'
)
files=$(printf '%s\n' "$files" | sed 's/^dir /%dir /' | sort)

spec="$topdir/SPECS/fcitx5-input-counter.spec"
cat > "$spec" <<EOF
%global debug_package %{nil}

Name: fcitx5-input-counter
Version: ${version}
Release: 1
Summary: Fcitx 5 addon that records character input statistics
License: MIT
URL: https://github.com/awaae001/fcitx5-input-counter
Requires: fcitx5 >= 5.1.13
Requires: hicolor-icon-theme

%description
Counts committed grapheme clusters by hour in a local SQLite database
and includes a Qt statistics viewer.

%prep
%build
%install
cp -a '${stage}/.' %{buildroot}/

%files
%license /usr/share/licenses/fcitx5-input-counter/LICENSE
${files}
EOF

chown -R builder:builder /home/builder
su - builder -c "rpmbuild --define '_topdir $topdir' -bb '$spec'"
cp "$topdir"/RPMS/*/*.rpm "$out/"
