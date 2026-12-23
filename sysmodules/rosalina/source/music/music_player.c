/*
 * Rosalina background music player - playback state machine.
 * GPLv3, see LICENSE.
 */

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "csvc.h"
#include "menu.h"
#include "music.h"
#include "music_csnd.h"
#include "music_internal.h"
#include "music_mp3.h"

#define MUSIC_THREAD_STACK_SIZE 0x6000
#define MUSIC_THREAD_PRIORITY   48
#define MUSIC_WAIT_MARGIN_MS    2
#define MUSIC_DRAIN_MARGIN_MS   10
#define MUSIC_POLL_MS           5
#define MUSIC_END_SILENCE_FRAMES 256
#define MUSIC_END_QUEUED        (-2)

typedef enum PlaybackPhase
{
    PB_IDLE = 0,
    PB_WAIT_START,
    PB_DRAIN_LAST,
} PlaybackPhase;

static LightLock s_lock;
static MusicConfig s_cfg;
static MusicStatus s_status;
static MusicPlaylist s_playlist;

static MyThread s_thread;
static u8 s_threadStack[MUSIC_THREAD_STACK_SIZE];

static volatile bool s_reqTogglePlay;
static volatile bool s_reqNext;
static volatile bool s_reqPrevious;
static volatile bool s_reqStop;
static volatile bool s_reqRescan;
static volatile bool s_reqShuffle;
static volatile bool s_reqVolume;

static MusicMp3 s_mp3;
static bool s_mp3Open;

// CSND sound channels are mono: each stereo block is stored as two separate
// mono arrays (left/right) and played on a synchronized pair of channels.
// The two blocks of each array must stay adjacent: the initial CSND first pass
// plays buf0 then buf1 contiguously.
static s16 s_pcmLeft[2][MUSIC_PCM_FRAMES];
static s16 s_pcmRight[2][MUSIC_PCM_FRAMES];
static u32 s_pcmFrames[2];
static u32 s_pcmPhysLeft[2];

// Short zero buffer queued after the final decoded buffer so the CSND loop
// never repeats the last few milliseconds of a song before the track changes.
static s16 s_silence[MUSIC_END_SILENCE_FRAMES];

static PlaybackPhase s_phase;
static int s_currentBuf;
static int s_queuedBuf;
static u32 s_expectedPhys;
static u64 s_deadline;
static u64 s_earliestSwitch;
static u32 s_curDurationMs;
static bool s_paused;
static u64 s_pauseTick;

static u16 s_curTrack;
static u16 s_lastTrack;
static char s_currentPath[MUSIC_FOLDER_MAX];
static bool s_forceRescan;

static u64 msToTicks(u32 ms)
{
    return (u64)ms * (u64)(SYSCLOCK_ARM11 / 1000u);
}

static u32 framesToMs(u32 frames, u32 rate)
{
    if (rate == 0)
        return 0;
    return (u32)(((u64)frames * 1000ULL) / rate);
}

static void copyConfig(MusicConfig *out)
{
    LightLock_Lock(&s_lock);
    *out = s_cfg;
    LightLock_Unlock(&s_lock);
}

static void saveConfig(void)
{
    MusicConfig cfg;
    copyConfig(&cfg);
    MusicConfig_Save(&cfg);
}

static void displayName(const char *path, char *out, u32 outSize)
{
    const char *base = strrchr(path, '/');
    base = base != NULL ? base + 1 : path;

    u32 len = (u32)strlen(base);
    if (len >= outSize)
        len = outSize - 1;
    memcpy(out, base, len);
    out[len] = 0;
}

static void setScanningStatus(const char *folder)
{
    LightLock_Lock(&s_lock);
    s_status.state = MUSIC_STATE_SCANNING;
    s_status.error = MUSIC_ERROR_NONE;
    s_status.track[0] = 0;
    s_status.trackIndex = 0;
    s_status.trackCount = 0;
    s_status.playlistFull = false;
    s_status.volume = s_cfg.volume;
    s_status.shuffle = s_cfg.shuffle;
    strncpy(s_status.folder, folder, sizeof(s_status.folder) - 1);
    s_status.folder[sizeof(s_status.folder) - 1] = 0;
    LightLock_Unlock(&s_lock);
}

