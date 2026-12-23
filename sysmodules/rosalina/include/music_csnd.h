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

bool MusicCsnd_Start(u32 rateHz, const void *buf0, u32 bytes0,
                     const void *buf1, u32 bytes1, u32 totalBytes, u8 volume);
bool MusicCsnd_UpdateBlock(const void *buf, u32 bytes);
bool MusicCsnd_GetState(u32 *currentPhys, bool *active);

void MusicCsnd_SetVolume(u8 volume);
void MusicCsnd_Pause(bool pause);
void MusicCsnd_Stop(void);
