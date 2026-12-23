/*
 * Rosalina background music player - CSND output.
 * GPLv3, see LICENSE.
 */

#pragma once

#include <3ds/types.h>
#include <stdbool.h>

bool MusicCsnd_Init(void);
bool MusicCsnd_IsReady(void);
void MusicCsnd_Shutdown(void);

/// Starts a stereo pair. CSND channels are mono, so left/right are played on
/// two synchronized channels. bytes1 == 0 means "no second buffer" (block 1
/// repeats block 0).
bool MusicCsnd_Start(u32 rateHz,
                     const void *left0, const void *left1,
                     const void *right0, const void *right1,
                     u32 bytes0, u32 bytes1, u8 volume);
bool MusicCsnd_UpdateBlock(const void *left, const void *right, u32 bytes);
bool MusicCsnd_GetState(u32 *currentPhys, bool *active);

void MusicCsnd_SetVolume(u8 volume);
void MusicCsnd_Pause(bool pause);
void MusicCsnd_Stop(void);