static void setStoppedStatus(void)
{
    LightLock_Lock(&s_lock);
    s_status.state = MUSIC_STATE_STOPPED;
    s_status.error = MUSIC_ERROR_NONE;
    s_status.track[0] = 0;
    s_status.trackIndex = 0;
    s_status.trackCount = s_playlist.count;
    s_status.playlistFull = s_playlist.full;
    LightLock_Unlock(&s_lock);
}

static void setErrorStatus(MusicError error)
{
    LightLock_Lock(&s_lock);
    s_status.state = MUSIC_STATE_ERROR;
    s_status.error = error;
    s_status.track[0] = 0;
    s_status.trackIndex = 0;
    s_status.trackCount = s_playlist.count;
    s_status.playlistFull = s_playlist.full;
    LightLock_Unlock(&s_lock);
}

static void closeTrack(void)
{
    if (s_mp3Open)
    {
        MusicMp3_Close(&s_mp3);
        s_mp3Open = false;
    }

    s_phase = PB_IDLE;
    s_paused = false;
    s_queuedBuf = -1;
    s_currentBuf = 0;
    s_expectedPhys = 0;
    s_deadline = 0;
    s_earliestSwitch = 0;
    s_curDurationMs = 0;
}

static void stopPlayback(void)
{
    if (MusicCsnd_IsReady())
        MusicCsnd_Stop();
    closeTrack();
}

static bool beginScan(const char *folder)
{
    setScanningStatus(folder);

    MusicError error = MUSIC_ERROR_NONE;
    bool ok = MusicPlaylist_Scan(&s_playlist, folder, &s_reqStop, &error);
    bool canceled = s_reqStop;

    LightLock_Lock(&s_lock);
    s_status.trackCount = s_playlist.count;
    s_status.playlistFull = s_playlist.full;
    if (canceled)
    {
        s_status.state = MUSIC_STATE_STOPPED;
        s_status.error = MUSIC_ERROR_NONE;
    }
    else if (!ok)
    {
        s_status.state = MUSIC_STATE_ERROR;
        s_status.error = error;
    }
    else
    {
        s_status.state = MUSIC_STATE_STOPPED;
        s_status.error = MUSIC_ERROR_NONE;
    }
    s_status.track[0] = 0;
    s_status.trackIndex = 0;
    LightLock_Unlock(&s_lock);

    // Ignore play/next/previous presses made while the folder was being read;
    // the scan result is about to start (or leave the player stopped) anyway.
    s_reqTogglePlay = false;
    s_reqNext = false;
    s_reqPrevious = false;
    s_reqRescan = false;

    return ok && !canceled;
}

