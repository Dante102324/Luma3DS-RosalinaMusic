/*
 * Rosalina background music player.
 *
 * This file is part of the Rosalina Music fork of Luma3DS and is licensed
 * under the GNU GPLv3, like the rest of Luma3DS.
 */

#pragma once

#include <3ds/types.h>
#include <stdbool.h>
#include "MyThread.h"

#define MUSIC_MAX_TRACKS        512
#define MUSIC_PATH_POOL_SIZE    (64 * 1024)
#define MUSIC_TRACK_NAME_LEN    128
#define MUSIC_FOLDER_LEN        128
#define MUSIC_FOLDER_MAX        256
#define MUSIC_CONFIG_PATH       "/luma/music.ini"
#define MUSIC_DEFAULT_FOLDER    "/music"

#define MUSIC_PCM_FRAMES        8192
#define MUSIC_CSND_CHANNEL      31

typedef enum MusicState
{
    MUSIC_STATE_STOPPED = 0,
    MUSIC_STATE_SCANNING,
    MUSIC_STATE_PLAYING,
    MUSIC_STATE_PAUSED,
    MUSIC_STATE_ERROR,
} MusicState;

typedef enum MusicError
{
    MUSIC_ERROR_NONE = 0,
    MUSIC_ERROR_NO_FOLDER,
    MUSIC_ERROR_NO_TRACKS,
    MUSIC_ERROR_SD,
    MUSIC_ERROR_CSND,
    MUSIC_ERROR_DECODE,
} MusicError;

typedef struct MusicStatus
{
    MusicState state;
    MusicError error;
    char track[MUSIC_TRACK_NAME_LEN];
    char folder[MUSIC_FOLDER_LEN];
    u32 trackIndex; ///< 1-based position in the current play order, 0 when stopped
    u32 trackCount;
    u8 volume;      ///< 0-100
    bool shuffle;
    bool playlistFull;
} MusicStatus;

void MusicPlayer_Init(void);
MyThread *MusicPlayer_CreateThread(void);

void MusicPlayer_PlayPause(void);
void MusicPlayer_Next(void);
void MusicPlayer_Previous(void);
void MusicPlayer_Stop(void);
void MusicPlayer_Rescan(void);
void MusicPlayer_ToggleShuffle(void);
void MusicPlayer_AdjustVolume(int delta);

MusicStatus MusicPlayer_GetStatus(void);
bool MusicPlayer_IsActive(void);
