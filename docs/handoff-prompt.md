You are continuing work on the Luma3DS fork `Luma3DS-RosalinaMusic` (a background MP3 player added to Rosalina for Old 3DS/2DS). Work from the real repository only; never invent facts.

## Where things are

- Repository on this PC: `<PC_REPO_PATH>` (git repo, remote `origin` = https://github.com/Dante102324/Luma3DS-RosalinaMusic). This folder was not filled in when the handoff prompt was written; confirm the real path first.
- 3DS SD card root (when mounted): `<SD_CARD_ROOT>` — the console reads `/music` and `/luma/music.ini` from here, and `boot.firm` goes at the SD card root.
- Test MP3 folder on this PC: `<TEST_MP3_DIR>` — use it to fill the test set described in `TESTING.md`.
- Optional console ftpd address for copying files over Wi-Fi: `<THREE_DS_FTP_ADDRESS>` (not stored in the repo).
- Toolchain: a local build needs `DEVKITPRO` and `DEVKITARM` set, with `makerom` and `firmtool` in `PATH` (see README "Building from source"). The verified build path is the GitHub Actions workflow `Build boot.firm`, which builds in `devkitpro/devkitarm:latest` and uploads artifact `RosalinaMusic-boot.firm`. A local Windows build was not verified in the repo.

## Reading order (do this before touching anything)

1. `AGENTS.md` — rules, layout, placeholders, commit checklist.
2. `CLAUDE.md` — short pointer (doc rule first).
3. `docs/state.md` — Done / In progress / Open questions / Next step.
4. `docs/README.md` — docs index and "if you change X, update Y" map.
5. Then read `docs/architecture.md`, `docs/code-map.md`, `docs/tools.md`, `docs/data-and-licences.md`, `docs/roadmap.md`, `README.md` and `TESTING.md` as needed for the task.

## Setup

1. `git pull` first (required).
2. Verify the tree builds: either wait for / check the GitHub Actions `Build boot.firm` run for the commit, or run `make` in `<PC_REPO_PATH>` if the devkitARM environment is set up. Do not claim a build passed unless you saw it pass.
3. Prepare hardware test files per `TESTING.md` ("Before flashing") using `<TEST_MP3_DIR>` and `<SD_CARD_ROOT>`.

## Current work

Commit `e55c573` on `master` contains the stereo CSND playback and pause-order fixes; the CI build passes, but playback has **not** been verified on real hardware since the stereo fix. Details and open questions are in `docs/state.md`.

## Exact first task

1. `git pull`.
2. Get `boot.firm` for the latest `master` commit (from the latest successful Actions run artifact `RosalinaMusic-boot.firm`, or build locally).
3. Run the full `TESTING.md` checklist on a real Old 3DS/2DS with that build (back up the existing SD card `boot.firm` first).
4. Record the result in `docs/state.md`: what passed, what failed, which checklist items ran, which did not, and update Open questions and Next step. If hardware is unavailable, say so explicitly instead of guessing, and work the next verifiable item from `docs/state.md`.
5. Only after verification, move to the next item in `docs/roadmap.md` / `docs/state.md`.

## Committing generated reports

No generated reports or logs are checked into the repo today. If a task produces a written test/build report: keep raw binaries, dumps and logs out of git (`boot.firm`, `*.dmp`, `build/` are ignored; plain logs and MP3s are **not**), commit only a short Markdown summary under `docs/reports/` with the date, commit hash, commands actually run and results, create `docs/reports.md` as an index if it does not exist, and link it from `docs/README.md`. Use commit messages matching the repo style: `scope: short summary` (e.g. `docs: ...`, `rosalina: ...`).

## Non-optional rules

- Pull first (`git pull`) before working.
- Prove the baseline first using the real safety net: clean build (`make` or GitHub Actions) plus the manual `TESTING.md` checks on hardware for audio/sleep/menu changes.
- Update docs after every change and every finished task (`docs/state.md` plus the files named in the `docs/README.md` map).
- Work in plan/roadmap order (`docs/roadmap.md`, `docs/state.md`); do not start unrelated work.
- Never invent facts: cite files/lines or run the command; mark `Unknown` / `Unverified`.
- Never commit artefacts, dumps, MP3s, logs, backups, secrets or local paths.
- State exactly what you ran and what you could not run (e.g. no hardware).
- Follow `AGENTS.md` rules, including GPLv3 licence and Old 3DS/2DS platform constraints.
