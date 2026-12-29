#!/usr/bin/env python3
"""Change COFF short-import objects to IMPORT_NAME_UNDECORATE.
This preserves decorated i386 link symbols (for example __imp__WriteFile@20)
while making the PE import table request the real undecorated KERNEL32 export.
"""
from pathlib import Path
import sys
p = Path(sys.argv[1])
b = bytearray(p.read_bytes())
if b[:8] != b'!<arch>\n':
    raise SystemExit('not a COFF archive')
pos = 8
count = 0
while pos + 60 <= len(b):
    hdr = b[pos:pos+60]
    try:
        size = int(bytes(hdr[48:58]).decode('ascii').strip() or '0')
    except ValueError:
        raise SystemExit(f'bad archive member size at {pos}')
    data = pos + 60
    if data + size > len(b):
        raise SystemExit('truncated archive')
    if size >= 20 and b[data:data+4] == b'\x00\x00\xff\xff':
        typeinfo = int.from_bytes(b[data+18:data+20], 'little')
        # IMPORT_OBJECT_NAME_TYPE is bits 2..4; value 3 means UNDECORATE.
        typeinfo = (typeinfo & ~0x001c) | (3 << 2)
        b[data+18:data+20] = typeinfo.to_bytes(2, 'little')
        count += 1
    pos = data + size
    if pos & 1:
        pos += 1
if count == 0:
    raise SystemExit('no short import objects patched')
p.write_bytes(b)
print(f'patched {count} short import objects in {p}')
