#!/usr/bin/env bash
# Inlines the shared parts (style, scene, controls, engine) into each mockup,
# so every published page is a single self-contained HTML file.
# Usage: bash build.sh   (from anywhere)
set -euo pipefail
SRC="$(cd "$(dirname "$0")" && pwd)"
OUT="$(dirname "$SRC")"
for page in "$SRC"/page-*.html; do
  name="$(basename "$page")"; name="${name#page-}"
  awk -v dir="$SRC" '
    match($0, /@INCLUDE [A-Za-z0-9_-]+.(html|css|js)/) {
      f = substr($0, RSTART + 9, RLENGTH - 9)
      while ((getline line < (dir "/" f)) > 0) print line
      close(dir "/" f); next
    }
    { print }' "$page" > "$OUT/$name"
  echo "built $OUT/$name"
done
