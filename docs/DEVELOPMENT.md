# Development

## Build

```sh
cmake -S . -B build -G Ninja -DJPI_TESTS=ON
cmake --build build -j6
cmake --build build --target all_qmllint   # QML checks
```

For a debug build, use a second directory with `-DCMAKE_BUILD_TYPE=Debug`.

## Test

```sh
tests/run.sh                                  # everything
GROUPS_ONLY="music queue" tests/run.sh        # some groups
VERBOSE=1 tests/run.sh build /tmp/shots       # logs, and screenshots of each view
```

The script generates its own media, then runs each group in a separate headless KWin session with throwaway settings, four at a time. Your configuration is not touched and the volume is zero. It needs `kwin`, `dbus` and `ffmpeg`.

| Group | Covers |
| --- | --- |
| `helpers` | Paths, time formatting, fuzzy matching |
| `music`, `formats`, `video` | Playback, keys, nine formats, picture output, Inspector |
| `modes`, `navigation` | View modes, pages, palette, typing against shortcuts |
| `queue`, `mpris` | 3,000-item queue, reordering, playlists, errors, media controls |

Not covered: live network streams, Vulkan decoding and X11.

## Common changes

- **Add a command or shortcut:** add one row to `commands` in `ui/Main.qml`. The shortcut, palette entry and shortcut sheet all come from it.
- **Add an icon:** add an SVG path on a 24-unit grid to `ui/Icon.qml`.
- **Change colours or sizes:** edit `ui/Theme.qml`.
- **Add a file type:** extend the lists in `src/Paths.cpp`, and `MimeType` in `packaging/just-play-it.desktop`.
- **Add a backend singleton:** use `JPI_SINGLETON`, take `Owned` in the constructor, add it to `App` and list it in `CMakeLists.txt`.

## Release

1. Update the version in `CMakeLists.txt` and `packaging/PKGBUILD`.
2. Run the tests, then `makepkg -f` in `packaging/`.
3. To publish, point `source=()` in the PKGBUILD at a release tarball with its checksum.
