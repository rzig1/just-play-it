# User guide

## Getting media in

- **Drop** files, folders or links on the window. Dropping on the queue adds to it; dropping anywhere else plays now.
- **Ctrl+O** opens files, **Ctrl+Shift+O** opens a folder.
- **Command line:** `just-play-it <file|folder|playlist|address>…`
- **Library:** your XDG Music and Videos folders are indexed at start. Add others from the Library page, or with "Add to library" while browsing Folders. **F5** scans again.

Formats include MP4, MKV, WebM, AVI, MOV, FLAC, MP3, WAV, OGG, Opus and M4A, plus M3U and PLS playlists.

## Pages

| Page | Key | What it does |
| --- | --- | --- |
| Playing | `Ctrl+1` | The video, or cover and title for music |
| Library | `Ctrl+2` | Indexed music, videos and playlists, with a filter |
| Folders | `Ctrl+3` | Breadcrumb browser with the queue beside it |
| Queue | `Ctrl+4` | Reorder, remove, clear, or save as a playlist |
| Streams | `Ctrl+5` | Play or save network addresses |
| Inspector | `Ctrl+6` or `I` | Live frame rate, dropped frames, decoder, bitrate and audio output |

Playback continues while you move around. A running video shrinks into the bottom bar; click it to go back.

## View modes

| View | Key | |
| --- | --- | --- |
| Full | `Esc` | Rail, page and controls |
| Theater | `W` | Video fills the window; controls hide with the pointer |
| Mini | `Shift+M` | Small frameless window; drag to move, double-click to restore |
| Inspector | `I` | Video with live readings beside it |

`F` toggles full screen. `Esc` always undoes the last layer.

## Finding things

`Ctrl+K` or `/` searches the queue, library, current folder, streams and commands. Letters may be skipped and accents don't matter. `Enter` opens and `Ctrl+Enter` adds to the queue. You can also paste a path or an address.

## Keys

| Playback | |
| --- | --- |
| `Space`, `K` | Play or pause |
| `J` / `L`, `←` / `→` | Back or forward 5 seconds (with `Shift`: 1 minute) |
| `N` / `P` | Next or previous |
| `,` / `.` | Previous or next frame |
| `[` / `]` | Slower or faster |
| `S`, `R` | Shuffle, repeat |

| Sound and display | |
| --- | --- |
| `+` / `-` | Volume (also `↑` / `↓` on the Playing page) |
| `M` | Mute |
| `V` | Volume levelling |
| `T` | Audio track, subtitles and output device |
| `Q` | Show or hide the queue |

| In lists | |
| --- | --- |
| `Enter` or double-click | Play the row; the rest of the list follows it |
| `Shift+Enter` | Play next |
| `A` or middle-click | Add to the queue |
| `Alt+↑` / `Alt+↓` | Move a queue row (or drag its handle) |
| `Delete` | Remove a queue row or saved stream |
| `Backspace` | Up one folder |

`?` or `F1` shows the full list in the app.

## Settings

Settings are saved in `~/.config/just-play-it/config.ini` as you use the app. The hardware decoder is the one to edit by hand, with the app closed:

```ini
[video]
hwdec=auto-safe
```

Other values are `vaapi`, `nvdec`, `vulkan-copy` and `no` (software).

## Troubleshooting

- **The mini player doesn't stay on top.** Wayland leaves that to the compositor. Press `Alt+F3` and turn on "Keep Above Others".
- **The seek bar is a plain line.** Waveforms are made for local files of up to 30 minutes.
- **A YouTube link won't play.** Install `yt-dlp`.
- **Video stutters.** Open the Inspector. If the decoder says "Software", check `vainfo` and your VA-API driver (`intel-media-driver` on Intel).
- **Something in the cache looks wrong.** Close the app and delete `~/.cache/just-play-it/`. This also forgets resume positions and the last queue.
- **Long items resume where you left them.** This applies to anything over 10 minutes.