// Returns 1 on success, 0 if the file/decoder failed, -1 if CSND failed.
static int startTrack(u16 trackIndex)
{
    const char *path = MusicPlaylist_TrackPath(&s_playlist, trackIndex);
    if (path == NULL)
        return 0;

    if (!MusicCsnd_IsReady())
    {
        if (!MusicCsnd_Init())
            return -1;
    }

    MusicConfig cfg;
    copyConfig(&cfg);

    if (s_mp3Open)
    {
        MusicMp3_Close(&s_mp3);
        s_mp3Open = false;
    }

    MusicError error = MUSIC_ERROR_NONE;
    if (!MusicMp3_Open(&s_mp3, path, &error))
        return 0;
    s_mp3Open = true;

    u32 frames0 = MusicMp3_Read(&s_mp3, s_pcmLeft[0], s_pcmRight[0], MUSIC_PCM_FRAMES);
    if (frames0 == 0)
    {
        MusicMp3_Close(&s_mp3);
        s_mp3Open = false;
        return 0;
    }

    u32 frames1 = MusicMp3_Read(&s_mp3, s_pcmLeft[1], s_pcmRight[1], MUSIC_PCM_FRAMES);
    u32 rate = MusicMp3_Rate(&s_mp3);
    if (rate == 0)
    {
        MusicMp3_Close(&s_mp3);
        s_mp3Open = false;
        return 0;
    }

    s_pcmFrames[0] = frames0;
    s_pcmFrames[1] = frames1;
    s_pcmPhysLeft[0] = svcConvertVAToPA(s_pcmLeft[0], false);
    s_pcmPhysLeft[1] = svcConvertVAToPA(s_pcmLeft[1], false);
    if (s_pcmPhysLeft[0] == 0 || s_pcmPhysLeft[1] == 0)
    {
        MusicMp3_Close(&s_mp3);
        s_mp3Open = false;
        return 0;
    }

    u32 bytes0 = frames0 * 2;
    u32 bytes1 = frames1 * 2;
    bool duplicate = frames1 == 0;
    bool csndOk = MusicCsnd_Start(rate,
                                  s_pcmLeft[0], duplicate ? s_pcmLeft[0] : s_pcmLeft[1],
                                  s_pcmRight[0], duplicate ? s_pcmRight[0] : s_pcmRight[1],
                                  bytes0, duplicate ? 0 : bytes1, cfg.volume);

    if (!csndOk)
    {
        MusicMp3_Close(&s_mp3);
        s_mp3Open = false;
        return -1;
    }

    strncpy(s_currentPath, path, sizeof(s_currentPath) - 1);
    s_currentPath[sizeof(s_currentPath) - 1] = 0;

    char name[MUSIC_TRACK_NAME_LEN];
    displayName(path, name, sizeof(name));

    u16 orderPos = s_playlist.orderPos;
    u16 trackCount = s_playlist.count;

    LightLock_Lock(&s_lock);
    s_status.state = MUSIC_STATE_PLAYING;
    s_status.error = MUSIC_ERROR_NONE;
    strncpy(s_status.track, name, sizeof(s_status.track) - 1);
    s_status.track[sizeof(s_status.track) - 1] = 0;
    s_status.trackIndex = (u32)orderPos + 1;
    s_status.trackCount = trackCount;
    s_status.volume = cfg.volume;
    s_status.shuffle = cfg.shuffle;
    s_status.playlistFull = s_playlist.full;
    LightLock_Unlock(&s_lock);

    s_curTrack = trackIndex;
    s_lastTrack = trackIndex;
    s_paused = false;

    u64 now = (u64)svcGetSystemTick();
    u32 duration0 = framesToMs(frames0, rate);

    if (duplicate)
    {
        u32 silencePhys = svcConvertVAToPA(s_silence, false);
        if (silencePhys == 0 || !MusicCsnd_UpdateBlock(s_silence, s_silence, MUSIC_END_SILENCE_FRAMES * 2))
        {
            MusicMp3_Close(&s_mp3);
            s_mp3Open = false;
            return -1;
        }

        // Replace the repeated block1 with the short silent tail so the CSND
        // loop never repeats the last buffer while we time the track end.
        s_phase = PB_WAIT_START;
        s_currentBuf = 0;
        s_queuedBuf = MUSIC_END_QUEUED;
        s_expectedPhys = silencePhys;
        s_curDurationMs = duration0;
        s_earliestSwitch = now + msToTicks(duration0);
        s_deadline = now + msToTicks(duration0 + MUSIC_WAIT_MARGIN_MS);
    }
    else
    {
        s_phase = PB_WAIT_START;
        s_currentBuf = 0;
        s_queuedBuf = 1;
        s_expectedPhys = s_pcmPhysLeft[1];
        s_curDurationMs = duration0;
        s_earliestSwitch = now + msToTicks(duration0);
        s_deadline = now + msToTicks(duration0 + MUSIC_WAIT_MARGIN_MS);
    }

    return 1;
}

static void failPlayback(MusicError error, bool forceRescan)
{
    stopPlayback();
    MusicCsnd_Shutdown();
    s_curTrack = 0xFFFF;
    s_forceRescan = forceRescan;
    setErrorStatus(error);
}

static bool startSelected(s32 trackIndex)
{
    if (trackIndex < 0 || s_playlist.count == 0)
    {
        failPlayback(MUSIC_ERROR_DECODE, true);
        return false;
    }

    MusicConfig cfg;
    copyConfig(&cfg);

    u32 attempts = 0;
    while (attempts < s_playlist.count)
    {
        int result = startTrack((u16)trackIndex);
        if (result == 1)
            return true;
        if (result < 0)
        {
            failPlayback(MUSIC_ERROR_CSND, false);
            return false;
        }

        attempts++;
        s32 next = MusicPlaylist_Next(&s_playlist, cfg.shuffle);
        if (next < 0)
            break;
        trackIndex = next;
    }

    failPlayback(MUSIC_ERROR_DECODE, true);
    return false;
}

static void handleStop(void)
{
    stopPlayback();
    MusicCsnd_Shutdown(); // release the CSND session and its channels until Play is pressed again
    s_curTrack = 0xFFFF;
    s_currentPath[0] = 0;
    s_forceRescan = s_playlist.count == 0;
    setStoppedStatus();
}

