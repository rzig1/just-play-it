# Architecture

```
 QML interface (ui/)
   │  properties, signals, invokables
 Backend singletons (src/), owned by App
   Player ── QueueModel     Library   Browser   Streams   Finder   Waveform
   │                        │ TagLib                               │ ffmpeg
   │ async commands         └ background threads                   └ low-priority process
 libmpv ── render API ── MpvItem (OpenGL surface in the Qt scene graph)
   └ PipeWire / ALSA
 Desktop: MPRIS2 and screen-lock inhibition over D-Bus
```

## Rules the code follows

1. **Nothing blocks the UI thread.** mpv is driven through async commands and observed properties. Folder walks and tag reading run on worker threads; ffmpeg runs as a separate process.
2. **mpv owns the queue.** `QueueModel` mirrors mpv's `playlist` property and changes only the rows that differ. This keeps gapless playback and prefetching in the engine.
3. **One video surface.** `MpvItem` is created once. Views only change its geometry, so switching never restarts playback.
4. **Pay only for what is on screen.** Pages load on first use, thumbnails load per visible row, and statistics are polled only while the Inspector is open.

## Startup and shutdown

`main` calls `App::prepare()` before `QGuiApplication` to select OpenGL, which mpv's render API needs. `App` then builds the backend and loads `Main.qml`.

mpv discards the video track if a file starts before a render context exists. `Player` therefore holds files back until `MpvItem` reports `renderReady()`.

The QML engine is destroyed first. The renderer shares ownership of the mpv handle, so the handle outlives the render context.

## Details worth knowing

- **`Owned` tag.** Qt prefers a default constructor over `create()` for QML singletons, which would silently build a second backend. The tag makes default construction impossible.
- **Bulk loading.** mpv limits commands in flight, so lists over 32 files are written to a temporary playlist and loaded in one command.
- **Zero-copy decoding.** `MpvItem` passes the Wayland or X11 display to mpv so VA-API surfaces can be shared with OpenGL.
- **Position updates** are limited to about ten a second.
- **Volume levelling** is `dynaudnorm` plus a limiter, on top of ReplayGain.
- **Leaving mini view** requests the window size twice, because the compositor answers a frame change with the old size.

## Cache

| In `~/.cache/just-play-it/` | |
| --- | --- |
| `library.db` | Library index; unchanged files are skipped on rescan |
| `thumbnails/`, `waveforms/` | Named by a hash of path, size and modification time |
| `resume/` | mpv's saved positions |
| `last-queue.m3u8` | Used by "Resume last queue" |
