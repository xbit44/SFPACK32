"""Exercise a Windows packer against generated files in a private directory."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import struct
import zlib


def invoke(exe, *args, rc=0):
    result = subprocess.run([str(exe), *args], cwd=exe.parent, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, timeout=20)
    text = result.stdout.decode("cp437", "replace")
    if result.returncode != rc:
        raise ValueError((result.returncode, text))
    return text


def snapshot(home):
    return {p.relative_to(home): p.read_bytes()
            for directory in ("MESSAGE", "WORK")
            for p in (home / directory).glob("*") if p.is_file()}


def fixture(home):
    messages = home / "MESSAGE"
    messages.mkdir()
    (home / "WORK").mkdir()
    (home / "WORK/SFWHOSON.DAT").write_bytes(b"\xff\xff\0\0\0\0" * 256)
    (home / "SFMCONF.DAT").write_bytes(bytes(3) + b"\x04Test" + bytes(120))
    (home / "SFPACK32_TESTCOPY.OK").write_bytes(b"generated test only")
    # The middle of three messages is deleted. The last must shift down one slot.
    for i in range(3):
        ptr = bytearray(256)
        ptr[18:23] = b"\x04Test"
        ptr[49:53] = b"\x03All"
        ptr[111:116] = b"\x04Demo"
        ptr[158] = int(i == 1)
        struct.pack_into("<HHHii", ptr, 160, i, 1, 1, i + 1, i + 1)
        idx = struct.pack("<IIii", zlib.crc32(b"Test"), zlib.crc32(b"All"), i + 1, i + 1)
        dat = bytes([2, 65 + i, 1]) + bytes(125)
        for ext, data in [("DAT", dat), ("PTR", ptr), ("IDX", idx)]:
            with (messages / ("SFMSG01." + ext)).open("ab") as stream:
                stream.write(data)


def exercise(home, exe):
    fixture(home)
    before = snapshot(home)
    out = invoke(exe, "/ALL", "/DRYRUN", "/V", rc=1)
    assert snapshot(home) == before and "WOULD-PURGE" in out, out
    lock = home / "MESSAGE/SFTOSS.BSY"
    lock.write_bytes(b"test lock")
    assert "SFTOSS.BSY" in invoke(exe, "/ALL", "/DRYRUN", rc=3)
    assert lock.read_bytes() == b"test lock"
    lock.unlink()

    out = invoke(exe, "/ALL", "/WRITE", "/TESTCOPY")
    assert "WRITE RESULT: SUCCESS" in out and not lock.exists(), out
    backup, = (home / "SFPACK32-BACKUPS").glob("SFPACK32-*")
    for ext, size in [("PTR", 256), ("DAT", 128), ("IDX", 16)]:
        path = Path("MESSAGE/SFMSG01." + ext)
        data = before[path]
        saved, = backup.rglob(path.name)
        assert saved.read_bytes() == data
        expected = bytearray(data[:size] + data[2 * size:])
        if ext == "PTR":
            struct.pack_into("<H", expected, size + 160, 1)
        assert (home / path).read_bytes() == expected, (ext, out)
    after = snapshot(home)
    invoke(exe, "/ALL", "/DRYRUN")
    assert snapshot(home) == after
    print("PASS SFPACK32 preview, lock refusal, /WRITE /TESTCOPY, backups, DAT/PTR/IDX and no-op")


if __name__ == "__main__":
    if os.name != "nt" or not __debug__ or len(sys.argv) != 2:
        raise SystemExit("Run Windows Python without -O and supply the candidate EXE path.")
    candidate = Path(sys.argv[1]).resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="sf-test-") as temp:
        root = Path(temp)
        program = root / "SFPACK32.EXE"
        shutil.copyfile(candidate, program)
        print(invoke(program, "/VERSION").strip())
        exercise(root, program)
