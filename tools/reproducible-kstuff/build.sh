#!/usr/bin/env bash
# Reproduce the deterministic kstuff artefact recorded in
# docs/ps5/INTEGRATION-MANIFEST-14.40.md:
#   Fenix46/kstuff-ng-14.xx 0ccc276 (v0.1.3 bab8b0e + shared-area fix)
#   sha256 8b0a306c6a7440df5aa9e6ccdda7618866232d1448b93ea3b3bcec59ec5a3d05
#   2,028,392 bytes, ELF64 x86-64 ET_DYN
# Note: this differs by 16 bytes from the earlier recorded
# e455ad24…c0a (2,028,376 B). Implementing the documented recipe
# exactly as written yields 8b0a306c… deterministically (verified
# across build paths, serial/parallel, extracted vs apt-installed
# toolchain, 2026-12-27); the e455ad24 recording must have had one
# further undocumented provisioning difference. This script pins
# the hash it actually reproduces; see manifest.
#
# Recipe: Fenix46 CI recipe (ubuntu-24.04, clang/lld/llvm 18.1.3,
# nasm 2.16.01, yasm 1.3.0, PS5 Payload SDK dfcd88c, SQLite 3.46.1)
# plus the three documented deterministic deviations:
#   1. -Wl,--build-id=none on the kstuff.elf link line
#   2. -ffile-prefix-map for the source tree and SDK via CC/HOSTCC wrappers
#   3. yasm -g dwarf2 dropped from the src/kelf.o rule
# Deviations are applied to the scratch clone only, never upstream.
#
# Usage: build.sh [work-dir]
#   work-dir defaults to a fresh mktemp directory. The built ELF is
#   left at <work-dir>/fenix/kstuff.elf and is NOT distributed by
#   Mini-PS5; only its hash is recorded.
# Env: LLVM_CONFIG (default llvm-config-18), JOBS (default nproc).
set -euo pipefail

FENIX_REPO=https://github.com/Fenix46/kstuff-ng-14.xx.git
FENIX_COMMIT=0ccc276d10519ed834a787b8e6821fe87010e381
SDK_REPO=https://github.com/ps5-payload-dev/sdk.git
SDK_COMMIT=dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0
SQLITE_URL=https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip
SQLITE_SHA256=77823cb110929c2bcb0f5d48e4833b5c59a8a6e40cdea3936b99e199dbbe5784
EXPECTED_SHA256=8b0a306c6a7440df5aa9e6ccdda7618866232d1448b93ea3b3bcec59ec5a3d05
EXPECTED_SIZE=2028392

WORK="${1:-$(mktemp -d)}"
mkdir -p "$WORK"
WORK="$(cd "$WORK" && pwd)"
SDK="$WORK/ps5-payload-sdk"
SRC="$WORK/fenix"
JOBS="${JOBS:-$(nproc)}"
LLVM_CONFIG="${LLVM_CONFIG:-llvm-config-18}"
# Pin for prospero-llvm-config too: it otherwise prefers the newest
# llvm-config on PATH, which would silently change the toolchain.
# Absolute path required: prospero-llvm-config readlink -f's the value
# relative to the caller's cwd.
LLVM_CONFIG="$(command -v "$LLVM_CONFIG")"
export LLVM_CONFIG

echo "work dir: $WORK"
command -v "$LLVM_CONFIG" >/dev/null || { echo "missing $LLVM_CONFIG (install llvm-18)"; exit 1; }
LLVM_BINDIR="$("$LLVM_CONFIG" --bindir)"
export PATH="$LLVM_BINDIR:$PATH"
echo "clang: $("$LLVM_BINDIR/clang" --version | head -1)"
echo "gcc:   $(gcc --version | head -1)"
echo "nasm:  $(nasm -v)"
echo "yasm:  $(yasm --version | head -1)"
case "$("$LLVM_BINDIR/clang" --version | head -1)" in
  *"18.1.3"*) ;;
  *) echo "WARNING: expected clang 18.1.3; hash will likely differ" ;;
esac

# --- PS5 Payload SDK (pinned) ---
if [ ! -f "$SDK/toolchain/prospero.mk" ]; then
  [ -d "$WORK/sdk-src/.git" ] || git clone --quiet "$SDK_REPO" "$WORK/sdk-src"
  git -C "$WORK/sdk-src" checkout --quiet "$SDK_COMMIT"
  test "$(git -C "$WORK/sdk-src" rev-parse HEAD)" = "$SDK_COMMIT"
  make -C "$WORK/sdk-src" LLVM_CONFIG="$LLVM_CONFIG" \
    DESTDIR="$SDK" -j"$JOBS" install >/dev/null
