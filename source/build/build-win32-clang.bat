@echo off
setlocal
cd /d %~dp0\..
if not exist bin mkdir bin
if not exist build\obj mkdir build\obj
where clang-cl >nul 2>nul || (echo ERROR: clang-cl not found.& exit /b 1)
where lld-link >nul 2>nul || (echo ERROR: lld-link not found.& exit /b 1)
where python >nul 2>nul || (echo ERROR: Python 3 not found.& exit /b 1)
lld-link /dll /noentry /def:build\kernel32.def /out:build\obj\dummy-kernel32.dll /implib:build\obj\kernel32.lib /machine:x86 || exit /b 1
python build\fix-import-names.py build\obj\kernel32.lib || exit /b 1
clang-cl --target=i686-pc-windows-msvc /nologo /c /TC /O2 /GS- /Gs9999999 /W4 /WX /D_WIN32 /DWIN32 /D_WIN32_WINNT=0x0501 /clang:-fno-builtin /clang:-march=i386 /clang:-mno-mmx /clang:-mno-sse /clang:-mno-sse2 /clang:-mfpmath=387 /clang:-Werror=date-time /Fobuild\obj\sfpack32.obj src\sfpack32.c || exit /b 1
lld-link /nologo /machine:x86 /subsystem:console,5.01 /osversion:5.1 /timestamp:0 /dynamicbase /nxcompat /entry:mainCRTStartup /nodefaultlib /opt:ref /opt:icf /out:bin\SFPACK32.EXE build\obj\sfpack32.obj build\obj\kernel32.lib || exit /b 1
del /q build\obj\dummy-kernel32.dll 2>nul
echo Built bin\SFPACK32.EXE
