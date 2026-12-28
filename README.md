# Blood Player

A native music player for Linux, written in [Blood](https://blood-lang.org/) 0.0.26. It plays the MP3
files in a folder, with search, shuffle, repeat and a spectrum that runs down the window like blood.

## Install

For Debian 13, Ubuntu 24.04 and later, on 64-bit Intel and AMD. Download the `.deb` from the
[latest release](https://github.com/Ameenz7/blood-player/releases/latest), then:

```sh
sudo apt install ./blood-player_*_amd64.deb
```

The window's own top bar needs X11. On Wayland it cannot move the window, and has no buttons.

## Build

You need Clang 19, a Vulkan driver, and the development packages for ALSA, Wayland, Xlib, XCB, xkbcommon, FreeType, HarfBuzz
and Fontconfig.

```sh
tools/setup.sh      # fetches wgpu-native into third_party/, for the window
mkdir -p build
export BLOOD_CC=$PWD/third_party/wgpu-native/bin/wgpu-clang
blood build player.main -o build/blood-player
blood test
```

The program finds wgpu-native in this folder, so build it again if you move the folder.
`tools/deb.sh` builds the Debian package.

## Use

```sh
blood-player            # plays ~/Music
blood-player FOLDER
```

| Key | |
|---|---|
| Space | play or pause |
| Left, Right | 5 seconds back or forward |
| Up, Down | volume |
| N, P | next, previous |
| S, R, M | shuffle, repeat, mute |
| Ctrl-F, Escape | search, and leave it |

## Packages

| Package | What it does |
|---|---|
| `sound` | The two interfaces the engine uses: `Source` for decoders, `Output` for audio systems |
| `mp3` | A `Source`: [minimp3](https://github.com/lieff/minimp3), through a small C file |
| `alsa` | An `Output`: ALSA, called directly |
| `engine` | Plays songs, on a decoder thread and a playback thread with a lock-free ring buffer between them |
| `spectrum` | Turns the samples heard last into bars, with an FFT |
| `library` | Finds the songs in a folder |
| `queue` | Which song comes next, with shuffle and repeat |
| `frame` | Takes the desktop's title bar off the window, so that the player can draw its own (X11) |
| `player` | The window, and the program that puts all of this together |
| `demo` | The engine on the command line, for testing |

Another audio system, such as PipeWire, is a new package with a `layer` for `sound.Output`. Only the program's `main`
names the one to use.
