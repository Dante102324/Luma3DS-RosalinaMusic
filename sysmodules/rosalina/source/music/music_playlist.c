/*
 * Rosalina background music player - folder scanning and shuffle order.
 * GPLv3, see LICENSE.
 */

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "music_internal.h"

#define MUSIC_SCAN_MAX_DEPTH 8
#define MUSIC_SCAN_BATCH     8

static FS_DirectoryEntry s_entries[MUSIC_SCAN_BATCH];
static u64 s_rngState = 0x9E3779B97F4A7C15ULL;

static u32 nextRand(void)
{
    s_rngState ^= s_rngState >> 12;
    s_rngState ^= s_rngState << 25;
    s_rngState ^= s_rngState >> 27;
    return (u32)((s_rngState * 2685821657736338717ULL) >> 32);
}

static u32 strlen16(const u16 *str)
{
    const u16 *end = str;
    while (*end)
        end++;
    return (u32)(end - str);
}

static bool isMp3Name(const u16 *name, u32 len)
{
    if (len < 4)
        return false;

    return name[len - 4] == '.' &&
           (name[len - 3] == 'm' || name[len - 3] == 'M') &&
           (name[len - 2] == 'p' || name[len - 2] == 'P') &&
           name[len - 1] == '3';
}

static bool joinPath(char *out, u32 outSize, const char *dir, const char *name)
{
    size_t len = strlen(dir);
    int n = snprintf(out, outSize, "%s%s%s", dir, (len > 0 && dir[len - 1] == '/') ? "" : "/", name);
    return n > 0 && (u32)n < outSize;
}

static void addTrack(MusicPlaylist *pl, const char *path)
{
    u32 len = (u32)strlen(path);
    if (pl->count >= MUSIC_MAX_TRACKS || pl->poolUsed + len + 1 > MUSIC_PATH_POOL_SIZE)
    {
        pl->full = true;
        return;
    }

    pl->offsets[pl->count] = pl->poolUsed;
    memcpy(pl->pool + pl->poolUsed, path, len + 1);
    pl->poolUsed += len + 1;
    pl->count++;
}

static void scanDir(MusicPlaylist *pl, FS_Archive archive, const char *dirPath, int depth, const volatile bool *cancelFlag)
{
    if (depth > MUSIC_SCAN_MAX_DEPTH || (cancelFlag != NULL && *cancelFlag))
        return;

    Handle dir = 0;
    if (R_FAILED(FSUSER_OpenDirectory(&dir, archive, fsMakePath(PATH_ASCII, dirPath))))
        return;

    for (;;)
    {
        if (cancelFlag != NULL && *cancelFlag)
            break;

        u32 entries = 0;
        Result res = FSDIR_Read(dir, &entries, MUSIC_SCAN_BATCH, s_entries);
        if (R_FAILED(res) || entries == 0)
            break;

        for (u32 i = 0; i < entries; i++)
        {
            if (cancelFlag != NULL && *cancelFlag)
                break;

            FS_DirectoryEntry *entry = &s_entries[i];
            u32 nameLen = strlen16(entry->name);
            if (nameLen == 0)
                continue;
            if (entry->name[0] == '.' && (nameLen == 1 || (nameLen == 2 && entry->name[1] == '.')))
                continue;

            bool isDir = (entry->attributes & FS_ATTRIBUTE_DIRECTORY) != 0;
            if (!isDir && !isMp3Name(entry->name, nameLen))
                continue;
            if (isDir && depth >= MUSIC_SCAN_MAX_DEPTH)
                continue;

            char nameUtf8[256];
            int n = utf16_to_utf8((u8 *)nameUtf8, entry->name, sizeof(nameUtf8) - 1);
            if (n <= 0 || (u32)n >= sizeof(nameUtf8))
                continue;
            nameUtf8[n] = 0;

            char child[MUSIC_FOLDER_MAX];
            if (!joinPath(child, sizeof(child), dirPath, nameUtf8))
                continue;
            if (strlen(child) > 254)
                continue;

            if (isDir)
                scanDir(pl, archive, child, depth + 1, cancelFlag);
            else
                addTrack(pl, child);
        }
    }

    FSDIR_Close(dir);
}

void MusicPlaylist_Clear(MusicPlaylist *pl)
{
    pl->poolUsed = 0;
    pl->count = 0;
    pl->orderPos = 0;
    pl->full = false;
}

void MusicPlaylist_Init(MusicPlaylist *pl)
{
    u64 seed = svcGetSystemTick() ^ 0x9E3779B97F4A7C15ULL;
    s_rngState = seed != 0 ? seed : 0x9E3779B97F4A7C15ULL;
    MusicPlaylist_Clear(pl);
}

