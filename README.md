# nsfp

A command-line player of Nintendo NES/Famicom music files (.nsf/.nsfe)

Based on the Game Music Emu library.

## Usage


```
nsfp 0.1 - NSF/NSFE player
Usage:
  ./nsfp [OPTION...] INPUT

      --input arg  Input file
  -i, --info       Only show info (default: false)
  -t, --track arg  Start playing from a specific track (default: 1)
  -s, --single     Stop after playing current track (default: false)
  -h, --help       Print this message (default: false)
```

For example, the following plays only track 3

```
$ nsfp Kirby.nes -t 3 -s
nsfp 0.1 - Simple command-line player of NSF/NSFE files
Game:      Kirby's Adventure
Author:    Hirokazu Ando, Jun Ishikawa
Copyright: 1993 HAL Laboratory, Nintendo

Kirby's Adventure: 3/57  (2:30)
...
```

When running you can also use the following key to control the player:

* <kbd>left</kbd>: Play previous track
* <kbd>right</kbd>: Play next track
* <kbd>space</kbd>: Pause/resume playing
* <kbd>q</kbd>, <kbd>ctrl</kbd>+<kbd>c</kbd>: Exit


## Dependencies

You need a C++17 compiler, CMake (3.16 or newer), pkg-config, and the
development files for [SDL 3](https://libsdl.org/),
[Game Music Emu](https://github.com/libgme/game-music-emu) and ncurses.

### Linux

On Debian 13 (trixie) / Ubuntu 25.04 or newer:

```
sudo apt-get install build-essential cmake pkg-config libsdl3-dev libgme-dev libncurses-dev
```

On Fedora:

```
sudo dnf install gcc-c++ cmake pkgconf SDL3-devel game-music-emu-devel ncurses-devel
```

On Arch Linux:

```
sudo pacman -S base-devel cmake pkgconf sdl3 libgme ncurses
```

### macOS

Install the Xcode Command Line Tools (`xcode-select --install`) and then, with
[Homebrew](https://brew.sh/):

```
brew install cmake pkgconf sdl3 game-music-emu
```

ncurses is already provided by macOS.


## Install

After cloning the repository, go to the directory and run the following to
compile and install the player:

```
make
sudo make install
```

This installs `nsfp` into `/usr/local/bin`. To install it somewhere else
without `sudo`, for example under your home directory:

```
mkdir -p build && cd build
cmake -DCMAKE_INSTALL_PREFIX=$HOME/.local ..
make install
```

### Disable ncurses

nsfp uses the `ncurses` library for key handling. You can disable it by passing
`-DCURSES=OFF` on the cmake line:

```
mkdir -p build && cd build
cmake -DCURSES=OFF ..
make
sudo make install
```

## License

Source code is released under Apache 2.0 license. Please refer to
[LICENSE](LICENSE).
