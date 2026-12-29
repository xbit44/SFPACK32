#!/usr/bin/env python3
"""Static release checks for the SFPACK32 Win32 executable."""
from __future__ import annotations
import hashlib
import struct
import sys
from pathlib import Path

APPROVED_IMPORTS = {
    "CloseHandle", "CreateDirectoryA", "CreateFileA", "CreateToolhelp32Snapshot",
    "DeleteFileA", "ExitProcess", "FindClose", "FindFirstFileA", "FindNextFileA",
    "FlushFileBuffers", "GetCommandLineA", "GetConsoleMode",
    "GetConsoleScreenBufferInfo", "GetCurrentDirectoryA", "GetFileAttributesA",
    "GetFileSize", "GetLastError", "GetLocalTime", "GetProcessHeap", "GetStdHandle",
    "HeapAlloc", "HeapFree", "MoveFileExA", "Process32First", "Process32Next",
    "ReadConsoleInputA", "ReadFile", "SetConsoleCtrlHandler", "SetFilePointer",
    "SetLastError", "WriteFile",
}
EXPECTED_SECTIONS = [".text", ".rdata", ".data", ".reloc"]

def u16(b: bytes, o: int) -> int: return struct.unpack_from("<H", b, o)[0]
def u32(b: bytes, o: int) -> int: return struct.unpack_from("<I", b, o)[0]

def cstr(b: bytes, o: int) -> str:
    e = b.index(0, o)
    return b[o:e].decode("ascii")

def main() -> int:
    path = Path(sys.argv[1] if len(sys.argv) > 1 else "SFPACK32.EXE")
    b = path.read_bytes()
    failures: list[str] = []
    if b[:2] != b"MZ": failures.append("missing MZ header")
    pe = u32(b, 0x3C)
    if b[pe:pe+4] != b"PE\0\0": failures.append("missing PE signature")
    machine = u16(b, pe+4)
    nsec = u16(b, pe+6)
    opt_size = u16(b, pe+20)
    opt = pe + 24
    magic = u16(b, opt)
    if machine != 0x14C: failures.append(f"machine is 0x{machine:04x}, not i386")
    if magic != 0x10B: failures.append(f"optional-header magic is 0x{magic:04x}, not PE32")
    major_os, minor_os = u16(b, opt+40), u16(b, opt+42)
    major_sub, minor_sub = u16(b, opt+48), u16(b, opt+50)
    subsystem = u16(b, opt+68)
    dllchars = u16(b, opt+70)
    if (major_os, minor_os) != (5, 1): failures.append("OS version field is not 5.01")
    if (major_sub, minor_sub) != (5, 1): failures.append("subsystem version is not 5.01")
    if subsystem != 3: failures.append("subsystem is not Windows console")
    if not (dllchars & 0x0040): failures.append("ASLR/DYNAMIC_BASE is not enabled")
    if not (dllchars & 0x0100): failures.append("DEP/NX_COMPAT is not enabled")

    # Data directories begin at offset 96 for PE32.
    dd = opt + 96
    import_rva, import_size = u32(b, dd+8), u32(b, dd+12)
    reloc_rva, reloc_size = u32(b, dd+40), u32(b, dd+44)
    clr_rva, clr_size = u32(b, dd+112), u32(b, dd+116)
    if not reloc_rva or not reloc_size: failures.append("base relocation directory is missing")
    if clr_rva or clr_size: failures.append("CLR/.NET directory is present")

    sec_off = opt + opt_size
    sections = []
    for i in range(nsec):
        o = sec_off + i*40
        name = b[o:o+8].split(b"\0",1)[0].decode("ascii")
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", b, o+8)
        chars = u32(b, o+36)
        sections.append((name, vaddr, max(vsize, rawsize), rawptr, rawsize, chars))
        writable = bool(chars & 0x80000000)
        executable = bool(chars & 0x20000000)
        if writable and executable:
            failures.append(f"section {name} is writable and executable")
    names = [s[0] for s in sections]
    if names != EXPECTED_SECTIONS:
        failures.append(f"section layout is {names}, expected {EXPECTED_SECTIONS}")

    def rva_to_off(rva: int) -> int:
        for _name, va, span, rp, _rs, _ch in sections:
            if va <= rva < va + span:
                return rp + (rva-va)
        raise ValueError(f"RVA 0x{rva:x} is outside sections")

    dlls: dict[str, list[str]] = {}
    if import_rva and import_size:
        o = rva_to_off(import_rva)
        while True:
            oft, _ts, _fc, name_rva, ft = struct.unpack_from("<IIIII", b, o)
            if not any((oft, name_rva, ft)): break
            dll = cstr(b, rva_to_off(name_rva))
            thunk_rva = oft or ft
            t = rva_to_off(thunk_rva)
            names_here = []
            while True:
                value = u32(b, t)
                if value == 0: break
                if value & 0x80000000:
                    names_here.append(f"ordinal:{value & 0xffff}")
                else:
                    names_here.append(cstr(b, rva_to_off(value)+2))
                t += 4
            dlls[dll] = names_here
            o += 20
    if set(k.lower() for k in dlls) != {"kernel32.dll"}:
        failures.append(f"imported DLLs are {sorted(dlls)}, expected KERNEL32.dll only")
    imports = set(next(iter(dlls.values()), []))
    extra = imports - APPROVED_IMPORTS
    missing = APPROVED_IMPORTS - imports
    if extra: failures.append(f"unapproved imports: {sorted(extra)}")
    if missing: failures.append(f"expected imports missing: {sorted(missing)}")

    print(f"File: {path}")
    print(f"Size: {len(b)} bytes")
    print(f"SHA-256: {hashlib.sha256(b).hexdigest()}")
    print(f"Machine: 0x{machine:04x} (i386)")
    print(f"PE magic: 0x{magic:04x} (PE32)")
    print(f"OS/subsystem version: {major_os}.{minor_os} / {major_sub}.{minor_sub}")
    print(f"Subsystem: {subsystem} (console)")
    print(f"Sections: {', '.join(names)}")
    print(f"Imported DLLs: {', '.join(dlls)}")
    print(f"Imported functions: {len(imports)}")
    if failures:
        print("NO-GO")
        for failure in failures: print(f"  - {failure}")
        return 1
    print("PASS: reviewed SFPACK32 PE32/i386/5.01/import/section policy")
    print("NOTE: a real Windows loader test is still required.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
