#!/usr/bin/env bash
set -euo pipefail
umask 077
if (( $# < 2 )); then
  echo 'Usage: build.sh VITA_APP_DIR MGS3D_IMAGE [OUT_DIR]' >&2
  exit 2
fi
repo=$(cd "$(dirname "$0")/.." && pwd)
app=$1 image=$2
out=${3:-"${XDG_STATE_HOME:-$HOME/.local/state}/mgs3cw/release"}
: "${VITASDK:=/usr/local/vitasdk}"
export VITASDK PATH="$VITASDK/bin:$PATH"
work=$(mktemp -d "${TMPDIR:-/tmp}/mgs3cw-build.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$out"
cp -r "$repo/plugin" "$repo/tools" "$work/"
py() { python3 -I "$work/tools/$1" "${@:2}"; }
py mkarc.py get "$app/mgs3_eu.psp2arc" /assets/mtar/us/006891cc.mtar "$work/vita.mtar"
py romfs.py "$image" get /stage/r_sna01/resident.hpk "$work/r_sna01.hpk"
py mtar.py fromhpk "$work/r_sna01.hpk" "$work/3ds.mtar"
# Append normal and quiet crouch cycles.
py mtar.py append "$work/vita.mtar" "$work/3ds.mtar" "$work/snake.mtar" 205,204 --strip
py mkarc.py get "$app/mgs3_eu.psp2arc" /assets/mtsq/us/006891cc.mtsq "$work/vita.mtsq"
python3 -E -s "$work/tools/mtsq.py" "$work/vita.mtsq" "$work/r_sna01.hpk" "$work/snake.mtsq"
py mkarc.py build "$out/mgs3cw.psp2arc" /v2/assets/mtar/us/006891cc.mtar="$work/snake.mtar" /v2/assets/mtsq/us/006891cc.mtsq="$work/snake.mtsq"
make -C "$work/plugin" >/dev/null
cp "$work/plugin/mgs3cw.suprx" "$out/"
(cd "$out" && sha256sum mgs3cw.suprx mgs3cw.psp2arc)
