/*
 * Rosalina background music player - internal configuration and playlist API.
 * GPLv3, see LICENSE.
 */

#pragma once

#include <3ds/types.h>
#include <stdbool.h>
#include "music.h"

typedef struct MusicConfig
{
    char folder[MUSIC_FOLDER_MAX];
    u8 volume;
    bool shuffle;
} MusicConfig;

void MusicConfig_SetDefaults(MusicConfig *cfg);
void MusicConfig_Load(MusicConfig *cfg);
void MusicConfig_Save(const MusicConfig *cfg);
void MusicConfig_SanitizeFolder(const char *in, char *out, u32 outSize);

typedef struct MusicPlaylist
{
    char pool[MUSIC_PATH_POOL_SIZE];
    u32 poolUsed;
    u32 offsets[MUSIC_MAX_TRACKS];
    u16 count;
    u16 order[MUSIC_MAX_TRACKS];
    u16 orderPos;
    bool full;
} MusicPlaylist;

void MusicPlaylist_Init(MusicPlaylist *pl);
void MusicPlaylist_Clear(MusicPlaylist *pl);
bool MusicPlaylist_Scan(MusicPlaylist *pl, const char *folder, const volatile bool *cancelFlag, MusicError *outError);
const char *MusicPlaylist_TrackPath(const MusicPlaylist *pl, u16 index);
s32 MusicPlaylist_Find(const MusicPlaylist *pl, const char *path);
void MusicPlaylist_BuildOrder(MusicPlaylist *pl, bool shuffle, s32 firstTrack, s32 avoidTrack);
void MusicPlaylist_RebuildForTrack(MusicPlaylist *pl, bool shuffle, u16 currentTrack);
s32 MusicPlaylist_Next(MusicPlaylist *pl, bool shuffle);
s32 MusicPlaylist_Previous(MusicPlaylist *pl);