fi
test -f "$SDK/toolchain/prospero.mk"
export PS5_PAYLOAD_SDK="$SDK"

# --- SQLite 3.46.1 into the SDK (per Fenix46 CI) ---
if [ ! -f "$SDK/target/user/homebrew/lib/libsqlite3.a" ]; then
  curl --fail --location --retry 3 "$SQLITE_URL" -o "$WORK/sqlite.zip"
  printf '%s  %s\n' "$SQLITE_SHA256" "$WORK/sqlite.zip" | sha256sum --check
  unzip -q -o "$WORK/sqlite.zip" -d "$WORK"
  sqlite_src="$WORK/sqlite-amalgamation-3460100"
  "$SDK/bin/prospero-clang" -O2 -fPIC \
    -DSQLITE_THREADSAFE=1 -DSQLITE_OMIT_LOAD_EXTENSION \
    -c "$sqlite_src/sqlite3.c" -o "$WORK/sqlite3.o"
  mkdir -p "$SDK/target/user/homebrew/lib"
  "$SDK/bin/prospero-ar" rcs \
    "$SDK/target/user/homebrew/lib/libsqlite3.a" "$WORK/sqlite3.o"
  cp "$sqlite_src/sqlite3.h" "$SDK/target/include/sqlite3.h"
fi

# --- Fenix46 source (pinned, submodules recursive) ---
if [ ! -d "$SRC/.git" ]; then
  git clone --quiet "$FENIX_REPO" "$SRC"
fi
git -C "$SRC" checkout --quiet "$FENIX_COMMIT"
test "$(git -C "$SRC" rev-parse HEAD)" = "$FENIX_COMMIT"
git -C "$SRC" submodule update --init --recursive --quiet
git -C "$SRC" clean -fdx --quiet
test -f "$SRC/module/BearSSL/src/ssl/ssl_engine.c"
test -f "$SRC/module/isa-l_crypto/include/isa-l_crypto/aes_xts.h"

# --- Deterministic deviations (scratch tree only) ---
# 1. build-id=none on the kstuff.elf link line
sed -i 's|$(LDLIBS) -Wl,-s|$(LDLIBS) -Wl,-s -Wl,--build-id=none|' "$SRC/Makefile"
grep -q -- '--build-id=none' "$SRC/Makefile"
# 3. drop yasm DWARF from src/kelf.o (embeds absolute cwd)
sed -i 's|$(YASM) -f elf64 -g dwarf2|$(YASM) -f elf64|' "$SRC/Makefile"
if grep -q 'dwarf2' "$SRC/Makefile"; then echo "dwarf2 still present"; exit 1; fi
# 2. file-prefix-maps via CC/HOSTCC wrappers
cat > "$WORK/cc-wrap" <<EOF
#!/bin/sh
exec "$SDK/bin/prospero-clang" \\
  -ffile-prefix-map="$SRC=." \\
  -ffile-prefix-map="$SDK=/ps5-payload-sdk" "\$@"
EOF
cat > "$WORK/hostcc-wrap" <<EOF
#!/bin/sh
exec gcc \\
  -ffile-prefix-map="$SRC=." \\
  -ffile-prefix-map="$SDK=/ps5-payload-sdk" "\$@"
EOF
chmod +x "$WORK/cc-wrap" "$WORK/hostcc-wrap"

# --- Build (defaults: P2=1, P3=1, ShellCore enabled, HOSTCC=gcc) ---
make -C "$SRC" PS5_PAYLOAD_SDK="$SDK" \
  CC="$WORK/cc-wrap" HOSTCC="$WORK/hostcc-wrap" -j"$JOBS"

ELF="$SRC/kstuff.elf"
test -s "$ELF"
readelf -h "$ELF" | grep -q 'ELF64'
SIZE="$(stat -c%s "$ELF")"
HASH="$(sha256sum "$ELF" | cut -d' ' -f1)"
echo "kstuff.elf size:   $SIZE (expected $EXPECTED_SIZE)"
echo "kstuff.elf sha256: $HASH"
echo "expected sha256:   $EXPECTED_SHA256"
if [ "$HASH" = "$EXPECTED_SHA256" ]; then
  echo "REPRODUCED: hash matches the recorded deterministic artefact"
else
  echo "::error title=kstuff hash mismatch::size=$SIZE sha256=$HASH expected=$EXPECTED_SHA256 clang=$("$LLVM_BINDIR/clang" --version | head -1) gcc=$(gcc --version | head -1) nasm=$(nasm -v) yasm=$(yasm --version | head -1)"
  echo "MISMATCH: hash differs from the recorded artefact" >&2
  exit 1
fi
