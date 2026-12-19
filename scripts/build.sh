#!/usr/bin/env bash
set -e
URL=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$URL"
arduino-cli core install esp32:esp32 --additional-urls "$URL"

if [ -f libraries.txt ]; then
  while read -r lib; do
    [ -n "$lib" ] && arduino-cli lib install "$lib"
  done < libraries.txt
fi

mkdir -p firmware
for d in sketches/*/; do
  [ -d "$d" ] || continue
  n=$(basename "$d")
  fqbn=esp32:esp32:esp32
  [ -f "$d/fqbn.txt" ] && fqbn=$(tr -d '\n' < "$d/fqbn.txt")
  arduino-cli compile --fqbn "$fqbn" --output-dir "build/$n" "$d"
  cp "build/$n/$n.ino.merged.bin" "firmware/$n.bin"
done
