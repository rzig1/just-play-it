# Just Play It

A fast, keyboard-first media player for Arch Linux and KDE Plasma. libmpv does the playing; Qt 6 draws the interface.

![Now playing, with the waveform as the seek bar](docs/images/music.png)

| Library | Find anything | Inspector |
| --- | --- | --- |
| ![Library](docs/images/library.png) | ![Search palette](docs/images/palette.png) | ![Inspector](docs/images/inspector.png) |

## Documentation

- [User guide](docs/USER_GUIDE.md): pages, views, keys, settings and troubleshooting
- [Architecture](docs/ARCHITECTURE.md): how the parts fit together
- [Development](docs/DEVELOPMENT.md): building, testing and common changes

## Build and run

```sh
sudo pacman -S --needed mpv ffmpeg qt6-base qt6-declarative qt6-svg taglib cmake ninja pkgconf gcc
cmake -S . -B build -G Ninja && cmake --build build -j6
./build/just-play-it ~/Videos
```

Install it as a package, with the menu entry and file associations:

```sh
cd packaging && makepkg -si
```

## Command line

```sh
just-play-it song.flac                      # files, folders, playlists or addresses
just-play-it --shuffle ~/Music
just-play-it --mode theater film.mkv        # full, theater, mini or inspector
just-play-it -f --volume 60 film.mkv
just-play-it --hwdec vulkan-copy film.mkv   # auto-safe (default), vaapi, nvdec, no…
```

Web pages such as YouTube need the optional `yt-dlp` package.

## Keys

`Ctrl+K` or `/` finds anything. `?` lists every shortcut. Everything in that list can also be run from the palette.

## Where things live

| Path | Contents |
| --- | --- |
| `~/.config/just-play-it/config.ini` | Volume, library folders, audio device |
| `~/.config/just-play-it/streams.json`, `playlists/` | Saved streams and playlists |
| `~/.cache/just-play-it/` | Library index, thumbnails, waveforms, resume positions. Safe to delete |

## Code

| Path | Contents |
| --- | --- |
| `src/Player` | Asynchronous libmpv wrapper and queue |
| `src/MpvItem` | Video surface inside the Qt scene graph |
| `src/Library`, `Browser`, `Streams`, `Finder` | Models behind each page and the palette |
| `src/Waveform`, `Thumbs` | Low-priority ffmpeg helpers with a disk cache |
| `src/Desktop` | MPRIS2 and screen-lock inhibition |
| `ui/` | QML interface; `Main.qml` holds the command and shortcut table |

Tests open the real interface in headless KWin sessions:

```sh
cmake -S . -B build -DJPI_TESTS=ON && cmake --build build -j6 && tests/run.sh
```

GPL-3.0-or-later. The bundled Saira Semi Condensed font is under the OFL (`assets/fonts/OFL.txt`).
