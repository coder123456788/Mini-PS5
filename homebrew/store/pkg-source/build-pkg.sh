#!/bin/sh
# Build IV9999-MPST00001_00-MINIPS5STORE0001-A0100-V0100.pkg
# Needs: .NET 10 SDK and a SvenGDK/LibProsperoPKG checkout (GPL-3.0).
set -eu
cd "$(dirname "$0")"
: "${LIBPROSPERO:?set LIBPROSPERO to a LibProsperoPKG checkout}"
dotnet run --project builder -c Release -- "$PWD" "$PWD/IV9999-MPST00001_00-MINIPS5STORE0001-A0100-V0100.pkg"
