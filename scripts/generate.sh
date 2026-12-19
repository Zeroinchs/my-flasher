#!/usr/bin/env bash
set -e
opts=""; first=""
for f in firmware/*.bin; do
  [ -e "$f" ] || continue
  n=$(basename "$f" .bin)
  chip="ESP32"
  case "$n" in
    *-s3) chip="ESP32-S3" ;;
    *-c3) chip="ESP32-C3" ;;
  esac
  printf '{"name":"%s","version":"1.0.0","new_install_prompt_erase":true,"builds":[{"chipFamily":"%s","parts":[{"path":"%s","offset":0}]}]}\n' "$n" "$chip" "$f" > "manifest-$n.json"
  opts+="<option value=\"manifest-$n.json\">$n</option>"
  [ -z "$first" ] && first="manifest-$n.json"
done
[ -n "$first" ] && cp "$first" manifest.json
OPTS="$opts" perl -0pi -e 's|(<select id="fw">).*?(</select>)|$1$ENV{OPTS}$2|s' index.html
