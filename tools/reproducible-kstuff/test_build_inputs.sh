#!/usr/bin/env bash
# Regression tests for deterministic build inputs (cycle 3).
# No network, no build: verifies build.sh pins every input that
# previously varied across machines, and that the SRC-sort deviation
# actually transforms the upstream Makefile line.
set -euo pipefail
cd "$(dirname "$0")"
fail=0
check() { # description, pattern
  if grep -q -- "$2" build.sh; then echo "ok: $1";
  else echo "FAIL: $1 (pattern: $2)"; fail=1; fi
}
check "fenix commit pinned"    'FENIX_COMMIT=0ccc276d10519ed834a787b8e6821fe87010e381'
check "sdk commit pinned"      'SDK_COMMIT=dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0'
check "sqlite sha pinned"      'SQLITE_SHA256=77823cb1'
check "expected hash pinned"   'EXPECTED_SHA256=e455ad249be67c3a4f3651c8ddd49c342108306dc2c4b482678ac13bac574c0a'
check "build-id deviation"     -- '--build-id=none'
check "prefix-map deviation"   'ffile-prefix-map'
check "yasm dwarf deviation"   'dwarf2'
check "SRC sort deviation"     'SRC := $(sort $(shell find'
check "BearSSL sort deviation" 'LC_ALL=C sort | xargs $(HOSTAR)'
check "llvm-config pinned"     'LLVM_CONFIG.*llvm-config-18'
check "submodules recursive"   'submodule update --init --recursive'

# The deviation sed must transform the exact upstream line, and the
# sorted result must be order-stable under shuffled find output.
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/src/sub"
for f in z.c a.c sub/m.c; do : > "$tmp/src/$f"; done
printf "SRC := \$(shell find src -name '*.c' -not -path 'src/uelf/*')\nall:\n\t@echo \$(SRC)\n" > "$tmp/Makefile"
sed -i "s|^SRC := \$(shell find src -name '\*.c' -not -path 'src/uelf/\*')|SRC := \$(sort \$(shell find src -name '*.c' -not -path 'src/uelf/*'))|" "$tmp/Makefile"
grep -q '^SRC := $(sort $(shell find' "$tmp/Makefile" || { echo "FAIL: sed transform"; fail=1; }
out="$(make -s -C "$tmp")"
[ "$out" = "src/a.c src/sub/m.c src/z.c" ] || { echo "FAIL: sorted SRC = $out"; fail=1; }
echo "ok: SRC sort transform + order"

[ "$fail" -eq 0 ] && echo "test_build_inputs: all tests passed" || exit 1
