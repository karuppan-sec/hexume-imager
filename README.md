<h1><picture>
  <source media="(prefers-color-scheme: dark)" srcset="branding/imager-wordmark-dark.svg">
  <img src="branding/imager-wordmark.svg" alt="Hexume Imager" height="80">
</picture></h1>

Forensic acquisition for Windows (and Linux builds): **full disk** imaging to E01 / raw, **targeted logical**
collection of chosen files and folders, and **Windows forensic artifacts** only. Case details, primary-copy HDD
serial, hashing (MD5, SHA-1, SHA-256, BLAKE3), verification, live sector map and reports. C++17 + Qt 6 + libewf /
libfsntfs.

Version 0.3.1 (formerly *DFIR Imager*; its settings carry over on the first start). Releases (Windows x64,
pre-release): [GitHub Releases](https://github.com/karuppan-sec/hexume-imager/releases).

Its images and collections are processed by [Hexume](https://github.com/karuppan-sec/hexume). The files the two share
(`.case.json`, the collection manifest, E01 header fields) are described in [FORMATS.md](FORMATS.md).

Light, minimal interface by default; the switch at the bottom of the sidebar changes to the dark appearance and
back, live. The start screen offers three modes:

| Mode | Output | For |
|---|---|---|
| **Full disk imaging** | E01 / raw image of a physical disk (features below) | complete, sector-level acquisition |
| **Targeted logical imaging** | ZIP64 collection of the files and folders you choose | specific user data, shares, single folders |
| **Windows forensic artifacts** | ZIP64 collection of KAPE-style targets from a Windows volume or folder | fast triage |

## Collections (targeted logical / Windows artifacts)

- **Container**: ZIP64, stored (no compression) so file content is kept byte for byte, UTF-8 names, with each
  file's NTFS created / modified / accessed times in the ZIP's NTFS extra field (7-Zip and Windows show them).
  The archive keeps the original hierarchy; artifact collections are laid out as `C/Windows/...`,
  `C/Users/<name>/...`.
- **Manifest**: `Hexume-Collection-Manifest.csv` (`DFIR-Collection-Manifest.csv` before the rename) inside the
  ZIP and next to it: per file status, method, source and archive path, size, the chosen hashes, CRC-32, the four
  NTFS timestamps (UTC), attributes, and why a file was skipped.
- **Locked files** (registry hives, event logs, `$MFT`, `$LogFile`, `$UsnJrnl:$J`): read from the raw NTFS volume
  with [libfsntfs](https://github.com/libyal/libfsntfs) when the Imager runs as administrator and the source is a
  volume root, so they are collected while Windows is running and without changing access times. Otherwise the
  normal file API is used and locked files are listed as skipped.
- **Artifact targets**: $MFT, USN journal, $LogFile, system and user registry hives (incl. RegBack, NTUSER.DAT,
  UsrClass.dat, transaction logs), Amcache, Prefetch, RecentFileCache, SRUM, scheduled tasks, event logs, SUM,
  LNK files, jump lists, Windows Timeline, PowerShell history, Recycle Bin `$I` files, browser profiles.
  Symbolic links and junctions are never followed; Public / Default profiles are skipped.
- **Verification**: re-reads the finished container, checks every entry's CRC-32 and its strongest chosen hash
  (SHA-256 by default) against the manifest, and hashes the whole container (every chosen hash, in the case record
  and report).
- Same case record (`.case.json`), log and HTML/PDF report as disk images; Hexume opens the ZIP directly.

## Full disk imaging: features

- **Sources**: physical disks (`\\.\PhysicalDriveN`, `/dev/sdX`, `/dev/nvmeXnY`), or an existing raw image file.
  Shows model, serial, firmware, bus, size, sector sizes, volumes; flags the **system disk**.
- **Read-only source access**: the device handle is opened `GENERIC_READ` / `O_RDONLY` only, unbuffered
  (`FILE_FLAG_NO_BUFFERING` / `O_DIRECT`). On Linux the kernel read-only flag (`BLKROSET`) can be set too.
  A hardware write-blocker is still recommended.
- **Formats**: E01 (EnCase 6 / EnCase 7), raw `.dd`, split raw `.001…`. Compression none / fast / best,
  configurable segment size.
  - **Ex01 is disabled**: libewf 20240506's experimental EWF2 writer produced an image whose data reads back
    with a different SHA-256 (caught by the Imager's verification and confirmed with `ewfverify`).
    Re-enable it only after a newer libewf passes `engine_test ... ex01`.
- **Case details**: case number, evidence number, investigator, entity / person, description, case notes, and
  **primary-copy HDD serial + model** (auto-detected from the destination drive, editable).
- **Hashing**: the Destination step asks which hashes to compute: any of MD5, SHA-1, SHA-256 (these three are
  preselected) and BLAKE3, at least one. They are computed in a single pass, in parallel with writing, and recorded
  in the case record, log and report. An E01 itself only has room for MD5 and SHA-1.
- **Bad sectors**: failed blocks are re-read sector by sector with retries; unreadable sectors are zero-filled,
  logged, written to the E01 error table and listed in the report.
- **Sector map** (replaces the progress bar): a live grid of the whole source. Grey = not read,
  blue = reading, green = imaged, teal = verified, amber = slow or recovered after retries, red = contains
  unreadable sectors. Hover a cell for its LBA range and block states. The final map is shown on the
  Complete page, embedded in the HTML/PDF report, saved as `<name>.sectormap.png`, and exported as a
  **GNU ddrescue mapfile** (`<name>.mapfile`) that opens in ddrescueview, UFS Explorer and other
  ddrescue-compatible tools.
- **Verification**: re-reads the finished image and compares every chosen hash, the hashes stored in the E01,
  and the E01 chunk checksums.
- **Safety checks**: refuses to write onto the source disk, warns about free space, never overwrites existing files.
- **Outputs** next to the image:
  - `<name>.log`: UTC-timestamped audit log
  - `<name>.case.json` (+ `.sha256`): full machine-readable case record (read by Hexume later)
  - `<name>.report.pdf` / `.report.html`: acquisition report with sector map and a sign-off block
  - `<name>.mapfile` (ddrescue format) and `<name>.sectormap.png`

### Where case fields are stored

The E01 header has fixed fields only. Mapping:

| Imager field | E01 header | case.json |
|---|---|---|
| Case number | `case_number` | `case.caseNumber` |
| Evidence number | `evidence_number` | `case.evidenceNumber` |
| Investigator | `examiner_name` | `case.investigator` |
| Description | `description` | `case.description` |
| Entity / person, Primary-copy HDD serial/model, Notes | combined into `notes` (`Entity/Person: … \| Primary copy HDD S/N: … \| Notes: …`) | separate fields |
| Source model / serial | `model` / `serial_number` | `source.*` |

## Building

### Windows (MSYS2 / UCRT64)

Requires [MSYS2](https://www.msys2.org/) at `C:\msys64`. The script installs the toolchain, Qt 6 and BLAKE3 from the
MSYS2 repositories, builds libewf from the pinned libyal release, builds the app and collects all DLLs into
`dist\windows`.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-windows.ps1
```

The exe requests administrator rights (UAC) because reading physical disks needs them.
Configure with `-DDFIR_REQUIRE_ADMIN=OFF` for a development build that runs unelevated (image-file sources only).

### Linux

```bash
scripts/build-linux.sh
sudo -E build/linux/hexume-imager
```

### Options

| CMake option | Default | Meaning |
|---|---|---|
| `DFIR_WITH_LIBEWF` | `ON` | `OFF` builds a raw-only Imager (no E01) |
| `DFIR_REQUIRE_ADMIN` | `ON` | Windows: embed the `requireAdministrator` manifest |
| `LIBEWF_ROOT` | – | libewf install prefix when pkg-config is unavailable (MSVC) |
| `LIBEWF_VERSION` (env, build script) | `20240506` | libewf release tag to build |

## Testing

Configure with `-DDFIR_BUILD_TESTS=ON` to build:

- `hash_test` (also run by `ctest`): the hashing code against published test vectors, every choice of algorithms.
- `engine_test <source> <outdir> <e01|e01v7|ex01|raw|rawsplit> [segmentMiB] [blockKiB] [md5,sha1,sha256,blake3]`:
  headless acquisition plus verification of a file source. Exits 0 only if the image verifies.
- `gui_snapshot <outdir>`: renders every wizard page to PNG without showing a window, then flips the light /
  dark switch and renders again in dark and back in light.
- `gui_snapshot <outdir> live <source>`: runs a real acquisition through the GUI (off-screen) and captures
  the live sector map mid-acquisition and the Complete page.

Both test tools link a separate copy of the core built with `DFIR_FAULT_INJECTION`, which reads these
environment variables. The shipped `hexume-imager` never contains this code.

| Variable | Effect |
|---|---|
| `DFIR_TEST_BAD=lba:count,...` | sectors that always fail to read |
| `DFIR_TEST_FLAKY=lba:count,...` | fail in block reads, succeed when retried sector by sector |
| `DFIR_TEST_SLOW_LBA=lba:ms,...` | block reads covering `lba` take `ms` longer |
| `DFIR_TEST_DELAY_MS=n` | every block read takes `n` ms (to watch the live map) |

Results so far (96 MiB sample: random / zeros / text, Windows 11, libewf 20240506):

| Format | Engine verify | Cross-check |
|---|---|---|
| E01 (EnCase 6), 40 MiB segments | pass | `ewfverify` SUCCESS, SHA-256 = `sha256sum` of source; `ewfinfo` shows all case fields |
| E01 (EnCase 7) | pass | – |
| Raw single / split | pass | segment sizes 40+40+16 MiB |
| Ex01 | **fail** (data mismatch) | `ewfverify` reads a different SHA-256 → libewf issue, format disabled |
| E01 with injected faults (44 bad sectors in 3 ranges, 1 flaky, 1 slow area) | pass | hashes equal an independent Python calculation of the zero-filled source; `ewfinfo` lists the 3 bad ranges; mapfile offsets exact; 2 slow/retried blocks |

Collections (`collection_test`, Windows 11, not elevated):

| Test | Result |
|---|---|
| Logical: 6 files incl. hidden, empty, Unicode names | verified; Python `zipfile` test OK, files byte-identical, MD5/SHA-256 match; 7-Zip "Everything is Ok" and shows the original NTFS times |
| Artifacts on a synthetic Windows tree (junction, Public profile, `$R` files, non-`.pf` files) | 18 files in `C/...` layout, junction not followed, Public / `$R` / non-`.pf` excluded, `$MFT`/`$J` skipped with the reason "source is a folder"; verified |
| Disk imaging after the refactor (injected faults) | same MD5 as before, 44 bad sectors in 3 ranges, verified |
| Raw NTFS on the live system volume `C:` (administrator), 0.2.1 | a 3 MB file held open exclusively by another process (normal read refused) collected via raw NTFS; SHA-256 equals the original, container verified |
| Real disk: 16 GB USB stick (administrator), 0.2.0 | 5-segment E01 in 15 min, no bad sectors, verification passed |

**Raw NTFS and libcfile.** libyal's bundled file layer (libcfile) takes a raw device's block size from
`FILE_ALIGNMENT_INFO.AlignmentRequirement` on Windows Vista and later. That value is a buffer-alignment mask
(0, 1, 511 …), not the sector size, so reads from `\\.\C:` were not padded to whole sectors and Windows rejected the
first one ("The parameter is incorrect"); libfsntfs then reported only "unable to open volume". `build-libyal.sh`
patches this (`scripts/patches/libcfile-device-sector-size.inc`: the logical sector size from
`IOCTL_DISK_GET_DRIVE_GEOMETRY`, at least 512 bytes) and stops if the patch does not apply. The Imager logs
libfsntfs's full error chain, root cause first.

Not yet tested: a physically failing disk (only simulated faults so far), cancel mid-acquisition, Linux build.

## Roadmap

- HPA / DCO detection (ATA pass-through), NVMe namespace info
- Per-segment hashes in the case record; hashing of a second copy for the working copy
- L01 output for logical collections (in addition to ZIP)
- Command-line mode for scripted acquisitions
- Skip-ahead for large bad areas (ddrescue-style)
- Signed installers (MSI / AppImage)

## Who made this

Made by [karuppan-sec](https://github.com/karuppan-sec) together with [Claude](https://claude.com), Anthropic's AI.

## License and warranty

Copyright (C) 2026 karuppan-sec. Hexume Imager is free software under the GNU General Public License, version 3
(GPL-3.0-only); see [LICENSE](LICENSE). Bundled components keep their own licenses: [THIRD-PARTY-NOTICES.txt](resources/THIRD-PARTY-NOTICES.txt).

**Hexume Imager comes with ABSOLUTELY NO WARRANTY**, to the extent permitted by law. It is provided "as is"; you use
it at your own risk. Check its results independently before you rely on them. See sections 15 and 16 of the
[LICENSE](LICENSE).
