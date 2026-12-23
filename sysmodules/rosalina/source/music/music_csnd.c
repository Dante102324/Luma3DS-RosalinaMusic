/*
 * Rosalina background music player - single-channel CSND output.
 * GPLv3, see LICENSE.
 *
 * libctru's csndInit() claims every free CSND channel; there is no public
 * per-channel acquire API. This wrapper picks the highest free channel for
 * background music and programs it directly (normal loop mode, two blocks),
 * instead of using the one-shot csndPlaySound() helper.
 *
 * Channels already held by the HOME Menu or other sessions are untouched.
 * Games using DSP (ndsp) are unaffected; later CSND sessions may see fewer
 * free channels because this session holds the remaining ones.
 */

#include <3ds.h>
#include "csvc.h"
#include "music_csnd.h"

static bool s_ready;
static int s_channel = -1;

static u32 volumePair(u8 volume)
{
    if (volume > 100)
        volume = 100;
    u32 vol = ((u32)volume * 0x8000u + 50u) / 100u;
    return vol | (vol << 16);
}

bool MusicCsnd_IsReady(void)
{
    return s_ready;
}

bool MusicCsnd_Init(void)
{
    if (s_ready)
        return true;

    if (R_FAILED(csndInit()))
        return false;

    u32 mask = csndChannels;
    if (mask == 0)
    {
        csndExit();
        return false;
    }

    int channel = -1;
    for (int i = 31; i >= 0; i--)
    {
        if (mask & (1u << i))
        {
            channel = i;
            break;
        }
    }

    // Keep the channels claimed by csndInit(): libctru exposes no way to
    // release only the unused ones while keeping the session and its channel
    // state table. csndChannels remains the mask used by csndGetChnInfo().

    s_channel = channel;
    s_ready = true;
    return true;
}

void MusicCsnd_Shutdown(void)
{
    if (!s_ready)
        return;

    CSND_SetPlayStateR((u32)s_channel, 0);
    csndExecCmds(true);
    csndExit();

    s_ready = false;
    s_channel = -1;
}

bool MusicCsnd_Start(u32 rateHz, const void *buf0, u32 bytes0,
                     const void *buf1, u32 bytes1, u32 totalBytes, u8 volume)
{
    if (!s_ready || buf0 == NULL || bytes0 == 0 || rateHz == 0)
        return false;

    svcFlushDataCacheRange((void *)buf0, bytes0);
    if (buf1 != NULL && buf1 != buf0 && bytes1 > 0)
        svcFlushDataCacheRange((void *)buf1, bytes1);
    if (buf1 == NULL)
    {
        buf1 = buf0;
        bytes1 = bytes0;
    }

    u32 paddr0 = svcConvertVAToPA(buf0, false);
    u32 paddr1 = svcConvertVAToPA(buf1, false);
    if (paddr0 == 0 || paddr1 == 0)
        return false;

    u32 timer = CSND_TIMER(rateHz);
    if (timer < 0x0042)
        timer = 0x0042;
    else if (timer > 0xFFFF)
        timer = 0xFFFF;

    u32 flags = SOUND_FORMAT_16BIT | SOUND_REPEAT;
    flags &= ~0xFFFF001Fu;
    flags |= SOUND_ENABLE | SOUND_CHANNEL((u32)s_channel) | (timer << 16);

    u32 volumes = volumePair(volume);

    CSND_SetPlayStateR((u32)s_channel, 0);
    CSND_SetChnRegs(flags, paddr0, paddr1, totalBytes, volumes, volumes);
    if (paddr1 != paddr0 && bytes1 > 0)
        CSND_SetBlock((u32)s_channel, 1, paddr1, bytes1);

    return R_SUCCEEDED(csndExecCmds(true));
}

bool MusicCsnd_UpdateBlock(const void *buf, u32 bytes)
{
    if (!s_ready || buf == NULL || bytes == 0)
        return false;

    svcFlushDataCacheRange((void *)buf, bytes);
    u32 paddr = svcConvertVAToPA(buf, false);
    if (paddr == 0)
        return false;

    CSND_SetBlock((u32)s_channel, 1, paddr, bytes);
    return R_SUCCEEDED(csndExecCmds(true));
}

bool MusicCsnd_GetState(u32 *currentPhys, bool *active)
{
    if (!s_ready)
        return false;

    if (R_FAILED(CSND_UpdateInfo(true)))
        return false;

    CSND_ChnInfo *info = csndGetChnInfo((u32)s_channel);
    if (info == NULL)
        return false;

    if (currentPhys != NULL)
        *currentPhys = info->value[2];
    if (active != NULL)
        *active = info->active != 0;
    return true;
}

void MusicCsnd_SetVolume(u8 volume)
{
    if (!s_ready)
        return;

    u32 volumes = volumePair(volume);
    CSND_SetVol((u32)s_channel, volumes, volumes);
    csndExecCmds(true);
}

void MusicCsnd_Pause(bool pause)
{
    if (!s_ready)
        return;

    CSND_SetPlayState((u32)s_channel, pause ? 0u : 1u);
    csndExecCmds(true);
}

void MusicCsnd_Stop(void)
{
    if (!s_ready)
        return;

    CSND_SetPlayStateR((u32)s_channel, 0);
    csndExecCmds(true);
}
