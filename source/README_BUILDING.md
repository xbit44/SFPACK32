# Building SFPACK32

## Future Win32 builds

Follow the [common XP build procedure](xp/README.md). From the repository
root with a populated LLVM cache, run the following command.

```sh
python3 -B source/xp/build.py "$HOME/sf-llvm17"
```

On a current Windows test host, replace RUN with the directory printed
by the driver. Use PowerShell from the repository root. Compare the printed
SHA-256 with the candidate's `build.json` before running the test.

```powershell
$candidate = '.\source\xp\out\RUN\SFPACK32.EXE'
Get-FileHash -LiteralPath $candidate -Algorithm SHA256
python -B source\tests\test_windows.py $candidate
```

The driver runs Clang in CL mode and checks the 31 KERNEL32 imports.
The standalone shell and batch scripts are development shortcuts. They
use the same CPU restrictions and timestamp policy. Only the pinned Linux
driver performs the full two-build comparison.

On XP, use a disposable idle test board with the test-copy marker. Verify
`/ALL /DRYRUN`, lock refusal, `/ALL /WRITE /TESTCOPY`, backup bytes,
DAT/PTR/IDX compaction and a second preview. Follow the
[testing guide](../docs/BETA_TESTING.txt).

Keep the XP test record for the exact candidate. The following notes
describe the published beta. Use its tag to recover its original build tree.

## Reference for SFPACK32 v0.6.0 Beta 1

Preserve the extracted directory layout. From the `source` directory on the
reference Linux host:

```sh
./build/build-host.sh
./build/build-win32.sh
```

The original tagged Win32 build used these settings. See the tag for
the historical scripts.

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
