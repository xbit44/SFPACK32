# SFPACK32 v0.6.0 Beta 1 source

> For future builds, use the [XP build procedure](xp/README.md)
> and [Windows tests](README_BUILDING.md#future-win32-builds). The version,
> hashes and release results below refer to the published beta.

This directory contains the authoritative C source and build material for the
public beta executable in the package root.

Layout:

```text
source/
  src/sfpack32.c
  build/build-win32.sh
  build/build-win32-clang.bat
  build/build-host.sh
  build/fix-import-names.py
  build/kernel32.def
  tests/check_release.py
```

The public-beta source differs from the proven closed-beta source only in the
comment and two equal-length display labels changing `Closed` to `Public`.
The Win32 `.text`, `.data`, and `.reloc` sections remain byte-for-byte
identical. See `README_BUILDING.md`, `DEPENDENCIES.TXT`, and
`PE_VALIDATION.TXT`.
