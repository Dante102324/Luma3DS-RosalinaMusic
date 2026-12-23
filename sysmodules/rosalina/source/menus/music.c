/*
 * Rosalina background music player - menu page.
 * GPLv3, see LICENSE.
 */

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "draw.h"
#include "menu.h"
#include "menus/music.h"
#include "music.h"

static void fitCopy(char *dst, u32 dstSize, const char *src, u32 maxChars)
{
    if (dstSize == 0)
        return;
    if (maxChars >= dstSize)
        maxChars = dstSize - 1;

    u32 len = (u32)strlen(src);
    if (len <= maxChars)
    {
        memcpy(dst, src, len + 1);
        return;
    }

    if (maxChars <= 3)
    {
        memcpy(dst, src, maxChars);
        dst[maxChars] = 0;
        return;
    }

    u32 keep = maxChars - 3;
    memcpy(dst, src, keep);
    dst[keep] = '.';
    dst[keep + 1] = '.';
    dst[keep + 2] = '.';
    dst[keep + 3] = 0;
}

static const char *stateName(MusicState state)
{
    switch (state)
    {
        case MUSIC_STATE_SCANNING: return "Scanning";
        case MUSIC_STATE_PLAYING:  return "Playing";
        case MUSIC_STATE_PAUSED:   return "Paused";
        case MUSIC_STATE_ERROR:    return "Error";
        case MUSIC_STATE_STOPPED:
        default:                   return "Stopped";
    }
}

static void drawMusicPage(const MusicStatus *st)
{
    char raw[256];
    char line[64];

    Draw_DrawString(10, 10, COLOR_TITLE, "Rosalina -- Music player");

    snprintf(raw, sizeof(raw), "State: %s", stateName(st->state));
    fitCopy(line, sizeof(line), raw, 50);
    Draw_DrawString(10, 30, st->state == MUSIC_STATE_ERROR ? COLOR_RED : COLOR_WHITE, line);

    if (st->state == MUSIC_STATE_SCANNING)
    {
        Draw_DrawString(10, 44, COLOR_WHITE, "Reading MP3 files, please wait...");
    }
    else if (st->trackCount > 0)
    {
        snprintf(raw, sizeof(raw), "Track %lu/%lu  Shuffle: %s  Vol: %u%%",
                 (unsigned long)st->trackIndex, (unsigned long)st->trackCount,
                 st->shuffle ? "On" : "Off", (unsigned)st->volume);
        fitCopy(line, sizeof(line), raw, 50);
        Draw_DrawString(10, 44, COLOR_WHITE, line);
    }
    else
    {
        snprintf(raw, sizeof(raw), "Shuffle: %s  Vol: %u%%",
                 st->shuffle ? "On" : "Off", (unsigned)st->volume);
        Draw_DrawString(10, 44, COLOR_WHITE, raw);
    }

    snprintf(raw, sizeof(raw), "Now: %s", st->track[0] != 0 ? st->track : "-");
    fitCopy(line, sizeof(line), raw, 50);
    Draw_DrawString(10, 58, COLOR_WHITE, line);

    snprintf(raw, sizeof(raw), "Folder: %s", st->folder[0] != 0 ? st->folder : MUSIC_DEFAULT_FOLDER);
    fitCopy(line, sizeof(line), raw, 50);
    Draw_DrawString(10, 72, COLOR_WHITE, line);

    if (st->state == MUSIC_STATE_ERROR)
    {
        const char *first = "Unknown error.";
        const char *second = NULL;

        switch (st->error)
        {
            case MUSIC_ERROR_NO_FOLDER:
                first = "Folder not found:";
                second = st->folder;
                break;
            case MUSIC_ERROR_NO_TRACKS:
                first = "No MP3 files in folder:";
                second = st->folder;
                break;
            case MUSIC_ERROR_SD:
                first = "SD card read error.";
                break;
            case MUSIC_ERROR_CSND:
                first = "CSND audio unavailable or busy.";
                break;
            case MUSIC_ERROR_DECODE:
                first = "No playable MP3 files.";
                break;
            default:
                break;
        }

        fitCopy(line, sizeof(line), first, 50);
        Draw_DrawString(10, 90, COLOR_RED, line);
        if (second != NULL)
        {
            fitCopy(line, sizeof(line), second, 50);
            Draw_DrawString(10, 102, COLOR_RED, line);
        }
    }
    else if (st->playlistFull)
    {
        Draw_DrawString(10, 90, COLOR_WHITE, "Playlist full; some files were skipped.");
    }

    Draw_DrawString(10, 122, COLOR_TITLE, "A  Play / Pause");
    Draw_DrawString(10, 134, COLOR_WHITE, "Y  Next track       X  Previous track");
    Draw_DrawString(10, 146, COLOR_WHITE, "START  Stop          SELECT  Rescan folder");
    Draw_DrawString(10, 158, COLOR_WHITE, "UP  Toggle shuffle   L/R  Volume -/+");
    Draw_DrawString(10, 170, COLOR_WHITE, "B  Back");
}

void RosalinaMenu_MusicPlayer(void)
{
    bool upWasHeld = true;
    MusicStatus status;

    while (!menuShouldExit)
    {
        status = MusicPlayer_GetStatus();

        Draw_Lock();
        Draw_ClearFramebuffer();
        Draw_FlushFramebuffer();
        drawMusicPage(&status);
        Draw_FlushFramebuffer();
        Draw_Unlock();

        u32 pressed = waitInputWithTimeout(250);
        if (menuShouldExit)
            break;

        bool upHeld = (hidKeysHeld() & KEY_UP) != 0;
        bool upPressed = upHeld && !upWasHeld;
        upWasHeld = upHeld;

        if (pressed & KEY_B)
            break;
        if (pressed & KEY_A)
            MusicPlayer_PlayPause();
        if (pressed & KEY_Y)
            MusicPlayer_Next();
        if (pressed & KEY_X)
            MusicPlayer_Previous();
        if (pressed & KEY_START)
            MusicPlayer_Stop();
        if (pressed & KEY_SELECT)
            MusicPlayer_Rescan();
        if (upPressed)
            MusicPlayer_ToggleShuffle();
        if (pressed & KEY_R)
            MusicPlayer_AdjustVolume(5);
        if (pressed & KEY_L)
            MusicPlayer_AdjustVolume(-5);
    }
}
