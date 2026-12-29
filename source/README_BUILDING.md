# Building SFPACK32 v0.6.0 Beta 1

Preserve the extracted directory layout. From the `source` directory on the
reference Linux host:

```sh
./build/build-host.sh
./build/build-win32.sh
```

The Win32 script uses the literal commands preserved in the script. The key
settings are:

```text
clang-cl 17.0.0
--target=i686-pc-windows-msvc
/O2 /GS- /Gs9999999 /W4 /WX
/D_WIN32 /DWIN32 /D_WIN32_WINNT=0x0501
/nodefaultlib
/machine:x86
/subsystem:console,5.01
/entry:mainCRTStartup
```

Output:

```text
source/bin/SFPACK32.EXE
```

Do not replace a tested release EXE with a rebuild until the rebuild has passed
static PE inspection and a real loader test on Windows XP SP2 32-bit or Windows
7 32-bit. PE inspection alone does not prove Windows compatibility.
