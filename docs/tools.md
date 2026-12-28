# Tools and commands

Only commands and tools that exist in this repository. Nothing here was run during this documentation task unless stated.

## Prerequisites (from README "Building from source")

Source of truth: [README.md](../README.md#building-from-source). Required:

- git
- `makerom` in `PATH`
- `firmtool` installed (top-level `Makefile` checks `firmtool -v`)
- up-to-date devkitARM and libctru (devkitPro `3ds-dev` metapackage)

The GitHub Actions workflow installs its own toolchain in a container (see below). A local Windows build with devkitPro was **not verified** in this repository; mark it `Unverified` unless the agent actually runs it.

## Local build

From the repository root, with `DEVKITPRO`/`DEVKITARM` and the tools above configured:

| Command | What it does |
| --- | --- |
| `make` | Builds `sysmodules`, `arm11`, `arm9`, `k11_extension`, then links `boot.firm` with `firmtool` |
| `make clean` | Cleans subcomponent build outputs and removes `*.firm *.zip *.3dsx` at root |
| `make release` | Builds a release zip using `boot.firm` and `hbmenu.zip` (downloads `hbmenu.zip` from the latest devkitPro/3ds-hbmenu GitHub release via network) |
| `make -C sysmodules/rosalina` | Builds only Rosalina (`rosalina.cxi`); requires `DEVKITARM` and `makerom` |

`sysmodules/rosalina/Makefile` compiles with `-Wall -Wextra -Werror`; warnings break the build. `music_mp3.o` is built with `-O2` and extra warning suppressions; `draw.o` with `-O3`.

## CI build (verified path)

Workflow: `.github/workflows/build.yml`, name **Build boot.firm**. Runs on push to `master` and `workflow_dispatch`.

- Uses Docker image `devkitpro/devkitarm:latest`.
- Installs `python3-pip`, `firmtool` from `git+https://github.com/TuxSH/firmtool.git`, and makerom `v0.18.3` from `3DSGuy/Project_CTR`.
- Runs `make -j"$(nproc)"`.
- Uploads artifact `RosalinaMusic-boot.firm` containing `boot.firm` at the repository root.

Latest recorded build in the chat record: successful run `51438842372` on commit `e55c573`. Check GitHub Actions for newer runs.

## Tests and checks

- **Automated tests:** none in the repository.
- **Build check:** clean local `make` or the GitHub Actions workflow.
- **Hardware safety net:** [TESTING.md](../TESTING.md) manual checklist on a real Old 3DS/2DS (boot/menu, playback controls, background/DSP/CSND behaviour, lid/sleep, recovery). Audio, lid and CSND behaviour cannot be verified without hardware.

## Install / transfer (user steps, summary only)

Full steps: [README.md](../README.md#install) and [TESTING.md](../TESTING.md#before-flashing). In short: download `boot.firm` from the `RosalinaMusic-boot.firm` artifact, back up the existing SD card `boot.firm`, copy the new `boot.firm` to the SD card root, and put MP3s in `/music`. README mentions `ftpd` as the easiest way to copy files to the console.
