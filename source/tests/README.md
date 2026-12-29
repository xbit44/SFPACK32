# Release validation

Run from the package root:

```sh
python3 source/tests/check_release.py SFPACK32.EXE
```

The script uses only the Python standard library. It checks PE32/i386 headers,
Windows 5.01 fields, console subsystem, section policy, relocations, DEP/NX,
ASLR, CLR absence, imported DLLs, and the approved XP-compatible KERNEL32 API
list.

A passing static check does not replace a real Windows loader test.
