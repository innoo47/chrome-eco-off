#!/bin/sh
# clang + lld-link 로 윈도우용 chrome-eco-off.exe 빌드 (Linux / WSL / macOS)
set -e
cd "$(dirname "$0")"
lld-link /lib /def:kernel32.def /machine:x64 /out:kernel32.lib
lld-link /lib /def:user32.def /machine:x64 /out:user32.lib
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -Wall -Wextra \
  -c chrome-eco-off.c -o chrome-eco-off.obj
lld-link chrome-eco-off.obj kernel32.lib user32.lib /entry:Start /subsystem:windows /nodefaultlib /dynamicbase /nxcompat \
  /out:chrome-eco-off.exe
echo "빌드 완료: chrome-eco-off.exe"
