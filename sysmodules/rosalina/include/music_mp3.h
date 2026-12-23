/*
 * Rosalina background music player - MP3 stream decoder.
 * GPLv3, see LICENSE. minimp3 is CC0 (see minimp3.h).
 */

#pragma once

#include <3ds/types.h>
#include <stdbool.h>
#include "ifile.h"
#include "music.h"
#include "minimp3.h"

#define MUSIC_MP3_INPUT_SIZE 4096

typedef struct MusicMp3
{
    IFile file;
    bool fileOpen;
    bool eof;
    bool readError;

    mp3dec_t dec;
    mp3dec_frame_info_t info;

    u8 input[MUSIC_MP3_INPUT_SIZE];
    u32 inputPos;
    u32 inputLen;

    s16 framePcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    u32 frameSamples;
    u32 framePos;
    u8 frameChannels;

    u32 rate;
} MusicMp3;

bool MusicMp3_Open(MusicMp3 *mp3, const char *path, MusicError *outError);
void MusicMp3_Close(MusicMp3 *mp3);

/// Decodes up to maxFrames stereo frames, deinterleaved into left and right
/// mono buffers. Returns 0 only at end of stream or on an unreadable file.
u32 MusicMp3_Read(MusicMp3 *mp3, s16 *dstLeft, s16 *dstRight, u32 maxFrames);
u32 MusicMp3_Rate(const MusicMp3 *mp3);
