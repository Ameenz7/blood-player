#!/bin/sh
# Fetches the prebuilt wgpu-native that Blood's `ui` package draws with on Linux.
# It stays in third_party/, so nothing is installed on the system.
set -eu
version=v29.0.1.1
sha256=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
root=$(cd "$(dirname "$0")/.." && pwd)
dest="$root/third_party/wgpu-native"

# The C compiler for `blood build`, through BLOOD_CC. Blood lets a package read headers outside itself only
# from the system and from the `include` beside the compiler's `bin`, so the wrapper lives in this prefix.
# Blood recognises it by the "clang" in its name. Linker flags would turn a bare `-v` into a link.
write_compiler() {
    mkdir -p "$dest/bin"
    cat > "$dest/bin/wgpu-clang" <<'SH'
#!/bin/sh
prefix=$(cd "$(/usr/bin/dirname "$0")/.." && pwd)
[ "$*" = "-v" ] && exec /usr/bin/clang -v
exec /usr/bin/clang -DUI_LINUX_HAS_WGPU=1 -I"$prefix/include" -L"$prefix/lib" -Wl,-rpath,"${WGPU_RPATH:-$prefix/lib}" "$@"
SH
    chmod +x "$dest/bin/wgpu-clang"
}

if [ -f "$dest/$version" ]; then write_compiler; exit 0; fi
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
curl -fsSL -o "$tmp/wgpu.zip" \
    "https://github.com/gfx-rs/wgpu-native/releases/download/$version/wgpu-linux-x86_64-release.zip"
echo "$sha256  $tmp/wgpu.zip" | sha256sum -c -
rm -rf "$dest"
mkdir -p "$dest"
unzip -q "$tmp/wgpu.zip" -d "$dest"
touch "$dest/$version"
write_compiler
