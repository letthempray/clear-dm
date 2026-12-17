#!/bin/bash
set -e
cd "$(dirname "$0")"
[ "$1" = "ui" ] && python tools/genapp.py ui/app.html
windres app.rc -O coff -o app.res
g++ -specs=tools/nomanifest.specs -O2 -std=c++17 -municode -mwindows -static -Iwv2 main.cpp app.res -lwinhttp -lgdiplus -lshlwapi -lgdi32 -lole32 -luuid -o clear-dm.exe
rm -f app.res
cd setup
cp ../clear-dm.exe payload.exe; cp ../инструкция.txt instr.txt; cp ../app.ico app.ico; cp ../app.manifest app.manifest
printf '1 24 "app.manifest"\n1 RCDATA "payload.exe"\n2 RCDATA "instr.txt"\n100 ICON "app.ico"\n' > setup.rc
windres setup.rc -O coff -o setup.res
g++ -specs=../tools/nomanifest.specs -O2 -std=c++17 -municode -mwindows -static setup.cpp setup.res -lcomctl32 -lurlmon -lole32 -lshell32 -luuid -lshlwapi -ladvapi32 -o "dm confession killer setup.exe"
rm -f setup.res payload.exe instr.txt setup.rc app.ico app.manifest
echo ok
