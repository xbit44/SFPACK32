# SFPACK32 v0.6.0 Beta 1

> For future builds, use the [XP build procedure](source/xp/README.md)
> and [Windows tests](source/README_BUILDING.md#future-win32-builds). The version,
> hashes and release results below refer to the published beta.

Reclaim space in Spitfire v3.7 message bases by removing messages already
marked deleted. SFPACK32 checks the selected conferences, stages new DAT,
PTR and IDX files, verifies a backup and checks the result after packing.

**[Download the Win32 ZIP with source](https://github.com/xbit44/SFPACK32/releases/download/v0.6.0-beta1/SFPACK32-v0.6.0-beta1.zip)** · [Release notes](https://github.com/xbit44/SFPACK32/releases/tag/v0.6.0-beta1) · [SHA-256 checksums](https://github.com/xbit44/SFPACK32/releases/download/v0.6.0-beta1/SHA256SUMS.txt)

## Start with a preview

1. Extract the ZIP to a dedicated folder such as `C:\SFPACK32`. Read the
   [Sysop guide](README.txt) and copy `SFPACK32.EXE` to an isolated copy
   of your Spitfire home for the first test.
2. Close all nodes, block new callers and stop mail processing. From the
   test home, run the preview and review `SFPACK32_REPORT.TXT`.
3. Resolve every blocked conference before including it in a write.

```bat
SFPACK32.EXE /VERSION
SFPACK32.EXE /ALL /DRYRUN
SFPACK32.EXE /CONF2 /DRYRUN /V
```

**Packing requires `/WRITE`.** Before actual maintenance, back up SFMCONF.DAT
and the complete MESSAGE folder. Disable the legacy Event M and menu paths
described in the [installation guide](README.txt). Keep the board offline
until you verify the results and release of `SFTOSS.BSY`.

The packer skips age and size policies. The shared lock coordinates
cooperating utilities. It cannot prevent callers from signing in.

## Guides and source

- [Sysop guide](README.txt) and [backup and recovery steps](docs/SAFETY_AND_BACKUPS.txt)
- [Known limits](docs/KNOWN_LIMITATIONS.txt) and [beta checklist](docs/BETA_TESTING.txt)
- [Source overview](source/README.md) and [build instructions](source/README_BUILDING.md)

## Release verification

This is the August 4, 2026 Beta 1 release, packaged for GitHub on December 29,
2026. The ZIP includes the original `SFPACK32.EXE`. The repository contains the
program source and build materials.

The supplied EXE passed its PE and KERNEL32 import checks. An isolated
Windows test checked the preview, lock refusal, a marked `/TESTCOPY` write,
backup contents and the exact DAT, PTR and IDX output. A second preview
found nothing to pack.

These checks used an x64 Windows host and Linux build tools. The local
LLVM 17.0.6 rebuild differed from the supplied EXE. The original executable
and program source are unchanged. Tests on older 32-bit Windows systems
remain separate from these checks.

| Original artifact | SHA-256 |
| --- | --- |
| SFPACK32.EXE | `a44b495e51ef3baa3a7964f9c56d365fb50083d28d9c1632748c5154f84c7991` |
| August 4 ZIP | `2bd7e9f03307e200033072e30227977c7ae48a2267944a31db34ee729bef178a` |

For the GitHub ZIP, use the checksum linked above. Its
[manifest](docs/SHA256_MANIFEST.txt) covers the packaged files.
[Report problems](https://github.com/xbit44/SFPACK32/issues) with the Windows version, steps and
sanitized results. Keep real caller records, mail and passwords private.