static void handlePlayFromStopped(void)
{
    MusicConfig cfg;
    copyConfig(&cfg);

    if (s_forceRescan || s_playlist.count == 0)
    {
        if (!beginScan(cfg.folder))
        {
            s_forceRescan = true;
            return;
        }
    }

    s_forceRescan = false;
    copyConfig(&cfg);

    MusicPlaylist_BuildOrder(&s_playlist, cfg.shuffle, -1, s_lastTrack);
    s32 first = (s32)s_playlist.order[s_playlist.orderPos];
    startSelected(first);
}

static void handleTogglePlay(void)
{
    MusicState state = s_status.state;

    if (state == MUSIC_STATE_STOPPED || state == MUSIC_STATE_ERROR)
    {
        handlePlayFromStopped();
    }
    else if (state == MUSIC_STATE_PLAYING)
    {
        // Record the pause start before the command: CSND's pause fade keeps
        // playing for a few milliseconds, and treating that as paused time
        // makes the resumed buffer deadline slightly late (safe) rather than
        // early (which would free a buffer still being played).
        u64 pauseStart = (u64)svcGetSystemTick();
        MusicCsnd_Pause(true);
        s_paused = true;
        s_pauseTick = pauseStart;
        LightLock_Lock(&s_lock);
        s_status.state = MUSIC_STATE_PAUSED;
        LightLock_Unlock(&s_lock);
    }
    else if (state == MUSIC_STATE_PAUSED)
    {
        u64 now = (u64)svcGetSystemTick();
        if (now > s_pauseTick)
            s_deadline += now - s_pauseTick;
        MusicCsnd_Pause(false);
        s_paused = false;
        LightLock_Lock(&s_lock);
        s_status.state = MUSIC_STATE_PLAYING;
        LightLock_Unlock(&s_lock);
    }
}

static void handleNextPrevious(int direction)
{
    MusicState state = s_status.state;
    if ((state != MUSIC_STATE_PLAYING && state != MUSIC_STATE_PAUSED) || s_playlist.count == 0)
        return;

    MusicConfig cfg;
    copyConfig(&cfg);

    stopPlayback();
    s_paused = false;

    s32 index = direction > 0 ? MusicPlaylist_Next(&s_playlist, cfg.shuffle) : MusicPlaylist_Previous(&s_playlist);
    startSelected(index);
}

static void handleRescan(void)
{
    MusicState state = s_status.state;
    if (state == MUSIC_STATE_SCANNING)
        return;

    bool wasActive = state == MUSIC_STATE_PLAYING || state == MUSIC_STATE_PAUSED;
    bool wasPaused = state == MUSIC_STATE_PAUSED;
    char resumePath[MUSIC_FOLDER_MAX];
    resumePath[0] = 0;

    if (wasActive)
    {
        strncpy(resumePath, s_currentPath, sizeof(resumePath) - 1);
        resumePath[sizeof(resumePath) - 1] = 0;
        stopPlayback();
    }
    s_curTrack = 0xFFFF;

    MusicConfig cfg;
    copyConfig(&cfg);

    if (!beginScan(cfg.folder))
    {
        s_forceRescan = true;
        return;
    }

    s_forceRescan = false;
    copyConfig(&cfg);

    if (wasActive)
    {
        s32 found = MusicPlaylist_Find(&s_playlist, resumePath);
        MusicPlaylist_BuildOrder(&s_playlist, cfg.shuffle, found, -1);
        s32 index = (s32)s_playlist.order[s_playlist.orderPos];
        if (startSelected(index) && wasPaused)
        {
            u64 pauseStart = (u64)svcGetSystemTick();
            MusicCsnd_Pause(true);
            s_paused = true;
            s_pauseTick = pauseStart;
            LightLock_Lock(&s_lock);
            s_status.state = MUSIC_STATE_PAUSED;
            LightLock_Unlock(&s_lock);
        }
    }
    else
    {
        MusicPlaylist_BuildOrder(&s_playlist, cfg.shuffle, -1, s_lastTrack);
    }
}

