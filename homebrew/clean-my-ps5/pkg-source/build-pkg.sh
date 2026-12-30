#!/bin/sh
# Build IV9999-CLMP00001_00-CLEANMYPS5APP001-A0100-V0100.pkg
# Needs: .NET 10 SDK and a SvenGDK/LibProsperoPKG checkout (GPL-3.0).
# Stages only eboot.bin + sce_sys/ so builder files never enter the pkg.
set -eu
cd "$(dirname "$0")"
: "${LIBPROSPERO:?set LIBPROSPERO to a LibProsperoPKG checkout}"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/sce_sys"
cp eboot.bin "$stage/"
cp sce_sys/param.json sce_sys/icon0.png "$stage/sce_sys/"
dotnet run --project builder -c Release -- "$stage" "$PWD/IV9999-CLMP00001_00-CLEANMYPS5APP001-A0100-V0100.pkg"
