# Documentation index

Agent and developer documentation for the `Luma3DS-RosalinaMusic` fork. User-facing install, controls, limits and build prerequisites live in [README.md](../README.md); the manual on-console checklist lives in [TESTING.md](../TESTING.md).

## Docs list

| File | What it is |
| --- | --- |
| [AGENTS.md](../AGENTS.md) | Working agreement: rules, layout tree, PC placeholders, commit checklist |
| [CLAUDE.md](../CLAUDE.md) | Five-line pointer for Claude-family agents (doc rule first) |
| [docs/state.md](state.md) | Current Done / In progress / Open questions / Next step |
| [docs/code-map.md](code-map.md) | Every module and script: purpose, fork status, known vs unknown |
| [docs/tools.md](tools.md) | Build, CI and test commands actually present in the repo |
| [docs/data-and-licences.md](data-and-licences.md) | SD card data paths, inputs/outputs, licences and provenance |
| [docs/architecture.md](architecture.md) | Runtime architecture, playback/sleep flow, file formats |
| [docs/roadmap.md](roadmap.md) | Planned tasks found in the repo and the tick protocol for PC agents |
| [docs/handoff-prompt.md](handoff-prompt.md) | Paste-ready prompt for a brand-new agent session |

`docs/reports.md` is not present because no generated reports or logs are checked into this repository. CI logs and the `boot.firm` artifact live on GitHub Actions. If generated text reports start being committed, add `docs/reports.md` and list it here.

## If you change X, update Y

| If you change... | Also update... |
| --- | --- |
| `sysmodules/rosalina/source/music/music_player.c`, `include/music.h`, `include/music_internal.h` | `docs/architecture.md`, `docs/code-map.md`, `docs/state.md`; `docs/tools.md` if build inputs change; `TESTING.md` if controls/behaviour change; `README.md` if user-visible |
| `sysmodules/rosalina/source/music/music_csnd.c`, `include/music_csnd.h` | `docs/architecture.md` (CSND model), `docs/code-map.md`, `README.md` ("Notes and limits"), `TESTING.md` (background/Stop checks) |
| `sysmodules/rosalina/source/music/music_mp3.c`, `include/music_mp3.h`, `include/minimp3.h` | `docs/architecture.md` (decoder/formats), `docs/code-map.md`, `docs/data-and-licences.md` if vendored code or licence changes, `README.md` format limits |
| `sysmodules/rosalina/source/music/music_playlist.c` | `docs/architecture.md` (scan/order/limits), `docs/code-map.md`, `README.md` limits |
| `sysmodules/rosalina/source/music/music_config.c` (`/luma/music.ini`) | `docs/architecture.md` (config format), `docs/data-and-licences.md` (data paths), `docs/code-map.md`, `README.md` settings line, `TESTING.md` persistence check |
| `sysmodules/rosalina/source/menus/music.c`, `include/menus/music.h` | `docs/code-map.md`, `docs/architecture.md` (UI controls), `TESTING.md` controls/boot checks, `README.md` controls table if changed |
| `sysmodules/rosalina/source/menus.c` (menu insertion) | `docs/code-map.md`, `TESTING.md` boot/menu checks |
| `sysmodules/rosalina/source/main.c`, `source/menu.c`, `include/menu.h` (sleep/lid/backlight/pause manager) | `docs/architecture.md`, `docs/code-map.md`, `TESTING.md` lid/sleep checks, `README.md` limits |
| `k11_extension/source/synchronization.c` (thread lock mask / CSND exemption) | `docs/architecture.md`, `docs/code-map.md`, `docs/state.md`, `TESTING.md` background/lid checks |
| `sysmodules/rosalina/rosalina.rsf` (service access, e.g. `csnd:SND`) | `docs/architecture.md`, `docs/code-map.md` |
| `sysmodules/rosalina/Makefile` | `docs/tools.md`, `docs/code-map.md` |
| Root `Makefile`, `sysmodules/Makefile`, component Makefiles | `docs/tools.md`, `docs/code-map.md`, `README.md` build section if user-facing |
| `.github/workflows/build.yml` | `docs/tools.md`, `docs/state.md` (latest build status), `README.md` install/build pointer |
| `.gitignore` | `AGENTS.md` rule 5 coverage list, `docs/tools.md` if command behaviour changes |
| `README.md` | This index if a new doc is referenced, `docs/handoff-prompt.md` if setup/install changes, `docs/state.md` if user-visible status changes |
| `TESTING.md` | `docs/tools.md`, `docs/state.md` (verification status) |
| `docs/roadmap.md` | `docs/state.md` Next step, this index |
| Any doc in `docs/` or `AGENTS.md` / `CLAUDE.md` | This index if names/links change |
| Other Rosalina sources (`source/gdb/*`, other `source/menus/*`, `source/plugin/*`, `errdisp.c`, etc.) | Upstream code: `docs/code-map.md` status note; `docs/state.md` only if the fork's behaviour/status changes |
| `arm9/`, `arm11/`, `k11_extension/` (other than the file above), `sysmodules/{loader,pm,pxi,sm}/`, `img/` | Upstream code/assets: `docs/code-map.md`; licence docs if headers/licence files change |
| `LICENSE`, vendored files (`minimp3.h`, `sysmodules/loader/LICENSE`, `arm9/source/fatfs/*`) | `docs/data-and-licences.md`, `AGENTS.md` rule 7 if constraints change |

## House rules

- Show only what you can verify in the repository or in a command you ran; label anything else `Unverified` or `Unknown`.
- Mark guesses explicitly; never present an inference as a fact.
- Record what was actually run (command and result) and what was not run (for example hardware tests without a console).
- Keep one fact in one place: link to README/AGENTS instead of duplicating instructions that would drift.
- No secrets, local absolute paths, MP3s, dumps, logs or build artefacts in docs; use `<PLACEHOLDER>` names from `AGENTS.md`.
- Keep `docs/state.md` short and current after every change or finished task.
