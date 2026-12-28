# Code map

Purpose and status of every module/script in the repository. Status legend:

- **Fork-added** — new file in this fork.
- **Fork-modified** — upstream Luma3DS file changed by this fork.
- **Upstream** — inherited from Luma3DS base `78d2a27`; untouched by the fork as far as this documentation pass found. Verify with `git diff 78d2a27..HEAD -- <path>` if exact provenance matters.

## Root and CI

| Path | Purpose | Status |
| --- | --- | --- |
| `README.md` | Upstream Luma3DS docs plus fork banner, music player install/use/limits/build section | Fork-modified |
| `TESTING.md` | Manual on-console hardware test checklist (boot/menu, controls, background, lid/sleep, recovery) | Fork-added |
| `Makefile` | Top-level build: builds `sysmodules`, `arm11`, `arm9`, `k11_extension`, then `firmtool build boot.firm`; `clean`, `release` targets | Upstream |
| `LICENSE` | GNU GPLv3 text | Upstream |
| `.gitignore` | Ignore patterns for build dirs, binaries, editor files, zips | Upstream, fork may extend |
| `.gitattributes` | Git attributes | Upstream |
| `.github/workflows/build.yml` | CI: builds `boot.firm` in `devkitpro/devkitarm:latest` on push to `master` / manual dispatch; uploads artifact `RosalinaMusic-boot.firm` | Fork-added |
| `.github/ISSUE_TEMPLATE/bug-report.md` | Upstream issue template | Upstream |
| `AGENTS.md`, `CLAUDE.md`, `docs/*` | Multi-agent documentation system | Fork-added |

## Music player (fork)

| Path | Purpose | Status |
| --- | --- | --- |
| `sysmodules/rosalina/include/music.h` | Public player API, status/error enums, constants (max tracks 512, path pool 64 KB, PCM frames 8192, default paths) | Fork-added |
| `sysmodules/rosalina/include/music_internal.h` | `MusicConfig` and `MusicPlaylist` structs plus config/playlist prototypes | Fork-added |
| `sysmodules/rosalina/source/music/music_player.c` | Player thread and state machine: requests, track start/fail, play/pause, next/previous, stop, rescan, shuffle toggle, volume, playback tick, public `MusicPlayer_*` API | Fork-added |
| `sysmodules/rosalina/include/music_csnd.h`, `source/music/music_csnd.c` | CSND output using two synchronized mono channels; `Init/Start/UpdateBlock/GetState/SetVolume/Pause/Stop/Shutdown`; holds channel session until Stop (`csndExit`) | Fork-added |
| `sysmodules/rosalina/include/music_mp3.h`, `source/music/music_mp3.c` | Streaming MP3 decoder wrapper around minimp3; ID3v2 skip; deinterleaved stereo/mono output via `MusicMp3_Read`; 4096-byte input buffer | Fork-added |
| `sysmodules/rosalina/include/minimp3.h` | Vendored minimp3 decoder (CC0 per header) | Fork-added (third-party) |
| `sysmodules/rosalina/source/music/music_playlist.c` | Recursive `.mp3` folder scan (case-insensitive), 512-track / 64 KB path limits, shuffle order and pass logic | Fork-added |
| `sysmodules/rosalina/source/music/music_config.c` | Load/save `/luma/music.ini` (`folder`, `volume`, `shuffle`), defaults and folder sanitising | Fork-added |
| `sysmodules/rosalina/include/menus/music.h`, `source/menus/music.c` | Rosalina "Music player..." page: status display and button controls, refresh every 250 ms | Fork-added |
| `sysmodules/rosalina/source/menus.c` | Inserts "Music player..." at `rosalinaMenu.items[4]`; Plugin Loader stays at index 3 | Fork-modified |
| `sysmodules/rosalina/source/main.c` | Calls `MusicPlayer_Init()` and runs the music thread; lid-closed/audio-sleep handling (deny sleep, pause app threads, backlight blank/restore, shell notifications) | Fork-modified |
| `sysmodules/rosalina/source/menu.c`, `include/menu.h` | Shared pause manager (`pauseLock`, ref counts, audio pause ref count) and music resume hook on Rosalina menu close | Fork-modified |
| `sysmodules/rosalina/rosalina.rsf` | Adds `csnd:SND` to service access control | Fork-modified |
| `sysmodules/rosalina/Makefile` | Adds `source/music` to sources; extra flags for `music_mp3.o` | Fork-modified |
| `k11_extension/source/synchronization.c` | Thread lock predicate: locks non-sysmodules and DSP (`lowTitleId == 0x1A02`), leaves CSND sysmodule (`0x2702`) unlocked while music plays | Fork-modified |

