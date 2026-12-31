#!/usr/bin/env bash
# Runs the interface tests in parallel, each group in its own headless KWin session with throwaway settings.
# Usage: tests/run.sh [build-dir] [screenshot-dir]
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
bin=$(realpath "${1:-$root/build}")/jpi-tests
shots=${2:-}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export JPI_TEST_MEDIA=$work/media JPI_TEST_SHOTS=
[ -n "$shots" ] && mkdir -p "$shots" && JPI_TEST_SHOTS=$(realpath "$shots")

m=$JPI_TEST_MEDIA
mkdir -p "$m"/{music,video,formats}
ff() { ffmpeg -nostdin -v error -y "$@"; }
song() { # name title frequency
  ff -f lavfi -i "aevalsrc=0.5*sin(2*PI*$3*t)*(0.35+0.65*abs(sin(t*0.9)))*(0.5+0.5*abs(sin(t*7))):d=40" \
     -i "$work/cover.jpg" -map 0:a -map 1:v -c:v copy -disposition:v attached_pic -metadata title="$2" -metadata artist="Test Artist" -metadata album="Fixtures" "$m/music/$1.flac"
}
ff -f lavfi -i "gradients=s=600x600:c0=0x0A9BB0:c1=0xD96C3B:x0=0:y0=0:x1=600:y1=600:d=1" -frames:v 1 "$work/cover.jpg"
song "01 Night Drive" "Night Drive" 220 & song "02 Glass Rivers" "Glass Rivers" 330 & song "03 Low Tide" "Low Tide" 165 &
ff -f lavfi -i testsrc2=s=1920x1080:r=60:d=30 -f lavfi -i sine=d=30 -c:v libx264 -preset ultrafast -pix_fmt yuv420p -c:a aac "$m/video/Harbour at dawn.mp4" &
v="-f lavfi -i testsrc2=s=640x360:r=30:d=6 -f lavfi -i sine=d=6"
for e in mp4 mkv avi; do ff $v -c:v libx264 -preset ultrafast -pix_fmt yuv420p "$m/formats/clip.$e" & done
ff $v -c:v libvpx -deadline realtime -cpu-used 8 "$m/formats/clip.webm" &
for e in flac mp3 wav ogg opus; do ff -f lavfi -i sine=d=6 "$m/formats/tone.$e" & done
wait

groups=(helpers music formats video modes navigation queue mpris)
[ -n "${GROUPS_ONLY:-}" ] && read -ra groups <<<"$GROUPS_ONLY"
run() {
  local g=$1 home=$work/$1
  mkdir -p "$home"/{config,cache,run,Music}; chmod 700 "$home/run"
  # The user's PipeWire socket is linked in; volume starts at zero so tests stay silent.
  ln -s "$XDG_RUNTIME_DIR"/pipewire-0 "$home/run/" 2>/dev/null
  mkdir -p "$home/config/just-play-it"; printf '[audio]\nvolume=0\n' >"$home/config/just-play-it/config.ini"
  printf 'XDG_MUSIC_DIR="%s/Music"\nXDG_VIDEOS_DIR="%s/Music"\n' "$home" "$home" >"$home/config/user-dirs.dirs"
  env -u WAYLAND_DISPLAY -u DISPLAY XDG_CONFIG_HOME="$home/config" XDG_CACHE_HOME="$home/cache" XDG_RUNTIME_DIR="$home/run" \
    timeout "${LIMIT:-60}" dbus-run-session -- kwin_wayland --virtual --width 1600 --height 900 --no-lockscreen --no-global-shortcuts \
    --exit-with-session "'$home/go'" >"$home/kwin.log" 2>&1
}
for g in "${groups[@]}"; do
  mkdir -p "$work/$g"
  printf '#!/bin/sh\nexport QT_QPA_PLATFORM=wayland\n"%s" %s >"%s/log" 2>&1\necho $? >"%s/code"\n' "$bin" "$g" "$work/$g" "$work/$g" >"$work/$g/go"
  chmod +x "$work/$g/go"
done
printf '%s\n' "${groups[@]}" | { while read -r g; do while [ "$(jobs -rp | wc -l)" -ge 4 ]; do wait -n; done; run "$g" & done; wait; }
failed=0
for g in "${groups[@]}"; do
  code=$(cat "$work/$g/code" 2>/dev/null || echo "no result")
  if [ "$code" = 0 ]; then echo "ok    $g"; else echo "FAIL  $g ($code)"; failed=1; fi
  if [ "$code" != 0 ] || [ -n "${VERBOSE:-}" ]; then grep -vE '^(PASS|Totals|\*|Config)' "$work/$g/log" 2>/dev/null | head -30; [ "$code" = "no result" ] && tail -15 "$work/$g/kwin.log"; fi
done
exit $failed