bool MusicPlaylist_Scan(MusicPlaylist *pl, const char *folder, const volatile bool *cancelFlag, MusicError *outError)
{
    if (outError != NULL)
        *outError = MUSIC_ERROR_NONE;

    MusicPlaylist_Clear(pl);

    FS_Archive archive = 0;
    if (R_FAILED(FSUSER_OpenArchive(&archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""))))
    {
        if (outError != NULL)
            *outError = MUSIC_ERROR_SD;
        return false;
    }

    Handle root = 0;
    if (R_FAILED(FSUSER_OpenDirectory(&root, archive, fsMakePath(PATH_ASCII, folder))))
    {
        FSUSER_CloseArchive(archive);
        if (outError != NULL)
            *outError = MUSIC_ERROR_NO_FOLDER;
        return false;
    }
    FSDIR_Close(root);

    scanDir(pl, archive, folder, 0, cancelFlag);
    FSUSER_CloseArchive(archive);

    if (cancelFlag != NULL && *cancelFlag)
    {
        MusicPlaylist_Clear(pl);
        return false;
    }

    if (pl->count == 0)
    {
        if (outError != NULL)
            *outError = MUSIC_ERROR_NO_TRACKS;
        return false;
    }

    return true;
}

const char *MusicPlaylist_TrackPath(const MusicPlaylist *pl, u16 index)
{
    if (index >= pl->count)
        return NULL;
    return pl->pool + pl->offsets[index];
}

s32 MusicPlaylist_Find(const MusicPlaylist *pl, const char *path)
{
    if (path == NULL || path[0] == 0)
        return -1;

    for (u16 i = 0; i < pl->count; i++)
    {
        if (strcmp(pl->pool + pl->offsets[i], path) == 0)
            return (s32)i;
    }
    return -1;
}

void MusicPlaylist_BuildOrder(MusicPlaylist *pl, bool shuffle, s32 firstTrack, s32 avoidTrack)
{
    if (pl->count == 0)
    {
        pl->orderPos = 0;
        return;
    }

    for (u16 i = 0; i < pl->count; i++)
        pl->order[i] = i;

    if (shuffle)
    {
        for (u16 i = pl->count; i > 1; i--)
        {
            u16 j = (u16)(nextRand() % i);
            u16 tmp = pl->order[i - 1];
            pl->order[i - 1] = pl->order[j];
            pl->order[j] = tmp;
        }

        if (firstTrack >= 0 && (u32)firstTrack < pl->count)
        {
            for (u16 i = 0; i < pl->count; i++)
            {
                if (pl->order[i] == (u16)firstTrack)
                {
                    u16 tmp = pl->order[0];
                    pl->order[0] = pl->order[i];
                    pl->order[i] = tmp;
                    break;
                }
            }
        }
        else if (avoidTrack >= 0 && (u32)avoidTrack < pl->count && pl->count > 1 && pl->order[0] == (u16)avoidTrack)
        {
            u16 tmp = pl->order[0];
            pl->order[0] = pl->order[1];
            pl->order[1] = tmp;
        }

        pl->orderPos = 0;
    }
    else
    {
        if (firstTrack >= 0 && (u32)firstTrack < pl->count)
            pl->orderPos = (u16)firstTrack;
        else
            pl->orderPos = 0;
    }
}

void MusicPlaylist_RebuildForTrack(MusicPlaylist *pl, bool shuffle, u16 currentTrack)
{
    if (pl->count == 0 || currentTrack >= pl->count)
    {
        MusicPlaylist_BuildOrder(pl, shuffle, -1, -1);
        return;
    }

    for (u16 i = 0; i < pl->count; i++)
        pl->order[i] = i;

    if (shuffle)
    {
        pl->order[0] = currentTrack;
        u16 pos = 1;
        for (u16 i = 0; i < pl->count; i++)
        {
            if (i != currentTrack)
                pl->order[pos++] = i;
        }

        for (u16 i = pl->count; i > 2; i--)
        {
            u16 j = (u16)(1 + nextRand() % (i - 1));
            u16 tmp = pl->order[i - 1];
            pl->order[i - 1] = pl->order[j];
            pl->order[j] = tmp;
        }

        pl->orderPos = 0;
    }
    else
    {
        pl->orderPos = currentTrack;
    }
}

s32 MusicPlaylist_Next(MusicPlaylist *pl, bool shuffle)
{
    if (pl->count == 0)
        return -1;

    u16 current = pl->order[pl->orderPos];
    if (pl->orderPos + 1 < pl->count)
    {
        pl->orderPos++;
    }
    else if (shuffle)
    {
        MusicPlaylist_BuildOrder(pl, true, -1, current);
    }
    else
    {
        pl->orderPos = 0;
    }

    return (s32)pl->order[pl->orderPos];
}

s32 MusicPlaylist_Previous(MusicPlaylist *pl)
{
    if (pl->count == 0)
        return -1;

    if (pl->orderPos > 0)
        pl->orderPos--;
    else
        pl->orderPos = (u16)(pl->count - 1);

    return (s32)pl->order[pl->orderPos];
}
