/*
 * Rosalina background music player - MP3 stream decoder.
 * GPLv3, see LICENSE. minimp3 is CC0 (see minimp3.h).
 */

#define MINIMP3_ONLY_MP3
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

#include <3ds.h>
#include <string.h>
#include "music_mp3.h"

static void mp3Refill(MusicMp3 *mp3)
{
    if (mp3->inputPos > 0)
    {
        u32 remaining = mp3->inputLen - mp3->inputPos;
        if (remaining > 0)
            memmove(mp3->input, mp3->input + mp3->inputPos, remaining);
        mp3->inputLen = remaining;
        mp3->inputPos = 0;
    }

    if (mp3->eof || mp3->inputLen >= sizeof(mp3->input))
        return;

    u32 want = (u32)sizeof(mp3->input) - mp3->inputLen;
    u64 total = 0;
    Result res = IFile_Read(&mp3->file, &total, mp3->input + mp3->inputLen, want);
    if (R_FAILED(res))
        mp3->readError = true;

    if (total == 0)
    {
        mp3->eof = true;
        return;
    }

    mp3->inputLen += (u32)total;
    if (total < want)
        mp3->eof = true;
}

static bool mp3DecodeNext(MusicMp3 *mp3)
{
    for (;;)
    {
        if (mp3->inputPos >= mp3->inputLen)
        {
            if (mp3->eof)
                return false;
            mp3Refill(mp3);
            if (mp3->inputLen == 0)
                return false;
        }

        int avail = (int)(mp3->inputLen - mp3->inputPos);
        int samples = mp3dec_decode_frame(&mp3->dec, mp3->input + mp3->inputPos, avail, mp3->framePcm, &mp3->info);

        u32 consumed = mp3->info.frame_bytes > 0 ? (u32)mp3->info.frame_bytes : 0;
        if (consumed > (u32)avail)
            consumed = (u32)avail;
        mp3->inputPos += consumed;

        if (samples > 0)
        {
            if ((mp3->info.channels != 1 && mp3->info.channels != 2) || mp3->info.hz <= 0)
                continue;

            mp3->frameSamples = (u32)samples;
            mp3->framePos = 0;
            mp3->frameChannels = (u8)mp3->info.channels;
            if (mp3->rate == 0)
                mp3->rate = (u32)mp3->info.hz;
            return true;
        }

        if (consumed == 0)
        {
            if (mp3->eof)
                return false;
            if (mp3->inputPos < mp3->inputLen)
            {
                if (avail >= (int)sizeof(mp3->input))
                    mp3->inputPos++;
                else
                    mp3Refill(mp3);
            }
            if (mp3->inputPos >= mp3->inputLen && mp3->eof)
                return false;
            continue;
        }

        if (mp3->inputPos >= mp3->inputLen && mp3->eof)
            return false;
    }
}

bool MusicMp3_Open(MusicMp3 *mp3, const char *path, MusicError *outError)
{
    memset(mp3, 0, sizeof(*mp3));
    if (outError != NULL)
        *outError = MUSIC_ERROR_NONE;

    if (R_FAILED(IFile_Open(&mp3->file, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, path), FS_OPEN_READ)))
    {
        if (outError != NULL)
            *outError = MUSIC_ERROR_SD;
        return false;
    }
    mp3->fileOpen = true;

    u64 fileSize = 0;
    IFile_GetSize(&mp3->file, &fileSize);

    u8 header[10];
    u64 total = 0;
    IFile_Read(&mp3->file, &total, header, sizeof(header));

    u64 start = 0;
    if (total >= sizeof(header) && header[0] == 'I' && header[1] == 'D' && header[2] == '3')
    {
        u32 tagSize = ((u32)(header[6] & 0x7F) << 21) |
                      ((u32)(header[7] & 0x7F) << 14) |
                      ((u32)(header[8] & 0x7F) << 7) |
                      ((u32)(header[9] & 0x7F));
        start = 10 + (u64)tagSize + ((header[5] & 0x10) != 0 ? 10u : 0u);
        if (fileSize > 0 && start > fileSize)
            start = fileSize;
    }

    mp3->file.pos = start;
    mp3dec_init(&mp3->dec);
    mp3->rate = 0;
    mp3->eof = false;
    mp3->readError = false;
    mp3->inputPos = 0;
    mp3->inputLen = 0;
    mp3->frameSamples = 0;
    mp3->framePos = 0;

    return true;
}

void MusicMp3_Close(MusicMp3 *mp3)
{
    if (mp3->fileOpen)
    {
        IFile_Close(&mp3->file);
        mp3->fileOpen = false;
    }
    mp3->eof = true;
    mp3->frameSamples = 0;
    mp3->framePos = 0;
    mp3->inputPos = 0;
    mp3->inputLen = 0;
}

u32 MusicMp3_Read(MusicMp3 *mp3, s16 *dstLeft, s16 *dstRight, u32 maxFrames)
{
    u32 out = 0;

    while (out < maxFrames)
    {
        if (mp3->framePos < mp3->frameSamples)
        {
            u32 n = mp3->frameSamples - mp3->framePos;
            if (n > maxFrames - out)
                n = maxFrames - out;

            if (mp3->frameChannels == 1)
            {
                const s16 *src = mp3->framePcm + mp3->framePos;
                memcpy(dstLeft + out, src, n * 2);
                memcpy(dstRight + out, src, n * 2);
            }
            else
            {
                const s16 *src = mp3->framePcm + mp3->framePos * 2;
                s16 *left = dstLeft + out;
                s16 *right = dstRight + out;
                for (u32 i = 0; i < n; i++)
                {
                    left[i] = src[i * 2];
                    right[i] = src[i * 2 + 1];
                }
            }

            mp3->framePos += n;
            out += n;
        }
        else
        {
            if (!mp3DecodeNext(mp3))
                break;
        }
    }

    return out;
}

u32 MusicMp3_Rate(const MusicMp3 *mp3)
{
    return mp3->rate;
}
