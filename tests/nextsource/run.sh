#!/bin/bash
# tests/nextsource/run.sh : which source the next episode goes on with (src/screens/player.c, with best.c's reading of a
# stream's text). No TV, no SDL.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; OUT="${OUT:-$ROOT/build}"; mkdir -p "$OUT"
sed -n '/^static void info_hash(/,/^static void go_next(void) {/{ /^static void go_next(void) {/!p; }' \
  "$ROOT/src/screens/player.c" > "$OUT/nextsource.inc"
cc -std=c11 -D_GNU_SOURCE -DSB_BEST_PURE -Wall -O1 -g \
  ${SB_ASAN:+-fsanitize=address,undefined} -I"$OUT" -I"$ROOT/src" -I"$ROOT/third_party/cjson" \
  "$ROOT/tests/nextsource/nextsource_test.c" "$ROOT/src/core/best.c" "$ROOT/third_party/cjson/cJSON.c" -lm \
  -o "$OUT/nextsource_test"
"$OUT/nextsource_test"
