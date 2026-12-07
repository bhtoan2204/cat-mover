#!/usr/bin/env bash
# Rebuild resources/cats/*.gif from the source videos on Wikimedia Commons (see CREDITS.md).
# Needs ffmpeg and curl.   Usage: tools/make_cat_gifs.sh [workdir]
set -euo pipefail
WORK="${1:-$(mktemp -d)}"
OUT="$(cd "$(dirname "$0")/.." && pwd)/resources/cats"
BASE=https://upload.wikimedia.org/wikipedia/commons

conv() {  # src start duration out
  local vf="fps=10,scale=420:-1:flags=lanczos"
  ffmpeg -hide_banner -loglevel error -y -ss "$2" -t "$3" -i "$1" -vf "$vf,palettegen=stats_mode=diff:max_colors=64" "$WORK/pal.png"
  ffmpeg -hide_banner -loglevel error -y -ss "$2" -t "$3" -i "$1" -i "$WORK/pal.png" \
    -lavfi "$vf [x]; [x][1:v] paletteuse=dither=bayer:bayer_scale=5:diff_mode=rectangle" -loop 0 "$4"
}

curl -sSL -o "$WORK/drink.ogv"  "$BASE/8/8b/Black_and_white_cat_drinks_from_a_puddle.ogv"
curl -sSL -o "$WORK/yawn.ogv"   "$BASE/5/54/Yawning_kitten.ogv"
curl -sSL -o "$WORK/bamboo.webm" "$BASE/6/6f/Kitten_jumping_on_bamboo_mat.webm"
conv "$WORK/drink.ogv"   1.8 3.2 "$OUT/drink.gif"
conv "$WORK/yawn.ogv"    2.0 3.2 "$OUT/yawn.gif"
conv "$WORK/bamboo.webm" 0.0 3.2 "$OUT/groom.gif"
