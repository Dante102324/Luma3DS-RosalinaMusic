/*
 * Rosalina background music player - stereo CSND output.
 * GPLv3, see LICENSE.
 *
 * libctru's csndInit() claims every free CSND channel; there is no public
 * per-channel acquire API. Normal CSND sound channels are mono, so stereo
 * playback uses two synchronized channels (left and right), each programmed
 * directly with normal loop mode and a streamed second block. This avoids the
 * one-shot csndPlaySound() helper and the stereo-into-mono mistake of putting
 * interleaved samples into a single channel.
 *
 * Channels already held by the HOME Menu or other sessions are untouched.
 * Games using DSP (ndsp) are unaffected; later CSND sessions may see fewer
 * free channels because this session holds the remaining ones.
 */

#include <3ds.h>
#include "csvc.h"
#include "music_csnd.h"

static bool s_ready;
static bool s_running;
static int s_channelL = -1;
static int s_channelR = -1;

static void stereoVolumes(u8 volume, u32 *leftVols, u32 *rightVols)
{
    if (volume > 100)
        volume = 100;
    u32 vol = ((u32)volume * 0x8000u + 50u) / 100u;
    *leftVols = vol;        // left channel -> left speaker
    *rightVols = vol << 16; // right channel -> right speaker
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
    int channels[2] = { -1, -1 };
    for (int i = 31, found = 0; i >= 0 && found < 2; i--)
    {
        if (mask & (1u << i))
            channels[found++] = i;
    }

    if (channels[1] < 0)
    {
        csndExit();
        return false;
    }

    // Keep the channels claimed by csndInit(): libctru exposes no way to
    // release only the unused ones while keeping the session and its channel
    // state table. csndChannels remains the mask used by csndGetChnInfo().
    s_channelL = channels[0];
    s_channelR = channels[1];
    s_running = false;
    s_ready = true;
    return true;
}

bool MusicCsnd_Start(u32 rateHz,
                     const void *left0, const void *left1,
                     const void *right0, const void *right1,
                     u32 bytes0, u32 bytes1, u8 volume)
{
    if (!s_ready || left0 == NULL || right0 == NULL || bytes0 == 0 || rateHz == 0)
        return false;

    if (left1 == NULL)
        left1 = left0;
    if (right1 == NULL)
        right1 = right0;

    bool second = bytes1 > 0;

    svcFlushDataCacheRange((void *)left0, bytes0);
    if (right0 != left0)
        svcFlushDataCacheRange((void *)right0, bytes0);
    if (second)
    {
        svcFlushDataCacheRange((void *)left1, bytes1);
        if (right1 != left1)
            svcFlushDataCacheRange((void *)right1, bytes1);
    }

    u32 pLeft0 = svcConvertVAToPA(left0, false);
    u32 pRight0 = svcConvertVAToPA(right0, false);
    u32 pLeft1 = second ? svcConvertVAToPA(left1, false) : pLeft0;
    u32 pRight1 = second ? svcConvertVAToPA(right1, false) : pRight0;
    if (pLeft0 == 0 || pRight0 == 0 || pLeft1 == 0 || pRight1 == 0)
        return false;

    u32 timer = CSND_TIMER(rateHz);
    if (timer < 0x0042)
        timer = 0x0042;
    else if (timer > 0xFFFF)
        timer = 0xFFFF;

    u32 baseFlags = SOUND_FORMAT_16BIT | SOUND_REPEAT;
    baseFlags &= ~0xFFFF001Fu;
    baseFlags |= SOUND_ENABLE | (timer << 16);
    u32 flagsLeft = baseFlags | SOUND_CHANNEL((u32)s_channelL);
    u32 flagsRight = baseFlags | SOUND_CHANNEL((u32)s_channelR);

    u32 totalBytes = bytes0 + (second ? bytes1 : 0);
    u32 leftVols, rightVols;
    stereoVolumes(volume, &leftVols, &rightVols);

    // Configure both channels in one command chain so they start together.
    // ConfigureChannel resets/reconfigures a running channel as well, so no
    // preceding SetPlayStateRaw(0) (which starts a stop fade) is needed.
    CSND_SetChnRegs(flagsLeft, pLeft0, pLeft1, totalBytes, leftVols, leftVols);
    if (second)
        CSND_SetBlock((u32)s_channelL, 1, pLeft1, bytes1);

    CSND_SetChnRegs(flagsRight, pRight0, pRight1, totalBytes, rightVols, rightVols);
    if (second)
        CSND_SetBlock((u32)s_channelR, 1, pRight1, bytes1);

    bool ok = R_SUCCEEDED(csndExecCmds(true));
    if (ok)
        s_running = true;
    return ok;
}

bool MusicCsnd_UpdateBlock(const void *left, const void *right, u32 bytes)
{
    if (!s_ready || left == NULL || right == NULL || bytes == 0)
        return false;

    svcFlushDataCacheRange((void *)left, bytes);
    if (right != left)
        svcFlushDataCacheRange((void *)right, bytes);

    u32 pLeft = svcConvertVAToPA(left, false);
    u32 pRight = svcConvertVAToPA(right, false);
    if (pLeft == 0 || pRight == 0)
        return false;

    CSND_SetBlock((u32)s_channelL, 1, pLeft, bytes);
    CSND_SetBlock((u32)s_channelR, 1, pRight, bytes);
    return R_SUCCEEDED(csndExecCmds(true));
}

bool MusicCsnd_GetState(u32 *currentPhys, bool *active)
{
    if (!s_ready)
        return false;

    if (R_FAILED(CSND_UpdateInfo(true)))
        return false;

    CSND_ChnInfo *info = csndGetChnInfo((u32)s_channelL);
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

    u32 leftVols, rightVols;
    stereoVolumes(volume, &leftVols, &rightVols);

    CSND_SetVol((u32)s_channelL, leftVols, leftVols);
    CSND_SetVol((u32)s_channelR, rightVols, rightVols);
    csndExecCmds(true);
}

void MusicCsnd_Pause(bool pause)
{
    if (!s_ready)
        return;

    CSND_SetPlayState((u32)s_channelL, pause ? 0u : 1u);
    CSND_SetPlayState((u32)s_channelR, pause ? 0u : 1u);
    csndExecCmds(true);

    // CSND stop/pause fades take roughly 17 ms in hardware; let a pause finish
    // before a subsequent Next/Stop can observe or reconfigure the channels.
    if (pause)
        svcSleepThread(20 * 1000 * 1000LL);
}

void MusicCsnd_Stop(void)
{
    if (!s_ready || !s_running)
        return;

    CSND_SetPlayStateR((u32)s_channelL, 0);
    CSND_SetPlayStateR((u32)s_channelR, 0);
    csndExecCmds(true);
    s_running = false;

    // Let the CSND stop fade finish before the caller shuts down the session
    // or starts new channels.
    svcSleepThread(25 * 1000 * 1000LL);
}

void MusicCsnd_Shutdown(void)
{
    if (!s_ready)
        return;

    MusicCsnd_Stop();
    csndExit();

    s_ready = false;
    s_running = false;
    s_channelL = -1;
    s_channelR = -1;
}
