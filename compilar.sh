#!/usr/bin/env bash
# Compila el dock y su instalador en Linux. Necesita: g++-mingw-w64-x86-64 y nsis
set -euo pipefail
cd "$(dirname "$0")"
VERSION="${1:-1.0.0}"
mkdir -p build
( cd src && x86_64-w64-mingw32-windres app.rc -O coff -o ../build/app.o )
x86_64-w64-mingw32-g++ -std=c++17 -O2 -s -municode -mwindows -static src/lanzador.cpp build/app.o -o build/Dock.exe \
  -lgdiplus -ldwmapi -lshlwapi -lcomctl32 -lcomdlg32 -lole32 -loleaut32 -luuid -lcrypt32 -lwinhttp -ld2d1 -ldwrite -lshell32 -lgdi32 -lruntimeobject -lmsimg32
# Lista de iconos que borra el desinstalador: solo los nuestros
( cd recursos/Iconos && find . -name '*.ico' | sort | sed 's|^\./||; s|/|\\|g; s|.*|Delete "$INSTDIR\\Iconos\\&"|' ) > instalador/iconos.nsh
( cd instalador && makensis -V2 -INPUTCHARSET UTF8 -DVERSION="$VERSION" dock.nsi )
ls -l Instalar-Dock.exe
