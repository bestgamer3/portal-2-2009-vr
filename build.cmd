@echo off
rem Run from this folder in an x86 Visual Studio developer prompt with LLVM.
clang --target=i686-pc-windows-msvc -O2 -msse2 -ffreestanding -fno-stack-protector -fno-builtin -c proxy.c -o proxy.obj
if errorlevel 1 exit /b 1
lld-link /dll /machine:x86 /nodefaultlib /entry:DllMain@12 /def:exports.def /out:build/d3d9.dll proxy.obj kernel32.lib
