#!/usr/bin/env sh
set -eu
SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
ROOT="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)"
PROFILE="${MDP_PROFILE:-reference}"
INCLUDE_OPTIONAL="${MDP_INCLUDE_OPTIONAL:-0}"
INCLUDE_VIRTUAL="${MDP_INCLUDE_VIRTUAL:-0}"
BUILD_ROOT="${MDP_BUILD_ROOT:-$ROOT/build/boards}"
P01_TARGET="esp32s3_devkitc/esp32s3/procpu"

case "$PROFILE" in reference|p01_sepsis) ;; *) echo "Unsupported MDP_PROFILE=$PROFILE" >&2; exit 2 ;; esac
if [ "$PROFILE" = "p01_sepsis" ]; then
  if [ "$INCLUDE_OPTIONAL" = "1" ] || [ "$INCLUDE_VIRTUAL" = "1" ]; then
    echo "p01_sepsis profile is restricted to $P01_TARGET; do not include companion or virtual targets" >&2
    exit 2
  fi
fi
command -v west >/dev/null 2>&1 || { echo "west not found; activate your Zephyr environment" >&2; exit 2; }
mkdir -p "$BUILD_ROOT"

TARGET_FILE="${TMPDIR:-/tmp}/mdp_board_targets_$$.txt"
trap 'rm -f "$TARGET_FILE"' EXIT HUP INT TERM
python3 - "$ROOT/boards/board_matrix.json" "$PROFILE" "$INCLUDE_OPTIONAL" "$INCLUDE_VIRTUAL" "$P01_TARGET" > "$TARGET_FILE" <<'PY'
import json, sys
path, profile, include_optional, include_virtual, p01_target = sys.argv[1:]
matrix = json.load(open(path, encoding="utf-8"))
if profile == "p01_sepsis":
    matches = [b for b in matrix["boards"] if b["build_target"] == p01_target]
    if len(matches) != 1:
        raise SystemExit(f"P01 overlay target {p01_target!r} is not present exactly once in board matrix")
    boards = matches
else:
    boards = matrix["boards"]
for b in boards:
    tier=b["build_tier"]
    if tier == "optional" and include_optional != "1":
        continue
    if tier == "virtual" and include_virtual != "1":
        continue
    print(b["id"] + "\t" + b["build_target"] + "\t" + b.get("build_mode", "standard"))
PY

failures=0
while IFS="$(printf '\t')" read -r id target build_mode; do
  [ -n "$id" ] || continue
  echo "=== $id [$target] ==="
  set -- -p always -d "$BUILD_ROOT/$id" -b "$target"
  if [ "$build_mode" = "sysbuild" ]; then
    set -- "$@" --sysbuild
  fi
  set -- "$@" "$ROOT/app" -- "-DMDP_PROFILE=$PROFILE"
  if [ "$PROFILE" = "p01_sepsis" ]; then
    set -- "$@" \
      "-DEXTRA_CONF_FILE=$ROOT/app/prj_p01.conf" \
      "-DDTC_OVERLAY_FILE=$ROOT/app/boards/esp32s3_devkitc_esp32s3_procpu.overlay;$ROOT/app/boards/esp32s3_devkitc_p01_max30102.overlay"
  fi
  west build "$@" || failures=$((failures + 1))
done < "$TARGET_FILE"

if [ "$failures" -ne 0 ]; then
  echo "$failures board build(s) failed" >&2
  exit 1
fi
echo "Board matrix build completed. Nothing was flashed."
