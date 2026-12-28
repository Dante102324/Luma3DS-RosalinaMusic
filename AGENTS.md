# AGENTS.md

Working agreement for every agent or thread that touches this repository: Freebuff, Google Antigravity on the Windows PC, new FreeMilk threads, or a human.

## Project

Luma3DS fork (`Luma3DS-RosalinaMusic`) that adds a background MP3 music player to Rosalina. Target: Old 3DS / 2DS family (armv6k). Output: a replacement `boot.firm` copied to the SD card root. The player lives inside the Rosalina KIP, decodes MP3 with vendored minimp3, and plays through two synchronized mono CSND channels. 3DS mode only; DS/GBA games stop the music.

- Fork origin: https://github.com/Dante102324/Luma3DS-RosalinaMusic
- Upstream: https://github.com/LumaTeam/Luma3DS (fork base commit `78d2a27`)
- Current status: `docs/state.md`

## Rules (do not skip)

1. **Pull first.** Run `git pull` before reading or editing. If it fails or conflicts, stop and report; do not work on stale files.
2. **Update docs with every change and every finished task.** Follow the "if you change X, update Y" map in `docs/README.md`, and update `docs/state.md` (Done / In progress / Open questions / Next step). Do this in the same commit as the code, or in a `docs:` commit before ending the task.
3. **Prove the unmodified case first, using this project's real safety net.** There are no automated tests. The safety net is:
   - a clean build: `make` locally, or the `Build boot.firm` GitHub Actions workflow (the verified build path, same devkitARM container);
   - the manual on-console checklist in `TESTING.md` for any audio, sleep, boot or menu change.
   Confirm the clean baseline before blaming a change, and state exactly what you ran and what you could not run (hardware checks need a real console).
4. **Never invent facts.** Read the file, run the command, or mark it `Unknown` / `Unverified`. Cite file paths and lines where it helps. Do not guess toolchain versions, API behaviour, hardware results or the user's local paths.
5. **Keep artefacts, dumps, secrets and local data out of git.** Current `.gitignore` coverage:
   - build directories: `out`, `build`, `arm11/build`, `sysmodules/loader/build`, `sysmodules/rosalina/build`, `chainloader/build`, `exceptions/arm9/build`, `exceptions/arm11/build`
   - binaries/objects/dumps: `*.bin`, `*.firm`, `*.o`, `*.d`, `*.elf`, `*.cxi`, `*.3dsx`, `*.dmp`
   - zips: `Luma3DS*.zip`, `hbmenu.zip`
   - editor/OS cruft: `.vscode`, `.project`, `.cproject`, `.settings`, `.DS_Store`

   Not covered: MP3/test music, logs/reports, SD backups, secrets/keys, local config files. Do not `git add -A` blindly; add a pattern to `.gitignore` if a new artefact class becomes routine.
6. **Work in plan/roadmap order.** Take the next task from `docs/roadmap.md` and `docs/state.md` ("Next step"). Do not start unrelated features or refactors. Tick roadmap checkboxes when a planned task is complete and update the state file.
7. **Project-specific constraints.**
   - Licence: GPLv3 (`LICENSE`). Keep existing file headers and notices; new code must be GPLv3-compatible. GDB stub is triple MIT / GPLv2+; PM, SM and PXI are MIT (per README); `minimp3.h` is CC0.
   - Platform: Old 3DS / 2DS family, devkitARM + libctru, `boot.firm` at the SD card root. A bad `boot.firm` can stop the console from booting until the user restores a backup.
   - Behaviour constraints: no autoplay at boot; playback starts on Play and runs until Stop; 3DS mode only (DS/GBA stop the music); CSND channels are held from start until Stop by design.
   - Do not reorder or remove existing Rosalina menu entries or upstream features unless the task says so.
   - Never claim on-console testing you did not do; record what was tested in `docs/state.md`.

## Layout

```
Luma3DS-RosalinaMusic/
├── AGENTS.md, CLAUDE.md, docs/   # agent documentation (this system)
├── README.md                     # user docs: install, controls, limits, build
├── TESTING.md                    # manual on-console test checklist
├── Makefile                      # builds boot.firm from all components
├── LICENSE                       # GPLv3
├── .github/workflows/build.yml   # CI: builds boot.firm, uploads artifact
├── arm9/                         # upstream: baremetal boot menu, chainloader, patches, FatFs
├── arm11/                        # upstream: baremetal loader
├── k11_extension/                # upstream Kernel11 extension; fork changed source/synchronization.c
├── sysmodules/
│   ├── Makefile                  # packs loader, sm, pm, pxi, rosalina into sysmodules.bin
│   ├── loader/, pm/, pxi/, sm/   # upstream sysmodule reimplementations
│   └── rosalina/
│       ├── Makefile              # fork: adds source/music and music_mp3 flags
│       ├── rosalina.rsf          # fork: adds csnd:SND service access
│       ├── include/minimp3.h     # vendored minimp3 (CC0)
│       ├── include/music*.h      # fork: player API, CSND, MP3, config/playlist structs
│       ├── include/menus/music.h # fork: Rosalina music page header
│       └── source/
│           ├── main.c, menu.c    # fork: player init, sleep/lid/backlight, pause manager
│           ├── menus.c           # fork: inserts "Music player..." entry
│           ├── menus/music.c     # fork: Rosalina music page
│           ├── music/*.c         # fork: player, csnd, mp3, playlist, config
│           └── (rest)            # upstream Rosalina: GDB stub, menus, plugins, errdisp, etc.
└── img/                          # upstream README screenshots
```

Full module map with purpose and status: `docs/code-map.md`.

## On my PC (fill in)

Values below were not provided when this file was written; replace the placeholders or pass the real paths in your prompt.

| Placeholder | Meaning |
| --- | --- |
| `<PC_REPO_PATH>` | Path to this repository on the Windows PC (folder `Luma3DS-RosalinaMusic`) |
| `<SD_CARD_ROOT>` | Mounted 3DS SD card root (contains `/music`, `/luma/music.ini`, `/luma/payloads`) |
| `<TEST_MP3_DIR>` | Local folder of test MP3s used to fill the SD card test set from `TESTING.md` |
| `<THREE_DS_FTP_ADDRESS>` | Optional ftpd address (host:port) for copying `boot.firm` to the SD card; not stored in repo |

Toolchain environment (not paths stored in the repo): `DEVKITPRO` and `DEVKITARM` must be set for a local build; `makerom` and `firmtool` must be in `PATH`. The GitHub Actions build is the verified build path; a local Windows build was not verified in this repository.

## Quick start

Read `README.md`: "Rosalina music player" for install, controls and limits, and "Building from source" for prerequisites and build. Those sections are the source of truth; do not duplicate them in docs.

## Where things stand

See `docs/state.md`. In short: the player code is complete through commit `e55c573`, the CI build passes, and on-console verification of the latest stereo/CSND fixes is still outstanding.

## Before you commit

- [ ] `git pull` done; changes scoped to the task
- [ ] Clean build passes (`make` or GitHub Actions) — or state clearly that it was not run
- [ ] `TESTING.md` hardware checks run and recorded, or marked not run
- [ ] Docs updated: `docs/state.md` and the file(s) named in the `docs/README.md` map
- [ ] Roadmap checkboxes updated if a roadmap task finished
- [ ] No artefacts, MP3s, dumps, logs, SD backups, secrets or local paths (placeholders stay `<...>`)
- [ ] Commit message style matches history: `scope: short summary` (e.g. `rosalina: ...`, `docs: ...`), no signatures or attribution
- [ ] Push only when asked
