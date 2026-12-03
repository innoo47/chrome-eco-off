@echo off
rem clang + lld-link 로 chrome-eco-off.exe 빌드 (Windows)
rem 필요: LLVM (winget install LLVM.LLVM) 설치 후 PATH에 clang, lld-link
cd /d "%~dp0"
lld-link /lib /def:kernel32.def /machine:x64 /out:kernel32.lib || goto :fail
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -Wall -Wextra -c chrome-eco-off.c -o chrome-eco-off.obj || goto :fail
lld-link chrome-eco-off.obj kernel32.lib /entry:Start /subsystem:windows /nodefaultlib /dynamicbase /nxcompat /Brepro /out:chrome-eco-off.exe || goto :fail
echo Build OK: chrome-eco-off.exe
exit /b 0
:fail
echo Build FAILED
exit /b 1