## Rest of Rosalina (upstream)

| Path | Purpose | Status |
| --- | --- | --- |
| `sysmodules/rosalina/source/main.c`, `menu.c`, `menus.c` | Rosalina entry point, overlay menu framework, menu list (partly fork-modified, above) | Upstream + fork changes |
| `sysmodules/rosalina/source/menus/*.c`, `include/menus/*.h` | Other menu pages: cheats, debugger, miscellaneous, N3DS, process list, screen filters, sysconfig (and fork's `music`) | Upstream except `music` |
| `sysmodules/rosalina/source/gdb.c`, `source/gdb/*.c`, `include/gdb.h`, `include/gdb/*.h`, `source/gdb/xml/*.xml` | GDB stub (server, breakpoints, threads, memory, monitor, XML target descriptions) | Upstream (triple MIT/GPLv2+ per README) |
| `sysmodules/rosalina/source/plugin/*.c`, `*.s`, `include/plugin/*.h` | Game plugin loader (3GX) | Upstream |
| `sysmodules/rosalina/source/errdisp.c`, `bootdiag.c`, `csvc.s`, `ifile.c`, `input_redirection.c`, `input_redirection_hooks.s`, `luma_config.c`, `luminance.c`, `memory.c`, `minisoc.c`, `ntp.c`, `pmdbgext.c`, `process_patches.c`, `redshift/colorramp.c`, `service_manager.c`, `shell.c`, `sleep.c`, `sock_util.c`, `task_runner.c`, `MyThread.c`, `draw.c`, `fmt.c`, `utils.c` | Rosalina support features: fatal error screen, config, screenshots/filters, input redirection, memory, NTP, plugin/process patches, shell/sleep, threads, drawing, utilities | Upstream |
| `sysmodules/rosalina/data/config_template.ini` | Rosalina config template | Upstream |

## Other components (upstream)

| Path | Purpose | Status |
| --- | --- | --- |
| `sysmodules/Makefile` | Builds loader, sm, pm, pxi, rosalina and concatenates their `.cxi` into `sysmodules.bin` | Upstream |
| `sysmodules/loader/` | Process loader from storage, 3DSX homebrew, process/asset patches; has own `LICENSE` and `README.md` | Upstream |
| `sysmodules/pm/` | Process manager reimplementation (start/terminate, break-on-start support) | Upstream (MIT per README) |
| `sysmodules/pxi/` | Arm11-Arm9 IPC reimplementation | Upstream (MIT per README) |
| `sysmodules/sm/` | Service manager reimplementation (access control) | Upstream (MIT per README) |
| `k11_extension/` (rest) | Kernel11 extension: SVC hooks/wrappers, IPC hooks, MMU, exceptions, debug, memory handling; fork touched `synchronization.c` only | Upstream + fork change |
| `arm9/` | Baremetal boot config menu, chainloader, firmware loader, patches, FatFs/SDMMC driver | Upstream |
| `arm11/` | Baremetal ARM11 loader and memory setup | Upstream |
| `img/` | README screenshots | Upstream |

## Scripts / tools in repo

There are no standalone scripts or CLI tools in the repository. Build and verification commands are in [tools.md](tools.md). No automated test suite exists; `TESTING.md` is manual.