static void handleShuffleToggle(void)
{
    bool shuffle;
    LightLock_Lock(&s_lock);
    s_cfg.shuffle = !s_cfg.shuffle;
    shuffle = s_cfg.shuffle;
    s_status.shuffle = shuffle;
    LightLock_Unlock(&s_lock);

    MusicState state = s_status.state;
    if (s_playlist.count > 0)
    {
        if ((state == MUSIC_STATE_PLAYING || state == MUSIC_STATE_PAUSED) && s_curTrack != 0xFFFF)
        {
            MusicPlaylist_RebuildForTrack(&s_playlist, shuffle, s_curTrack);
            LightLock_Lock(&s_lock);
            s_status.trackIndex = (u32)s_playlist.orderPos + 1;
            LightLock_Unlock(&s_lock);
        }
        else
        {
            MusicPlaylist_BuildOrder(&s_playlist, shuffle, -1, -1);
        }
    }

    saveConfig();
}

static void handleVolumeChange(void)
{
    MusicConfig cfg;
    copyConfig(&cfg);

    if (MusicCsnd_IsReady())
        MusicCsnd_SetVolume(cfg.volume);

    // Persist the setting; the menu thread only updates the UI value.
    MusicConfig_Save(&cfg);
}

static void playbackTick(void)
{
    if (s_phase == PB_IDLE || s_status.state != MUSIC_STATE_PLAYING)
        return;

    u64 now = (u64)svcGetSystemTick();

    if (s_phase == PB_WAIT_START)
    {
        bool switched = false;
        bool byAddress = false;
        u32 currentPhys = 0;
        bool active = false;

        if (MusicCsnd_GetState(&currentPhys, &active))
        {
            if (active && currentPhys == s_expectedPhys && now >= s_earliestSwitch)
            {
                switched = true;
                byAddress = true;
            }
        }

        if (!switched && now >= s_deadline)
            switched = true;

        if (!switched)
            return;

        // If shared-memory address polling is unavailable, recover the actual
        // start time from the deadline instead of drifting later each buffer.
        u64 marginTicks = msToTicks(MUSIC_WAIT_MARGIN_MS);
        u64 startTick = now;
        if (!byAddress && s_deadline >= marginTicks)
            startTick = s_deadline - marginTicks;

        u32 rate = MusicMp3_Rate(&s_mp3);

        if (s_queuedBuf == MUSIC_END_QUEUED)
        {
            // The short silent tail has started; let it play out, then advance.
            s_phase = PB_DRAIN_LAST;
            s_queuedBuf = -1;
            s_curDurationMs = framesToMs(MUSIC_END_SILENCE_FRAMES, rate);
            s_deadline = startTick + msToTicks(s_curDurationMs + MUSIC_DRAIN_MARGIN_MS);
            return;
        }

        int freed = s_currentBuf;
        s_currentBuf = s_queuedBuf;
        s_queuedBuf = -1;

        u32 frames = MusicMp3_Read(&s_mp3, s_pcmLeft[freed], s_pcmRight[freed], MUSIC_PCM_FRAMES);
        u32 currentDuration = framesToMs(s_pcmFrames[s_currentBuf], rate);

        if (frames == 0)
        {
            u32 silencePhys = svcConvertVAToPA(s_silence, false);
            if (silencePhys == 0 || !MusicCsnd_UpdateBlock(s_silence, s_silence, MUSIC_END_SILENCE_FRAMES * 2))
            {
                failPlayback(MUSIC_ERROR_CSND, false);
                return;
            }

            s_queuedBuf = MUSIC_END_QUEUED;
            s_expectedPhys = silencePhys;
            s_curDurationMs = currentDuration;
            s_earliestSwitch = startTick + msToTicks(currentDuration);
            s_deadline = startTick + msToTicks(currentDuration + MUSIC_WAIT_MARGIN_MS);
            return;
        }

        s_pcmFrames[freed] = frames;
        s_pcmPhysLeft[freed] = svcConvertVAToPA(s_pcmLeft[freed], false);
        if (s_pcmPhysLeft[freed] == 0 ||
            !MusicCsnd_UpdateBlock(s_pcmLeft[freed], s_pcmRight[freed], frames * 2))
        {
            failPlayback(MUSIC_ERROR_CSND, false);
            return;
        }

        s_queuedBuf = freed;
        s_expectedPhys = s_pcmPhysLeft[freed];
        s_curDurationMs = currentDuration;
        s_earliestSwitch = startTick + msToTicks(currentDuration);
        s_deadline = startTick + msToTicks(currentDuration + MUSIC_WAIT_MARGIN_MS);
    }
    else if (s_phase == PB_DRAIN_LAST)
    {
        if (now < s_deadline)
            return;

        MusicConfig cfg;
        copyConfig(&cfg);
        s32 next = MusicPlaylist_Next(&s_playlist, cfg.shuffle);

        // Stop and let the CSND stop fade finish before starting the next pair.
        stopPlayback();
        if (next < 0)
        {
            failPlayback(MUSIC_ERROR_DECODE, true);
            return;
        }

        startSelected(next);
    }
}

