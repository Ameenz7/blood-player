#!/bin/sh
# Builds build/blood-player_VERSION_amd64.deb.
set -eu
cd "$(dirname "$0")/.."
version=$(sed -n 's/.*version: "\(.*\)".*/\1/p' player/package.blood)
root=build/deb
deb=build/blood-player_${version}_amd64.deb
tools/setup.sh
rm -rf "$root"
mkdir -p "$root/debian" "$root/DEBIAN" "$root/usr/bin" "$root/usr/lib/blood-player" "$root/usr/share/applications" \
    "$root/usr/share/icons/hicolor/scalable/apps" "$root/usr/share/doc/blood-player"

# For any 64-bit CPU, not just this one. The installed program finds wgpu-native beside itself, not in this folder.
BLOOD_CPU=generic WGPU_RPATH='$ORIGIN/../lib/blood-player' BLOOD_CC="$PWD/third_party/wgpu-native/bin/wgpu-clang" \
    blood build player.main -o "$root/usr/bin/blood-player"
strip "$root/usr/bin/blood-player"
strip --strip-unneeded -o "$root/usr/lib/blood-player/libwgpu_native.so" third_party/wgpu-native/lib/libwgpu_native.so
cp player/icon.svg "$root/usr/share/icons/hicolor/scalable/apps/blood-player.svg"
cat > "$root/usr/share/applications/blood-player.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Blood Player
Comment=Play the MP3 files in your music folder
Exec=blood-player
Icon=blood-player
Categories=AudioVideo;Audio;Player;
StartupWMClass=Blood-player
EOF
cat > "$root/usr/share/doc/blood-player/copyright" <<'EOF'
Blood Player, by Amine Zayani.

It contains wgpu-native (https://github.com/gfx-rs/wgpu-native, MIT or Apache-2.0)
and minimp3 (https://github.com/lieff/minimp3, CC0-1.0).
EOF
chmod -R u=rwX,go=rX "$root"
chmod 644 "$root/usr/lib/blood-player/libwgpu_native.so"

# dpkg-shlibdeps reads debian/control.
printf 'Source: blood-player\n\nPackage: blood-player\nArchitecture: amd64\n' > "$root/debian/control"
depends=$(cd "$root" && dpkg-shlibdeps -O -lusr/lib/blood-player usr/bin/blood-player usr/lib/blood-player/libwgpu_native.so 2>/dev/null |
    sed -n 's/^shlibs:Depends=//p')
[ -n "$depends" ] || { echo "dpkg-shlibdeps failed; is dpkg-dev installed?" >&2; exit 1; }
rm -r "$root/debian"
cat > "$root/DEBIAN/control" <<EOF
Package: blood-player
Version: $version
Architecture: amd64
Maintainer: Amine Zayani <zayaniamine39@gmail.com>
Section: sound
Priority: optional
Installed-Size: $(du -sk "$root/usr" | cut -f1)
Depends: $depends, libvulkan1, fonts-dejavu-core
Recommends: mesa-vulkan-drivers | vulkan-icd
Description: Music player with a spectrum that runs like blood
 Plays the MP3 files in ~/Music, or in the folder given to it, with search,
 shuffle and repeat. Written in Blood.
EOF
dpkg-deb --root-owner-group --build "$root" "$deb"
rm -r "$root"
