# Hardware test checklist

The GitHub Actions build compiles `boot.firm`, but audio and sleep behaviour can only be verified on a real Old 3DS/2DS. Use this checklist before treating a build as ready.

## Before flashing

- Back up the current `boot.firm` on the SD card.
- Download `RosalinaMusic-boot.firm` from the latest successful **Build boot.firm** run, unzip it, and copy `boot.firm` to the SD card root.
- Put a few test MP3s in `/music` and in at least one subfolder. Include 44.1 kHz, 48 kHz, 32 kHz, mono, stereo, a 320 kbps file, a VBR file, a file with ID3v2 tags, and one deliberately corrupt file. Keep the total count under 512.
- Keep a long MP3 available for glitch and lid-closed testing.

## Boot and menu

- [ ] The console boots normally and Rosalina still opens with `L + Down + Select`.
- [ ] `Music player...` appears in Rosalina; the Plugin loader entry is still in its old place.
- [ ] The page opens, shows `State: Stopped`, the `/music` folder, volume and Shuffle: On, and `B` returns to Rosalina.
- [ ] Nothing plays automatically at boot.

## Playback controls

- [ ] `A` scans `/music` and starts playback; the page shows the current filename and track position.
- [ ] Music continues after leaving Rosalina, and the game/app paused by Rosalina resumes.
- [ ] `A` pauses and resumes without restarting the track.
- [ ] `Y` and `X` switch tracks; `START` stops and releases the CSND session.
- [ ] `UP` toggles shuffle; turning it off plays in folder order, turning it on rebuilds the order around the current track.
- [ ] `L` and `R` change volume; the physical slider still controls master volume.
- [ ] `SELECT` rescans; the current track restarts if it still exists.
- [ ] Shuffle plays every track once per pass, reshuffles at the end, and does not immediately repeat the last track.
- [ ] The corrupt file is skipped; a folder with no MP3s, a missing folder and an unreadable SD card show errors; pressing `A` retries.
- [ ] Volume and shuffle persist across a reboot via `/luma/music.ini`; the folder can be changed in that file.

## Background use

- [ ] On the HOME Menu: start playback, close Rosalina, open a DSP-based game; the music keeps playing alongside game audio.
- [ ] Open Rosalina during the game: game audio pauses, music keeps playing, and Play/Pause, Next and Stop take effect while the menu is open.
- [ ] Switch between apps and the HOME Menu: music continues.
- [ ] Check a CPU-heavy Old 3DS game for frame pacing and audio dropouts; note the game and what you saw.
- [ ] Check an app or game that uses CSND (for example HOME Menu UI sounds); note whether CSND sound or the music is interrupted.
- [ ] After `START` (Stop), CSND-based apps started afterwards have their sound again.

## Lid closed and sleep

- [ ] With music playing and a game running, close the lid: screens turn off, the game does not advance, and music keeps playing.
- [ ] Open the lid: the screens turn on and the game resumes from where it paused.
- [ ] Close the lid while Rosalina is open and music is playing; reopen and confirm the menu closed, the game resumed and music is still playing.
- [ ] With music paused or stopped, closing the lid enters normal sleep and opening it wakes the console normally.
- [ ] With music playing and the lid open, choosing Sleep should keep the console awake and music playing (sleep is denied while playing by design).
- [ ] Note roughly how much battery is used during 30 minutes of lid-closed music playback.

## Recovery

- If the console does not boot with the new `boot.firm`, copy the backed-up stock `boot.firm` back to the SD card root. If needed, use the boot9strap chainloader or restore from a backup.