static void processRequests(void)
{
    if (s_reqStop)
    {
        s_reqStop = false;
        handleStop();
    }

    if (s_reqVolume)
    {
        s_reqVolume = false;
        handleVolumeChange();
    }

    if (s_reqShuffle)
    {
        s_reqShuffle = false;
        handleShuffleToggle();
    }

    if (s_reqRescan)
    {
        s_reqRescan = false;
        handleRescan();
    }

    if (s_reqNext)
    {
        s_reqNext = false;
        handleNextPrevious(1);
    }

    if (s_reqPrevious)
    {
        s_reqPrevious = false;
        handleNextPrevious(-1);
    }

    if (s_reqTogglePlay)
    {
        s_reqTogglePlay = false;
        handleTogglePlay();
    }
}

static void musicThreadMain(void)
{
    while (!preTerminationRequested)
    {
        processRequests();

        bool playing = s_status.state == MUSIC_STATE_PLAYING;
        if (playing)
            playbackTick();

        svcSleepThread((s64)(playing ? MUSIC_POLL_MS : 10) * 1000 * 1000LL);
    }

    stopPlayback();
    MusicCsnd_Shutdown();
}

void MusicPlayer_Init(void)
{
    LightLock_Init(&s_lock);

    MusicConfig_Load(&s_cfg);

    memset(&s_status, 0, sizeof(s_status));
    s_status.state = MUSIC_STATE_STOPPED;
    s_status.error = MUSIC_ERROR_NONE;
    s_status.volume = s_cfg.volume;
    s_status.shuffle = s_cfg.shuffle;
    strncpy(s_status.folder, s_cfg.folder, sizeof(s_status.folder) - 1);
    s_status.folder[sizeof(s_status.folder) - 1] = 0;

    MusicPlaylist_Init(&s_playlist);

    s_mp3Open = false;
    s_phase = PB_IDLE;
    s_currentBuf = 0;
    s_queuedBuf = -1;
    s_paused = false;
    s_curTrack = 0xFFFF;
    s_lastTrack = 0xFFFF;
    s_currentPath[0] = 0;
    s_forceRescan = true;

    s_reqTogglePlay = false;
    s_reqNext = false;
    s_reqPrevious = false;
    s_reqStop = false;
    s_reqRescan = false;
    s_reqShuffle = false;
    s_reqVolume = false;
}

MyThread *MusicPlayer_CreateThread(void)
{
    if (R_FAILED(MyThread_Create(&s_thread, musicThreadMain, s_threadStack, sizeof(s_threadStack),
                                 MUSIC_THREAD_PRIORITY, CORE_SYSTEM)))
        svcBreak(USERBREAK_PANIC);
    return &s_thread;
}

void MusicPlayer_PlayPause(void)
{
    s_reqTogglePlay = true;
}

void MusicPlayer_Next(void)
{
    s_reqNext = true;
}

void MusicPlayer_Previous(void)
{
    s_reqPrevious = true;
}

void MusicPlayer_Stop(void)
{
    s_reqStop = true;
}

void MusicPlayer_Rescan(void)
{
    s_reqRescan = true;
}

void MusicPlayer_ToggleShuffle(void)
{
    s_reqShuffle = true;
}

void MusicPlayer_AdjustVolume(int delta)
{
    LightLock_Lock(&s_lock);
    int volume = (int)s_cfg.volume + delta;
    if (volume < 0)
        volume = 0;
    if (volume > 100)
        volume = 100;
    s_cfg.volume = (u8)volume;
    s_status.volume = (u8)volume;
    LightLock_Unlock(&s_lock);

    s_reqVolume = true;
}

MusicStatus MusicPlayer_GetStatus(void)
{
    MusicStatus status;
    LightLock_Lock(&s_lock);
    status = s_status;
    LightLock_Unlock(&s_lock);
    return status;
}

bool MusicPlayer_IsActive(void)
{
    LightLock_Lock(&s_lock);
    bool active = s_status.state == MUSIC_STATE_PLAYING || s_status.state == MUSIC_STATE_SCANNING;
    LightLock_Unlock(&s_lock);
    return active;
}
