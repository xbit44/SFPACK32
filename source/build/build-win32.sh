#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/.." && pwd)
CLANG=${CLANG:-clang}
LLD=${LLD:-lld-link}
mkdir -p "$ROOT/bin" "$ROOT/build/obj"
"$LLD" /dll /noentry /def:"$HERE/kernel32.def" /out:"$ROOT/build/obj/dummy-kernel32.dll" /implib:"$ROOT/build/obj/kernel32.lib" /machine:x86
python3 "$HERE/fix-import-names.py" "$ROOT/build/obj/kernel32.lib"
"$CLANG" --driver-mode=cl --target=i686-pc-windows-msvc /nologo /c /TC /O2 /GS- /Gs9999999 /W4 /WX /D_WIN32 /DWIN32 /D_WIN32_WINNT=0x0501 /clang:-fno-builtin /clang:-march=i386 /clang:-mno-mmx /clang:-mno-sse /clang:-mno-sse2 /clang:-mfpmath=387 /clang:-Werror=date-time /Fo"$ROOT/build/obj/sfpack32.obj" "$ROOT/src/sfpack32.c"
"$LLD" /nologo /machine:x86 /subsystem:console,5.01 /osversion:5.1 /timestamp:0 /dynamicbase /nxcompat /entry:mainCRTStartup /nodefaultlib /opt:ref /opt:icf /out:"$ROOT/bin/SFPACK32.EXE" "$ROOT/build/obj/sfpack32.obj" "$ROOT/build/obj/kernel32.lib"
rm -f "$ROOT/build/obj/dummy-kernel32.dll"
