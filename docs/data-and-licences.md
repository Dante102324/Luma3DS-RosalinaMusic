# Data, formats and licences

## Data sources and inputs

| Data | Location | Checked into git? | Notes |
| --- | --- | --- | --- |
| MP3 library | SD card `/music` (subfolders scanned) | No | User-supplied; MP3 only (MPEG-1/2 Layer III); not covered by `.gitignore` |
| Player settings | SD card `/luma/music.ini` | No | Written by the player; keys `folder`, `volume`, `shuffle` |
| Hardware test set | Prepared by hand from `<TEST_MP3_DIR>` | No | `TESTING.md` asks for 44.1/48/32 kHz, mono/stereo, 320 kbps, VBR, ID3v2, one corrupt file, a long MP3; under 512 tracks |
| Luma3DS boot config | SD card `/luma/config.ini` (or `/rw/luma/config.ini` from CTRNAND) | No | Upstream Luma3DS, not part of the music fork |
| Chainloader payloads | SD card `/luma/payloads/*.firm` | No | Upstream Luma3DS |

There is no input data, database or fixture checked into the repository.

## Outputs and artefacts

| Output | Where | Ignored? |
| --- | --- | --- |
| `boot.firm` | Repo root after `make`; copied to SD card root | Yes (`*.firm`) |
| `RosalinaMusic-boot.firm` artifact | GitHub Actions run | Not in repo |
| Build intermediates | `build/`, `*/build/`, `*.o`, `*.d`, `*.elf`, `*.cxi`, `sysmodules.bin`, `*.3dsx` | Yes (see `.gitignore`) |
| Dumps | `*.dmp` | Yes |
| Generated reports/logs | Not currently stored in repo | Logs are **not** ignored — see [README.md](README.md) and [handoff-prompt.md](handoff-prompt.md) |

## Formats

- **Input audio:** MP3 (MPEG-1/2 Layer III), decoded with minimp3; ID3v2 tags skipped, filenames displayed; 44.1/48/32 kHz etc. handled by decoder; no FLAC/OGG/seek/ID3 metadata.
- **Settings INI (`/luma/music.ini`):** simple key/value text handled by `sysmodules/rosalina/source/music/music_config.c`; keys `folder` (default `/music`), `volume` (default `80`), `shuffle` (default on). `sdmc:` prefix/trailing slashes are sanitised. Exact invalid-value/encoding handling: see `music_config.c` (`Unknown` beyond the code).
- **Output firmware:** `boot.firm` (Luma3DS firmware image assembled by `firmtool` from `sysmodules.bin`, `arm11.elf`, `arm9.elf`, `k11_extension.elf`).

## Licences and provenance

| Component | Licence / source |
| --- | --- |
| Whole repository | GNU GPLv3 — see `LICENSE`. README "Licensing" mentions "LICENSE.txt"; the actual file is `LICENSE`. |
| GDB stub (`sysmodules/rosalina/source/gdb*`, `include/gdb*`) | Triple-licensed MIT or GPLv2-or-later per file header (README) |
| PM, SM, PXI sysmodules | MIT (README); check individual file headers |
| Loader sysmodule | Own `sysmodules/loader/LICENSE` and `README.md` |
| minimp3 (`sysmodules/rosalina/include/minimp3.h`) | CC0 / public domain per file header (https://github.com/lieff/minimp3) |
| FatFs (`arm9/source/fatfs/`) | ChaN FatFs; see `arm9/source/fatfs/00readme.txt` for terms (README credits ChaN) |

Provenance: fork of Luma3DS (https://github.com/LumaTeam/Luma3DS), base commit `78d2a27`, hosted at https://github.com/Dante102324/Luma3DS-RosalinaMusic. Exact licence audit of every inherited file was not performed in this docs pass (`Unknown` for files without a header).
