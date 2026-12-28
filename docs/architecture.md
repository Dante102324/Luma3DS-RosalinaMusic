# Architecture and formats

What exists and how it fits together, based on the repository code. Items not verifiable from the repo/history are marked `Unverified` or `Unknown`.

## Build and boot chain (known)

1. Top-level `Makefile` builds `sysmodules` (loader, sm, pm, pxi, rosalina CXIs concatenated into `sysmodules.bin`), `arm11`, `arm9`, `k11_extension`.
2. `firmtool build boot.firm` packs `sysmodules.bin`, `arm11.elf`, `arm9.elf`, `k11_extension.elf` into `boot.firm`.
3. User copies `boot.firm` to the SD card root; boot9strap runs it. Upstream Luma3DS components load/patch the system; Rosalina is a custom KIP (see README "Components").

## Music player inside Rosalina (fork)

- **Init:** `MusicPlayer_Init()` in `sysmodules/rosalina/source/main.c` prepares player state; `MusicPlayer_CreateThread()` creates the music thread (priority 48, stack `0x6000` per `music_player.c`).
- **Control API:** Rosalina menu and sleep code call `MusicPlayer_PlayPause/Next/Previous/Stop/Rescan/ToggleShuffle/AdjustVolume`; the thread processes requests in `processRequests()` and advances playback in `playbackTick()`.
- **Buffers:** double-buffered stereo PCM, `s_pcmLeft[2][8192]` and `s_pcmRight[2][8192]`; playback waits on the current CSND block with a 2 ms fallback margin, 10 ms drain margin, and queues a 256-frame silent tail at track end.
- **Decoder:** `music_mp3.c` wraps minimp3 (`MINIMP3_ONLY_MP3`), skips ID3v2, refills a 4096-byte input buffer, and returns deinterleaved left/right frames from `MusicMp3_Read()`.
- **Playlist:** `music_playlist.c` scans the configured folder recursively (depth 8, batches of 8, case-insensitive `.mp3`, skips paths over 254 bytes), capped at 512 tracks and a 64 KB path pool. Order is folder order or xorshift-shuffled; shuffle plays every track once per pass, reshuffles at pass end, avoids immediate repeat, and rebuilds around the current track when toggled.
- **State/errors:** status and error enums are in `include/music.h`; errors surface on the Rosalina music page and retry with A.

## CSND audio model (known; hardware verification pending)

- CSND sound channels are mono. The player acquires two free channels via `csndInit()`, picks the two highest free channels, and feeds left/right separately from the deinterleaved decoder output (`music_csnd.c`).
- libctru exposes no public per-channel release API, so the CSND session holds the channels that were free at start until Stop; `MusicCsnd_Shutdown()` stops playback and calls `csndExit()`. Consequence: CSND-using apps/games can lose sound or interrupt playback while the player is active (README "Notes and limits").
- Stop and pause apply short waits (25 ms stop fade; 20 ms pause wait in `MusicCsnd_Pause(true)`) to avoid cutting buffers early. Pause order was fixed in `e55c573` so resume never frees a playing buffer early.

## Rosalina UI and sleep integration (fork)

- `source/menus.c` inserts `Music player...` at `rosalinaMenu.items[4]`; Plugin Loader remains index 3. `source/menus/music.c` draws state/track/folder/errors and refreshes every 250 ms. Controls: A Play/Pause, Y Next, X Previous, START Stop, SELECT Rescan, UP Shuffle, L/R Volume, B Back.
- `source/menu.c` / `include/menu.h` provide a shared pause manager with app-thread and audio-thread ref counts; closing the Rosalina menu calls `MusicPower_OnRosalinaMenuClosed()`.
- `source/main.c` handles lid-closed audio playback: while music is active, PTM sleep requests are denied, app and DSP threads are paused through the kernel lock, GSP stays alive, and backlights are blanked/restored. When paused/stopped, normal sleep resumes. Shell notification IDs `0x213`/`0x214` are used for lid open/close handling (`Unknown` if upstream documentation defines these IDs; values are from code).
- `k11_extension/source/synchronization.c`: the Rosalina thread-lock predicate locks user processes and DSP (`lowTitleId == 0x1A02`) but not CSND (`0x2702` removed) so audio keeps running while app threads are paused.
- `rosalina.rsf` grants `csnd:SND` service access.

## Configuration format: `/luma/music.ini`

- Plain key/value text handled by `music_config.c`: `folder` (default `/music`), `volume` (default `80`), `shuffle` (default on).
- Folder is sanitised (leading `sdmc:`, trailing slashes removed). Volume/shuffle changes are saved back to SD. Exact parsing of malformed lines/unknown keys: read `music_config.c`.

## SD card paths

| Path | Use |
| --- | --- |
| `/music` | Default MP3 folder, scanned recursively |
| `/luma/music.ini` | Player settings |
| SD card root `/boot.firm` | Firmware entry point replaced by this fork's build |
| `/luma/config.ini` | Upstream Luma3DS settings |
| `/luma/payloads` | Upstream chainloader payloads |

## Known vs unknown

- **Known from code/history:** build chain, music thread/player state machine, decoder/playlist/config behaviour, CSND channel handling, menu insertion and controls, sleep/lid hooks, kernel CSND exemption, CI workflow, licences listed in [data-and-licences.md](data-and-licences.md).
- **Hardware-unverified:** clean stereo playback, pause/resume timing, CSND conflicts with other apps, lid-closed audio-awake reliability and battery drain on real Old 3DS/2DS hardware after `e55c573`. See [state.md](state.md) and `TESTING.md`.
- **Upstream internals not documented here:** detailed Rosalina GDB stub, plugin loader, arm9/arm11/k11 internals and Luma3DS configuration format; see upstream README and source files.
- **Windows local build:** not verified in the repository.
