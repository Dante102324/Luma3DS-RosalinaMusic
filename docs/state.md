# State

As of commit `e55c573` on `master`.

## Done

- Background MP3 player integrated into the Rosalina KIP: player thread/state machine, vendored minimp3 decoder, recursive playlist scan and shuffle, `/luma/music.ini` settings, stereo playback through two synchronized mono CSND channels, `Music player...` Rosalina page, lid-closed audio-awake mode (sleep denied, app/DSP threads paused, backlight control), and a kernel lock exemption for the CSND sysmodule. Commits through `e55c573`.
- `README.md` music player section (install, controls, notes/limits, build) and `TESTING.md` manual hardware checklist.
- `.github/workflows/build.yml` builds `boot.firm` on push to `master` and `workflow_dispatch`, uploading artifact `RosalinaMusic-boot.firm`. Latest recorded successful run: `51438842372` on `e55c573` (per chat record; check Actions for newer runs).
- Multi-agent documentation system (`AGENTS.md`, `CLAUDE.md`, `docs/`).

## In progress

- None committed.
- **Unverified on hardware:** playback after the stereo CSND fix (`d361391`) and pause-order fix (`e55c573`). Only the CI build has passed for these commits; no on-console result is recorded in the repo.

## Open questions

1. Does `e55c573` play clean stereo on a real Old 3DS/2DS across the `TESTING.md` matrix (44.1/48/32 kHz, mono/stereo, 320 kbps, VBR, ID3v2, corrupt file)?
2. Do CPU-heavy games still stutter, and do high-bitrate/48 kHz files need further optimisation on Old 3DS?
3. How do CSND-using apps/games (e.g. HOME Menu UI sounds) behave while playing and after Stop?
4. Is lid-closed audio-awake mode reliable (screen blank/restore, game resume, sleep denial) and is battery drain acceptable?
5. Should DS/GBA mode be implemented next (README says planned for a later release)?

## Next step

Run the [TESTING.md](../TESTING.md) checklist on a real Old 3DS/2DS with `boot.firm` from the latest `Build boot.firm` run (commit `e55c573` or newer), record pass/fail and hardware notes here, and update the open questions above. No agent should claim audio/sleep behaviour without this.
