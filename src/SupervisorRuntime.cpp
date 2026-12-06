#define DIRECTINPUT_VERSION 0x0800
#include "Supervisor.hpp"
#include "SupervisorLoadingSetupView.hpp"
#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "GameManagerResetView.hpp"
#include "TextHelper.hpp"
#include <windows.h>
#include "Midi.hpp"
#include "GameManagerRuntimeView.hpp"
#include "PlayStats.hpp"
#include "SoundPlayer.hpp"
#include <stddef.h>
#include <string.h>
#include <mmsystem.h>
#include <stdio.h>
#include "GameErrorContext.hpp"
#include <d3d8.h>
#include "FileSystem.hpp"
#include "ZunMemory.hpp"
#include "GameConfiguration.hpp"
#include <dinput.h>

// --- Merged from src/SupervisorAddedCallback.cpp ---

// The 238-byte startup callback shares both its real 0x7B0-byte Supervisor
// allocation and exact VM/thread methods with the independent leaf owners.
struct SupervisorAddedLayout : SupervisorLoadingSetupView {};

typedef char SupervisorAddedSuppressFpsAt5A8[
    (offsetof(SupervisorAddedLayout, suppressFpsDisplay) == 0x5A8) ? 1 : -1];
typedef char SupervisorAddedDisableVsyncAt5AC[
    (offsetof(SupervisorAddedLayout, disableVsync) == 0x5AC) ? 1 : -1];
typedef char SupervisorAddedGameSpeedAt5B8[
    (offsetof(SupervisorAddedLayout, gameSpeed) == 0x5B8) ? 1 : -1];
typedef char SupervisorAddedLoadingAnmAt5D0[
    (offsetof(SupervisorAddedLayout, loadingAnm) == 0x5D0) ? 1 : -1];
typedef char SupervisorAddedStartupStateAt6BC[
    (offsetof(SupervisorAddedLayout, startupThreadState) == 0x6BC) ? 1 : -1];

extern int SupervisorAddedLoadDat();
extern int SupervisorCheckFps();

int Supervisor::AddedCallback(Supervisor *supervisor)
{
    SupervisorAddedLayout *globalSupervisor =
        reinterpret_cast<SupervisorAddedLayout *>(&g_Supervisor);
    SupervisorAddedLayout *callbackSupervisor =
        reinterpret_cast<SupervisorAddedLayout *>(supervisor);

    globalSupervisor->gameSpeed = 1.0f;
    static_cast<GameManagerResetView *>(&g_GameManager)->ResetForSupervisorAdded();

    if (SupervisorAddedLoadDat() != 0)
        return -1;

    g_AnmManager->LoadSurface(
        8, "title/th09logo.jpg");
    callbackSupervisor->loadingAnm =
        g_AnmManager->LoadAnm(
            2, "nowloading.anm");
    if (callbackSupervisor->loadingAnm == NULL)
    {
        g_AnmManager->ReleaseSurface(0);
        return -1;
    }

    globalSupervisor->suppressFpsDisplay = 1;
    if (!globalSupervisor->disableVsync && SupervisorCheckFps() != 0)
    {
        g_AnmManager->ReleaseSurface(0);
        return -2;
    }

    g_AnmManager->SetupVertexBuffer();
    TextHelper::CreateTextBuffer();

    Float3 position(500.0f, 440.0f, 0.0f);
    globalSupervisor->SetupLoadingVms(&position);
    globalSupervisor->startupThreadState = 1;
    globalSupervisor->ThreadStart(
        (LPTHREAD_START_ROUTINE)Supervisor::StartupThread, supervisor);
    return 0;
}

// --- Merged from src/SupervisorAudio.cpp ---

namespace
{
// Keep a non-inline facade for PlayFile (MidiOutput::PlayFile is inline in Midi.hpp).
struct SupervisorAudioMidiPlayTrackView
{
    void PlayTrack(int trackId);
};

struct SupervisorAudioGameManagerView
{
    unsigned char unknown000[0x134];
    unsigned int flags;

    int HasFlagBit1();
};

struct SupervisorMusicTrackRecord
{
    int trackId;
    char *path;
    int soundPlayerValue;
    int unlockIndex;
};

typedef char SupervisorAudioMusicModeAt436[
    (offsetof(Supervisor, cfg) + offsetof(GameConfiguration, musicMode) == 0x436) ? 1 : -1];
typedef char SupervisorAudioFramerateMultiplierAt5B8[
    (offsetof(Supervisor, framerateMultiplier) == 0x5B8) ? 1 : -1];
typedef char SupervisorAudioMidiAt5BC[
    (offsetof(Supervisor, midiOutput) == 0x5BC) ? 1 : -1];
typedef char SupervisorMusicTrackRecordSizeIs10[
    (sizeof(SupervisorMusicTrackRecord) == 0x10) ? 1 : -1];
}

SupervisorMusicTrackRecord g_SupervisorMusicTracks[19] = {
    {  0, "th09_00.mid",   -1,  0 },
    {  2, "th09_01.mid",    0,  1 },
    {  3, "th09_00b.mid",   1,  2 },
    {  4, "th09_02.mid",    2,  3 },
    {  5, "th07_10_b.mid",  3,  4 },
    {  6, "th08_12.mid",    4,  5 },
    {  7, "th09_05.mid",    5,  6 },
    {  8, "th07_09.mid",    6,  7 },
    {  9, "th09_07.mid",    7,  8 },
    { 10, "th09_10.mid",    8,  9 },
    { 11, "th09_13.mid",    9, 12 },
    { 12, "th09_08_2.mid", 10, 10 },
    { 13, "th09_12.mid",   11, 11 },
    { 14, "th09_09.mid",   12, 13 },
    { 15, "th09_11.mid",   13, 14 },
    {  1, "th09_00c.mid",  -1, 15 },
    { 18, "th09_15.mid",   -1, 16 },
    { 16, "th09_14.mid",   -1, 17 },
    { 17, "th09_17.mid",   -1, 18 },
};
int g_SoundPlayerBgmValue;

// Native music tracks are 0x10-byte table records; the unlock IDs index
// the real global byte table. Preserve separate live member reads and the
// original unsigned DWORD conversion for an externally supplied unlock ID.

int SupervisorAudioGameManagerView::HasFlagBit1()
{
    return (this->flags >> 1) & 1;
}

int Supervisor::PlayMusic(int trackId, int unused)
{
    unsigned int index;

    (void)unused;

    index = 0;
    SupervisorMusicTrackRecord *track = g_SupervisorMusicTracks;
    do
    {
        if (track->trackId == trackId)
            break;
        ++index;
        ++track;
    } while (index < 19);

    if (index >= 19)
        return 1;

    int unlockIndex = g_SupervisorMusicTracks[index].unlockIndex;
    int resolvedTrackId = g_SupervisorMusicTracks[index].trackId;

    if (g_Supervisor.cfg.musicMode == 2)
    {
        if (g_Supervisor.midiOutput != NULL)
            reinterpret_cast<SupervisorAudioMidiPlayTrackView *>(
                g_Supervisor.midiOutput)->PlayTrack(resolvedTrackId);

        if (!g_GameManager.IsReplayNeutral() &&
            !reinterpret_cast<SupervisorAudioGameManagerView *>(&g_GameManager)->HasFlagBit1())
            g_PlayStatsRecord.bgmUnlocked[static_cast<unsigned int>(unlockIndex)] = 1;
    }
    else
    {
        if (g_Supervisor.cfg.musicMode == 1)
        {
            if (g_Supervisor.IsMusicPreloaded())
                g_SoundPlayer.QueueCommand(4, 0, "dummy");

            g_SoundPlayer.QueueCommand(2, resolvedTrackId, "dummy");

            if (!g_GameManager.IsReplayNeutral() &&
                !reinterpret_cast<SupervisorAudioGameManagerView *>(&g_GameManager)->HasFlagBit1())
                g_PlayStatsRecord.bgmUnlocked[static_cast<unsigned int>(unlockIndex)] = 1;
        }

        g_SoundPlayerBgmValue = g_SupervisorMusicTracks[index].soundPlayerValue;
    }

    return 0;
}

int Supervisor::PlayAudio(char *path, int bgmUnlockIndex)
{
    char wavPathBuf[256];
    char *periodLoc;

    if (g_Supervisor.cfg.musicMode == 2)
    {
        if (g_Supervisor.midiOutput != NULL)
            reinterpret_cast<MidiPlaybackPathView *>(
                g_Supervisor.midiOutput)->PlayPath(path);

        if (!g_GameManager.IsReplayNeutral() &&
            !reinterpret_cast<SupervisorAudioGameManagerView *>(&g_GameManager)->HasFlagBit1())
            g_PlayStatsRecord.bgmUnlocked[static_cast<unsigned int>(bgmUnlockIndex)] = 1;
    }
    else if (g_Supervisor.cfg.musicMode == 1)
    {
        strcpy(wavPathBuf, path);
        periodLoc = strrchr(wavPathBuf, '.');
        periodLoc[1] = 'w';
        periodLoc[2] = 'a';
        periodLoc[3] = 'v';
        g_SoundPlayer.QueueCommand(2, -1, wavPathBuf);

        if (!g_GameManager.IsReplayNeutral() &&
            !reinterpret_cast<SupervisorAudioGameManagerView *>(&g_GameManager)->HasFlagBit1())
            g_PlayStatsRecord.bgmUnlocked[static_cast<unsigned int>(bgmUnlockIndex)] = 1;
    }
    else
    {
        return -1;
    }

    return 0;
}

int Supervisor::LoadMusic(int trackId)
{
    char wavPathBuf[256];
    char *periodLoc;
    unsigned int index = 0;
    SupervisorMusicTrackRecord *track = g_SupervisorMusicTracks;

    do
    {
        if (track->trackId == trackId)
            break;
        ++index;
        ++track;
    } while (index < 19);

    if (index >= 19)
        return 1;

    if (g_Supervisor.cfg.musicMode == 2)
    {
        if (g_Supervisor.midiOutput != NULL)
            g_Supervisor.midiOutput->ReadFileData(
                g_SupervisorMusicTracks[index].trackId,
                g_SupervisorMusicTracks[index].path);
        return 0;
    }
    else if (g_Supervisor.cfg.musicMode == 1)
    {
        strcpy(wavPathBuf, g_SupervisorMusicTracks[index].path);
        periodLoc = strrchr(wavPathBuf, '.');
        periodLoc[1] = 'w';
        periodLoc[2] = 'a';
        periodLoc[3] = 'v';
        g_SoundPlayer.QueueCommand(
            1, g_SupervisorMusicTracks[index].trackId, wavPathBuf);
    }

    return 1;
}

int Supervisor::StartLoadedMusic()
{
    if (g_Supervisor.cfg.musicMode == 2)
    {
        if (g_Supervisor.midiOutput != NULL)
            g_Supervisor.midiOutput->Play();
        return 0;
    }
    else if (g_Supervisor.cfg.musicMode == 1)
    {
        g_SoundPlayer.QueueCommand(10, 0, "dummy");
    }

    return 0;
}

int Supervisor::ReleaseMusic(int trackId)
{
    unsigned int index = 0;
    SupervisorMusicTrackRecord *track = g_SupervisorMusicTracks;

    do
    {
        if (track->trackId == trackId)
            break;
        ++index;
        ++track;
    } while (index < 19);

    if (index >= 19)
        return 1;

    int resolvedTrackId = g_SupervisorMusicTracks[index].trackId;
    if (g_Supervisor.cfg.musicMode == 2)
    {
        if (g_Supervisor.midiOutput != NULL)
        {
            g_Supervisor.midiOutput->ReleaseFileData(resolvedTrackId);
            return 0;
        }
    }
    else if (g_Supervisor.cfg.musicMode == 1)
    {
        g_SoundPlayer.QueueCommand(9, resolvedTrackId, "dummy");
    }
    else
    {
        return -1;
    }

    return 0;
}

int Supervisor::StopAudio()
{
    if (g_Supervisor.cfg.musicMode == 2)
    {
        if (g_Supervisor.midiOutput != NULL)
            g_Supervisor.midiOutput->StopPlayback();
    }
    else if (g_Supervisor.cfg.musicMode == 1)
    {
        if (g_Supervisor.IsMusicPreloaded())
            g_SoundPlayer.QueueCommand(4, 0, "dummy");
        else
            g_SoundPlayer.QueueCommand(3, 0, "dummy");
    }
    else
    {
        return -1;
    }

    return 0;
}

int Supervisor::FadeOutMusic(float durationSeconds)
{
    float fadeTime;

    if (g_Supervisor.cfg.musicMode == 2)
    {
        if (g_Supervisor.midiOutput != NULL)
            g_Supervisor.midiOutput->SetFadeOut(
                (unsigned int)(1000.0f * durationSeconds));
    }
    else if (g_Supervisor.cfg.musicMode == 1)
    {
        if (this->framerateMultiplier == 0.0f)
            fadeTime = durationSeconds;
        else if (this->framerateMultiplier > 1.0f)
            fadeTime = durationSeconds;
        else
            fadeTime = durationSeconds / this->framerateMultiplier;

        g_SoundPlayer.QueueCommand(5, (int)fadeTime, "");
    }
    else
    {
        return -1;
    }

    return 0;
}

// --- Merged from src/SupervisorCalculateFps.cpp ---

struct SupervisorCalculateFpsLayout
{
    unsigned char unknown000[0x43A];
    unsigned char frameskipConfig;
    unsigned char unknown43B[0x5A8 - 0x43B];
    int suppressFpsDisplay;
    unsigned char unknown5AC[0x5C0 - 0x5AC];
    float lagNumerator;
    float lagDenominator;
    short recordedFps;
    unsigned char unknown5CA[0x744 - 0x5CA];
    unsigned int fpsPerformanceFrequency;
};

typedef char SupervisorCalculateFrameskipAt43A[
    (offsetof(SupervisorCalculateFpsLayout, frameskipConfig) == 0x43A) ? 1 : -1];
typedef char SupervisorCalculateSuppressAt5A8[
    (offsetof(SupervisorCalculateFpsLayout, suppressFpsDisplay) == 0x5A8) ? 1 : -1];
typedef char SupervisorCalculateLagNumeratorAt5C0[
    (offsetof(SupervisorCalculateFpsLayout, lagNumerator) == 0x5C0) ? 1 : -1];
typedef char SupervisorCalculateLagDenominatorAt5C4[
    (offsetof(SupervisorCalculateFpsLayout, lagDenominator) == 0x5C4) ? 1 : -1];
typedef char SupervisorCalculateRecordedFpsAt5C8[
    (offsetof(SupervisorCalculateFpsLayout, recordedFps) == 0x5C8) ? 1 : -1];
typedef char SupervisorCalculateFrequencyAt744[
    (offsetof(SupervisorCalculateFpsLayout, fpsPerformanceFrequency) == 0x744) ? 1 : -1];

unsigned int g_FpsQpcSampleCount;
LARGE_INTEGER g_FpsLastQpc;
unsigned int g_FpsLastTime;
unsigned int g_FpsTimeInitialized;
unsigned int g_FpsFrameCount;
char g_FpsBuffer[256];
char g_FpsDebugBuffer[256];
extern AsciiManager g_AsciiManager;

void __fastcall SupervisorCalculateFps(int shouldDraw)
{
    float fps;
    float elapsed;
    DWORD currentTime;
    float framerate;
    SupervisorCalculateFpsLayout *supervisor =
        reinterpret_cast<SupervisorCalculateFpsLayout *>(&g_Supervisor);

    g_FpsFrameCount += (unsigned char)supervisor->frameskipConfig + 1;

    if (supervisor->fpsPerformanceFrequency == 0)
    {
        if ((g_FpsTimeInitialized & 1) == 0)
        {
            g_FpsTimeInitialized |= 1;
            g_FpsLastTime = timeGetTime();
        }

        currentTime = timeGetTime();
        if (currentTime < g_FpsLastTime)
        {
            g_FpsLastTime = currentTime;
            g_FpsFrameCount = 0;
        }

        if (currentTime - g_FpsLastTime >= 500)
        {
            elapsed = (float)(currentTime - g_FpsLastTime) * 0.001f;
            g_FpsLastTime = currentTime;
calculateFps:
            fps = (float)g_FpsFrameCount / elapsed;
            g_FpsFrameCount = 0;
            sprintf(g_FpsBuffer, "%.02ffps", fps);

            if ((g_GameManager.flags & 4) != 0 && shouldDraw)
            {
                framerate = 60.0f;
                supervisor->lagDenominator += framerate;

                if (fps > framerate * 0.89999998f)
                    supervisor->lagNumerator += framerate;
                else if (fps > framerate * 0.69999999f)
                    supervisor->lagNumerator += framerate * 0.80000001f;
                else if (fps > framerate * 0.5f)
                    supervisor->lagNumerator += framerate * 0.60000002f;
                else
                    supervisor->lagNumerator += framerate * 0.5f;

                if (!g_GameManager.IsReplayNeutral())
                    supervisor->recordedFps = (short)(fps + 0.5f);
                else
                    sprintf(g_FpsDebugBuffer, "%2d", supervisor->recordedFps);
            }
        }
    }
    else
    {
        LARGE_INTEGER currentQpc;

        if (g_FpsLastQpc.LowPart == 0)
            QueryPerformanceCounter(&g_FpsLastQpc);

        QueryPerformanceCounter(&currentQpc);
        if (currentQpc.LowPart < g_FpsLastQpc.LowPart)
        {
            g_FpsLastQpc = currentQpc;
            g_FpsFrameCount = 0;
        }

        if (currentQpc.LowPart >=
            g_FpsLastQpc.LowPart + (supervisor->fpsPerformanceFrequency >> 1))
        {
            elapsed = (float)(currentQpc.LowPart - g_FpsLastQpc.LowPart) /
                      (float)supervisor->fpsPerformanceFrequency;
            g_FpsLastQpc = currentQpc;
            g_FpsQpcSampleCount++;
            goto calculateFps;
        }
    }

    if (!supervisor->suppressFpsDisplay && shouldDraw && (g_GameManager.flags & 4) != 0)
    {
        Float3 fpsCounterPos(280.0f, 466.0f, 0.0f);
        g_AsciiManager.AddString(&fpsCounterPos, g_FpsBuffer);
    }
}

// --- Merged from src/SupervisorCheckFps.cpp ---

extern GameErrorContext g_GameErrorContext;
extern const char g_VsyncHighRefreshMessageNoPeriod[] = "\x90\x82\x92\xBC\x93\xAF\x8A\xFA\x82\xAA\x8E\xE6\x82\xEA\x82\xC4\x82\xC8\x82\xA2\x82\xA9\x81\x41\x83\x8A\x83\x74\x83\x8C\x83\x62\x83\x56\x83\x85\x83\x8C\x81\x5B\x83\x67\x82\xAA\x8D\x82\x82\xB7\x82\xAC\x82\xDC\x82\xB7\r\n"; // 垂直同期が取れてないか、リフレッシュレートが高すぎます\r\n
extern const char g_Force60FpsMessage[] = "\x8B\xAD\x90\xA7\x82\x55\x82\x4F\x83\x74\x83\x8C\x81\x5B\x83\x80\x83\x82\x81\x5B\x83\x68\x82\xC5\x93\xAE\x8D\xEC\x82\xB5\x82\xDC\x82\xB7\r\n"; // 強制６０フレームモードで動作します\r\n
extern const char g_VsyncHighRefreshMessage[] = "\x90\x82\x92\xBC\x93\xAF\x8A\xFA\x82\xAA\x8E\xE6\x82\xEA\x82\xC4\x82\xC8\x82\xA2\x82\xA9\x81\x41\x83\x8A\x83\x74\x83\x8C\x83\x62\x83\x56\x83\x85\x83\x8C\x81\x5B\x83\x67\x82\xAA\x8D\x82\x82\xB7\x82\xAC\x82\xDC\x82\xB7\x81\x42\r\n"; // 垂直同期が取れてないか、リフレッシュレートが高すぎます。\r\n

// Frame-time measurements occupy the real thirty-element local float array.
// Keep the original sampleCount postincrement and independent reads.

int SupervisorCheckFps()
{
    int frameIndex;
    int framesInWindow;
    DWORD lastTime;
    float samples[30];
    int sampleCount;
    DWORD currentTime;
    int deltaTime;
    float fps;
    int averageIndex;
    float average;
    Supervisor *supervisor = &g_Supervisor;

    frameIndex = 0;
    framesInWindow = 0;
    sampleCount = 0;

    timeBeginPeriod(1);
    lastTime = timeGetTime();
    timeEndPeriod(1);

    while (frameIndex < 600 && sampleCount < 4)
    {
        supervisor->d3dDevice->BeginScene();
        g_AnmManager->CopySurfaceToBackbuffer(
            8, 0, 0, 0, 0);
        supervisor->d3dDevice->EndScene();
        if (supervisor->d3dDevice->Present(NULL, NULL, NULL, NULL) < 0)
            supervisor->d3dDevice->Reset(&supervisor->presentParameters);

        ++frameIndex;
        timeBeginPeriod(1);
        currentTime = timeGetTime();
        timeEndPeriod(1);
        ++framesInWindow;
        // Retail subtracts the original WinMM clock DWORDs modulo 2^32
        // before consuming the signed elapsed-time window.
        deltaTime = static_cast<int>(currentTime - lastTime);

        if (deltaTime >= 700)
        {
            lastTime = currentTime;
            framesInWindow = 0;
        }
        else if (deltaTime >= 500)
        {
            fps = (float)framesInWindow * 1000.0f / deltaTime;
            if (fps >= 57.0f)
                samples[sampleCount++] = fps;
            lastTime = currentTime;
            framesInWindow = 0;
        }
    }

    if (g_Supervisor.IsVsyncDisabled())
        return 0;

    average = 0.0f;
    if (sampleCount >= 2)
    {
        for (averageIndex = 0; averageIndex < sampleCount; averageIndex++)
            average += samples[averageIndex];
        average /= averageIndex;
    }
    else
    {
        average = 1000.0f;
    }

    if (average > 160.0f)
    {
        g_GameErrorContext.Log(g_VsyncHighRefreshMessageNoPeriod);
        g_GameErrorContext.Log(g_Force60FpsMessage);
        supervisor->disableVsync = 1;
        return -2;
    }

    if (average >= 65.0f)
    {
        g_GameErrorContext.Log(g_VsyncHighRefreshMessage);
        g_GameErrorContext.Log(g_Force60FpsMessage);
        supervisor->disableVsync = 1;
        return -2;
    }

    return 0;
}

// --- Merged from src/SupervisorConfig.cpp ---

struct SupervisorConfigLayout
{
    unsigned char unknown_0000[0x388];
    GameConfiguration config;
    unsigned char unknown_0454[0x158];
    int disableVsync;
};

extern GameErrorContext g_GameErrorContext;
extern const char g_ConfigNotFoundMessage[] = "\x83\x52\x83\x93\x83\x74\x83\x42\x83\x4F\x83\x66\x81\x5B\x83\x5E\x82\xAA\x8C\xA9\x82\xC2\x82\xA9\x82\xE7\x82\xC8\x82\xA2\x82\xCC\x82\xC5\x8F\x89\x8A\xFA\x89\xBB\x82\xB5\x82\xDC\x82\xB5\x82\xBD\r\n"; // コンフィグデータが見つからないので初期化しました\r\n
extern const char g_ConfigAbnormalMessage[] = "\x83\x52\x83\x93\x83\x74\x83\x42\x83\x4F\x83\x66\x81\x5B\x83\x5E\x82\xAA\x88\xD9\x8F\xED\x82\xC5\x82\xB5\x82\xBD\x82\xCC\x82\xC5\x8D\xC4\x8F\x89\x8A\xFA\x89\xBB\x82\xB5\x82\xDC\x82\xB5\x82\xBD\r\n"; // コンフィグデータが異常でしたので再初期化しました\r\n
extern const char g_BgmVersionMismatchMessage[] = "BGM \x83\x66\x81\x5B\x83\x5E\x82\xCC\x83\x6F\x81\x5B\x83\x57\x83\x87\x83\x93\x82\xAA\x88\xE1\x82\xA2\x82\xDC\x82\xB7\r\n"; // BGM データのバージョンが違います\r\n
extern const char g_NoFogMessage[] = "\x83\x74\x83\x48\x83\x4F\x82\xCC\x8E\x67\x97\x70\x82\xF0\x97\x7D\x90\xA7\x82\xB5\x82\xDC\x82\xB7\r\n"; // フォグの使用を抑制します\r\n
extern const char g_Force16BitTexturesMessage[] = "16Bit \x82\xCC\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x82\xCC\x8E\x67\x97\x70\x82\xF0\x8B\xAD\x90\xA7\x82\xB5\x82\xDC\x82\xB7\r\n"; // 16Bit のテクスチャの使用を強制します\r\n
extern const char g_WindowedMessage[] = "\x83\x45\x83\x42\x83\x93\x83\x68\x83\x45\x83\x82\x81\x5B\x83\x68\x82\xC5\x8B\x4E\x93\xAE\x82\xB5\x82\xDC\x82\xB7\r\n"; // ウィンドウモードで起動します\r\n
extern const char g_ReferenceRasterizerMessage[] = "\x83\x8A\x83\x74\x83\x40\x83\x8C\x83\x93\x83\x58\x83\x89\x83\x58\x83\x5E\x83\x89\x83\x43\x83\x55\x82\xF0\x8B\xAD\x90\xA7\x82\xB5\x82\xDC\x82\xB7\r\n"; // リファレンスラスタライザを強制します\r\n
extern const char g_DisableDirectInputMessage[] = "\x83\x70\x83\x62\x83\x68\x81\x41\x83\x4C\x81\x5B\x83\x7B\x81\x5B\x83\x68\x82\xCC\x93\xFC\x97\xCD\x82\xC9 DirectInput \x82\xF0\x8E\x67\x97\x70\x82\xB5\x82\xDC\x82\xB9\x82\xF1\r\n"; // パッド、キーボードの入力に DirectInput を使用しません\r\n
extern const char g_PreloadMusicMessage[] = "\x82\x61\x82\x66\x82\x6C\x82\xF0\x83\x81\x83\x82\x83\x8A\x82\xC9\x93\xC7\x82\xDD\x8D\x9E\x82\xDD\x82\xDC\x82\xB7\r\n"; // ＢＧＭをメモリに読み込みます\r\n
extern const char g_DisableVsyncMessage[] = "\x90\x82\x92\xBC\x93\xAF\x8A\xFA\x82\xF0\x8E\xE6\x82\xE8\x82\xDC\x82\xB9\x82\xF1\r\n"; // 垂直同期を取りません\r\n
extern const char g_DisableTextBackgroundMessage[] = "\x95\xB6\x8E\x9A\x95\x60\x89\xE6\x82\xCC\x8A\xC2\x8B\xAB\x82\xF0\x8E\xA9\x93\xAE\x8C\x9F\x8F\x6F\x82\xB5\x82\xDC\x82\xB9\x82\xF1\r\n"; // 文字描画の環境を自動検出しません\r\n
extern const char g_ConfigWriteFailedMessage[] = "\x83\x74\x83\x40\x83\x43\x83\x8B\x82\xAA\x8F\x91\x82\xAB\x8F\x6F\x82\xB9\x82\xDC\x82\xB9\x82\xF1 %s\r\n"; // ファイルが書き出せません %s\r\n
extern const char g_ConfigWriteProtectedMessage[] = "\x83\x74\x83\x48\x83\x8B\x83\x5F\x82\xAA\x8F\x91\x8D\x9E\x82\xDD\x8B\xD6\x8E\x7E\x91\xAE\x90\xAB\x82\xC9\x82\xC8\x82\xC1\x82\xC4\x82\xA2\x82\xE9\x82\xA9\x81\x41\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xAA\x82\xA2\x82\xC1\x82\xCF\x82\xA2\x82\xA2\x82\xC1\x82\xCF\x82\xA2\x82\xC9\x82\xC8\x82\xC1\x82\xC4\x82\xDC\x82\xB9\x82\xF1\x82\xA9\x81\x48\r\n"; // フォルダが書込み禁止属性になっているか、ディスクがいっぱいいっぱいになってませんか？\r\n

int Supervisor::LoadConfig(char *configFile)
{
    SupervisorConfigLayout *globalSupervisor =
        reinterpret_cast<SupervisorConfigLayout *>(&g_Supervisor);
    SupervisorConfigLayout *supervisor =
        reinterpret_cast<SupervisorConfigLayout *>(this);
    int bgmBuffer[4];
    HANDLE bgmHandle;
    DWORD bytesRead;
    unsigned char *configFileBuffer;
    int fileSize;

    globalSupervisor->config.Initialize();
    configFileBuffer = FileSystem::OpenFile(configFile, &fileSize, 1);
    if (configFileBuffer == NULL)
    {
        g_GameErrorContext.Log(g_ConfigNotFoundMessage);
    SET_DEFAULT:
        globalSupervisor->config.Initialize();
        bgmHandle = CreateFileA("./thbgm.dat", GENERIC_READ, FILE_SHARE_READ, NULL,
                                OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
                                NULL);
        if (bgmHandle != INVALID_HANDLE_VALUE)
        {
            ReadFile(bgmHandle, bgmBuffer, sizeof(bgmBuffer), &bytesRead, NULL);
            CloseHandle(bgmHandle);
            if (bgmBuffer[0] != 0x5641575A || bgmBuffer[1] != 1 ||
                bgmBuffer[2] != 0x900)
            {
                g_GameErrorContext.Fatal(g_BgmVersionMismatchMessage);
                return -1;
            }
            globalSupervisor->config.musicMode = 1;
        }
        else
        {
            globalSupervisor->config.musicMode = 2;
        }
    }
    else
    {
        globalSupervisor->config = *(GameConfiguration *)configFileBuffer;
        g_ZunMemory.Free(configFileBuffer);
        if (globalSupervisor->config.valueAC >= 3 ||
            globalSupervisor->config.valueAD >= 2 ||
            globalSupervisor->config.musicMode >= 3 ||
            globalSupervisor->config.difficulty >= 6 ||
            globalSupervisor->config.valueAF >= 2 ||
            globalSupervisor->config.windowed >= 2 ||
            globalSupervisor->config.valueB2 >= 3 ||
            globalSupervisor->config.valueB3 >= 3 ||
            globalSupervisor->config.version != 0x90003 ||
            fileSize != sizeof(GameConfiguration))
        {
            g_GameErrorContext.Log(g_ConfigAbnormalMessage);
            goto SET_DEFAULT;
        }

        g_ControllerMapping.primaryBindings[0].v00 = globalSupervisor->config.controllerMapping.bindings[0].v00;
        g_ControllerMapping.primaryBindings[0].v04 = globalSupervisor->config.controllerMapping.bindings[0].v04;
        g_ControllerMapping.primaryBindings[0].v08 = globalSupervisor->config.controllerMapping.bindings[0].v08;
        g_ControllerMapping.primaryBindings[0].v0C = globalSupervisor->config.controllerMapping.bindings[0].v0C;
        g_ControllerMapping.primaryBindings[0].v10 = globalSupervisor->config.controllerMapping.bindings[0].v10;
        g_ControllerMapping.primaryBindings[1].v00 = globalSupervisor->config.controllerMapping.bindings[1].v00;
        g_ControllerMapping.primaryBindings[1].v04 = globalSupervisor->config.controllerMapping.bindings[1].v04;
        g_ControllerMapping.primaryBindings[1].v08 = globalSupervisor->config.controllerMapping.bindings[1].v08;
        g_ControllerMapping.primaryBindings[1].v0C = globalSupervisor->config.controllerMapping.bindings[1].v0C;
        g_ControllerMapping.primaryBindings[1].v10 = globalSupervisor->config.controllerMapping.bindings[1].v10;
        g_ControllerMapping.primaryBindings[2].v00 = globalSupervisor->config.controllerMapping.bindings[2].v00;
        g_ControllerMapping.primaryBindings[2].v04 = globalSupervisor->config.controllerMapping.bindings[2].v04;
        g_ControllerMapping.primaryBindings[2].v08 = globalSupervisor->config.controllerMapping.bindings[2].v08;
        g_ControllerMapping.primaryBindings[2].v0C = globalSupervisor->config.controllerMapping.bindings[2].v0C;
        g_ControllerMapping.primaryBindings[2].v10 = globalSupervisor->config.controllerMapping.bindings[2].v10;
        g_ControllerMapping.secondaryBindings[0].v00 = globalSupervisor->config.controllerMapping.bindings[3].v00;
        g_ControllerMapping.secondaryBindings[0].v04 = globalSupervisor->config.controllerMapping.bindings[3].v04;
        g_ControllerMapping.secondaryBindings[0].v08 = globalSupervisor->config.controllerMapping.bindings[3].v08;
        g_ControllerMapping.secondaryBindings[0].v0C = globalSupervisor->config.controllerMapping.bindings[3].v0C;
        g_ControllerMapping.secondaryBindings[0].v10 = globalSupervisor->config.controllerMapping.bindings[3].v10;
        g_ControllerMapping.secondaryBindings[1].v00 = globalSupervisor->config.controllerMapping.bindings[4].v00;
        g_ControllerMapping.secondaryBindings[1].v04 = globalSupervisor->config.controllerMapping.bindings[4].v04;
        g_ControllerMapping.secondaryBindings[1].v08 = globalSupervisor->config.controllerMapping.bindings[4].v08;
        g_ControllerMapping.secondaryBindings[1].v0C = globalSupervisor->config.controllerMapping.bindings[4].v0C;
        g_ControllerMapping.secondaryBindings[1].v10 = globalSupervisor->config.controllerMapping.bindings[4].v10;
        g_ControllerMapping.secondaryBindings[2].v00 = globalSupervisor->config.controllerMapping.bindings[5].v00;
        g_ControllerMapping.secondaryBindings[2].v04 = globalSupervisor->config.controllerMapping.bindings[5].v04;
        g_ControllerMapping.secondaryBindings[2].v08 = globalSupervisor->config.controllerMapping.bindings[5].v08;
        g_ControllerMapping.secondaryBindings[2].v0C = globalSupervisor->config.controllerMapping.bindings[5].v0C;
        g_ControllerMapping.secondaryBindings[2].v10 = globalSupervisor->config.controllerMapping.bindings[5].v10;
    }

    supervisor->disableVsync = 0;
    if (this->IsFogDisabled())
        g_GameErrorContext.Log(g_NoFogMessage);
    if (this->Is16BitTexturesForced())
        g_GameErrorContext.Log(g_Force16BitTexturesMessage);
    if (this->IsWindowed())
        g_GameErrorContext.Log(g_WindowedMessage);
    if (this->IsReferenceRasterizerForced())
        g_GameErrorContext.Log(g_ReferenceRasterizerMessage);
    if (this->IsDirectInputDisabled())
        g_GameErrorContext.Log(g_DisableDirectInputMessage);
    if (this->IsMusicPreloaded())
        g_GameErrorContext.Log(g_PreloadMusicMessage);
    if (this->IsVsyncDisabled())
    {
        g_GameErrorContext.Log(g_DisableVsyncMessage);
        globalSupervisor->disableVsync = 1;
    }
    if (this->IsTextBackgroundDetectionDisabled())
        g_GameErrorContext.Log(g_DisableTextBackgroundMessage);

    if (FileSystem::WriteDataToFile(configFile, &globalSupervisor->config,
                                    sizeof(GameConfiguration)) != 0)
    {
        g_GameErrorContext.Fatal(g_ConfigWriteFailedMessage, configFile);
        g_GameErrorContext.Fatal(g_ConfigWriteProtectedMessage);
        return -1;
    }
    return 0;
}

// --- Merged from src/SupervisorEnumControllers.cpp ---

namespace
{
// The enumeration callbacks write the same native Supervisor devices as
// the original 882-byte StartupThread and 405-byte DeletedCallback.
typedef char SupervisorEnumController0At14[
    (offsetof(Supervisor, controller0) == 0x14) ? 1 : -1];
typedef char SupervisorEnumController1At18[
    (offsetof(Supervisor, controller1) == 0x18) ? 1 : -1];
}

BOOL CALLBACK StartupEnumControllers(const DIDEVICEINSTANCEA *instance, void *unused)
{
    Supervisor *supervisor = &g_Supervisor;

    if (supervisor->controller0 == NULL)
    {
        supervisor->dinputIface->CreateDevice(
            instance->guidInstance, &supervisor->controller0, NULL);
        return TRUE;
    }

    if (supervisor->controller1 != NULL)
        return TRUE;

    return supervisor->dinputIface->CreateDevice(
               instance->guidInstance, &supervisor->controller1, NULL) < 0;
}

BOOL CALLBACK StartupEnumObjects0(const DIDEVICEOBJECTINSTANCEA *instance, void *unused)
{
    Supervisor *supervisor = &g_Supervisor;

    if ((instance->dwType & DIDFT_AXIS) != 0)
    {
        DIPROPRANGE range;
        range.diph.dwSize = sizeof(DIPROPRANGE);
        range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        range.diph.dwObj = instance->dwType;
        range.diph.dwHow = DIPH_BYID;
        range.lMin = -1000;
        range.lMax = 1000;
        if (supervisor->controller0->SetProperty(DIPROP_RANGE, &range.diph) < 0)
            return FALSE;
    }

    return TRUE;
}

BOOL CALLBACK StartupEnumObjects1(const DIDEVICEOBJECTINSTANCEA *instance, void *unused)
{
    Supervisor *supervisor = &g_Supervisor;

    if ((instance->dwType & DIDFT_AXIS) != 0)
    {
        DIPROPRANGE range;
        range.diph.dwSize = sizeof(DIPROPRANGE);
        range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        range.diph.dwObj = instance->dwType;
        range.diph.dwHow = DIPH_BYID;
        range.lMin = -1000;
        range.lMax = 1000;
        if (supervisor->controller1->SetProperty(DIPROP_RANGE, &range.diph) < 0)
            return FALSE;
    }

    return TRUE;
}

// --- Merged from src/SupervisorInitializeD3D.cpp ---

extern GameErrorContext g_GameErrorContext;

int SupervisorInitializeD3D()
{
    g_Supervisor.d3dIface = Direct3DCreate8(D3D_SDK_VERSION);
    if (g_Supervisor.d3dIface == NULL)
    {
        g_GameErrorContext.Fatal(
            "Direct3D \x83\x49\x83\x75\x83\x57\x83\x46\x83\x4e\x83\x67"
            "\x82\xcd\x89\xbd\x8c\xcc\x82\xa9\x8d\xec\x90\xac\x8f\x6f"
            "\x97\x88\x82\xc8\x82\xa9\x82\xc1\x82\xbd\r\n");
        return 1;
    }
    return 0;
}

// --- Merged from src/SupervisorRenderState.cpp ---

struct SupervisorRenderStateLayout
{
    unsigned char unknown000[0x08];
    IDirect3DDevice8 *d3dDevice;
    unsigned char unknown00C[0x794 - 0x0C];
    int fogState;
};

typedef char SupervisorRenderStateDeviceAt08[
    (offsetof(SupervisorRenderStateLayout, d3dDevice) == 0x08) ? 1 : -1];
typedef char SupervisorRenderStateFogAt794[
    (offsetof(SupervisorRenderStateLayout, fogState) == 0x794) ? 1 : -1];

int Supervisor::IsFogDisabled()
{
    return (this->cfg.options >> 2) & 1;
}

int Supervisor::IsMusicPreloaded()
{
    return (this->cfg.options >> 4) & 1;
}

int Supervisor::Is16BitTexturesForced()
{
    return this->cfg.options & 1;
}

int Supervisor::IsWindowed()
{
    return this->cfg.windowed;
}

int Supervisor::IsReferenceRasterizerForced()
{
    return (this->cfg.options >> 1) & 1;
}

int Supervisor::IsDirectInputDisabled()
{
    return (this->cfg.options >> 3) & 1;
}

int Supervisor::IsVsyncDisabled()
{
    return (this->cfg.options >> 5) & 1;
}

int Supervisor::IsTextBackgroundDetectionDisabled()
{
    return (this->cfg.options >> 6) & 1;
}

int Supervisor::EnableFog()
{
    SupervisorRenderStateLayout *supervisor =
        reinterpret_cast<SupervisorRenderStateLayout *>(this);

    g_AnmManager->FlushVertexBuffer();
    if (supervisor->fogState != 1) {
        supervisor->fogState = 1;
        return supervisor->d3dDevice->SetRenderState(D3DRS_FOGENABLE, TRUE);
    }
    return 0;
}

int Supervisor::DisableFog()
{
    SupervisorRenderStateLayout *supervisor =
        reinterpret_cast<SupervisorRenderStateLayout *>(this);

    g_AnmManager->FlushVertexBuffer();
    if (supervisor->fogState != 0) {
        supervisor->fogState = 0;
        return supervisor->d3dDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
    }
    return 0;
}

void Supervisor::SetRenderState(int state, int value)
{
    SupervisorRenderStateLayout *supervisor =
        reinterpret_cast<SupervisorRenderStateLayout *>(this);

    g_AnmManager->FlushVertexBuffer();
    supervisor->d3dDevice->SetRenderState(
        static_cast<D3DRENDERSTATETYPE>(state), static_cast<DWORD>(value));
}

// --- Merged from src/SupervisorServiceChannels.cpp ---

extern short __fastcall SampleNetworkInput(int side);

void __fastcall ResetSupervisorServiceChannels()
{
    SampleNetworkInput(0);
    SampleNetworkInput(1);
    SampleNetworkInput(2);
}

// --- Merged from src/SupervisorSnapshot.cpp ---

extern GameErrorContext g_GameErrorContext;

#pragma pack(push, 1)
struct SnapshotBitmapFileHeader
{
    unsigned short type;
    unsigned int size;
    unsigned short reserved1;
    unsigned short reserved2;
    unsigned int offBits;
};
#pragma pack(pop)

struct SupervisorSnapshotLayout
{
    unsigned char unknown_0000[0x08];
    IDirect3DDevice8 *d3dDevice;
    unsigned char unknown_000C[0x358 - 0x0C];
    D3DFORMAT backBufferFormat;
};

int Supervisor::TakeSnapshot(const char *filePath)
{
    SupervisorSnapshotLayout *supervisor =
        reinterpret_cast<SupervisorSnapshotLayout *>(this);
    SnapshotBitmapFileHeader fileHeader;
    BITMAPINFOHEADER *infoHeader = NULL;
    unsigned char *pixels = NULL;
    IDirect3DSurface8 *backbuffer = NULL;
    D3DLOCKED_RECT lockedRect;
    HANDLE file;
    int widthBytes;
    int y;
    int x;
    int srcRowDelta;
    unsigned char *dst;
    unsigned char *src;
    unsigned char *dstRow;
    unsigned char *srcRow;

    supervisor->d3dDevice->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &backbuffer);

    memset(&fileHeader, 0, sizeof(fileHeader));
    fileHeader.type = *reinterpret_cast<const unsigned short *>("BM");
    fileHeader.offBits = 0x36;
    fileHeader.size = fileHeader.offBits;

    switch (supervisor->backBufferFormat)
    {
    case D3DFMT_R5G6B5:
        g_GameErrorContext.Log("16bit \x82\xcd\x8e\xe6\x82\xe8\x8d\x9e\x82\xdf\x82\xc8\x82\xa2\r\n");
        goto cleanup;

    case D3DFMT_X8R8G8B8:
        infoHeader = (BITMAPINFOHEADER *)g_ZunMemory.Alloc(0x2C, "./system\\global.h");
        if (infoHeader == NULL)
        {
            g_GameErrorContext.Log("snapShotScreen : \x8a\x6d\x95\xdb\x82\xb5\x82\xad\x82\xe8\r\n");
            goto cleanup;
        }
        memset(infoHeader, 0, 0x2C);
        widthBytes = 0x780;
        pixels = (unsigned char *)g_ZunMemory.Alloc(widthBytes * 0x1E0, "./system\\global.h");
        if (pixels == NULL)
        {
            g_GameErrorContext.Log("snapShotScreen : \x8a\x6d\x95\xdb\x82\xb5\x82\xad\x82\xe8\r\n");
            goto cleanup;
        }
        fileHeader.size += widthBytes * 0x1E0;
        infoHeader->biBitCount = 0x18;
        infoHeader->biSize = 0x28;
        infoHeader->biWidth = 0x280;
        infoHeader->biHeight = 0x1E0;
        infoHeader->biPlanes = 1;
        infoHeader->biCompression = 0;
        backbuffer->LockRect(&lockedRect, NULL, 0);
        // D3D supplies a signed pitch into the locked back buffer. Preserve
        // native DWORD negation for the row delta, then walk both genuine
        // byte buffers through their original independent channel copies.
        srcRowDelta = static_cast<int>(0u -
            static_cast<unsigned int>(lockedRect.Pitch));
        srcRow = static_cast<unsigned char *>(lockedRect.pBits) +
            static_cast<unsigned int>(lockedRect.Pitch) * 0x1DFu;
        dstRow = pixels;
        for (y = 0x1E0; y != 0; y--)
        {
            dst = dstRow;
            src = srcRow;
            for (x = 0; x < 0x280; x++)
            {
                *dst = *src++;
                ++dst;
                *dst = *src++;
                ++dst;
                *dst = *src;
                src += 2;
                ++dst;
            }
            srcRow += srcRowDelta;
            dstRow += widthBytes;
        }
        backbuffer->UnlockRect();
        file = CreateFileA(filePath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file == INVALID_HANDLE_VALUE)
            goto cleanup;
        WriteFile(file, &fileHeader, sizeof(fileHeader), (LPDWORD)&filePath, NULL);
        WriteFile(file, infoHeader, sizeof(BITMAPINFOHEADER), (LPDWORD)&filePath, NULL);
        WriteFile(file, pixels, widthBytes * 0x1E0, (LPDWORD)&filePath, NULL);
        CloseHandle(file);
        goto cleanup;

    default:
        g_GameErrorContext.Log("error ? .\\system\\mother.cpp\r\n");
        return 1;
    }

cleanup:
    if (backbuffer != NULL)
    {
        backbuffer->Release();
        backbuffer = NULL;
    }
    g_ZunMemory.Free(infoHeader);
    g_ZunMemory.Free(pixels);
    return 0;
}

// --- Merged from src/SupervisorTimer.cpp ---

struct SupervisorTimerLayout
{
    unsigned char unknown_0000[0x5B8];
    float gameSpeed;
};

void Supervisor::TickTimer(int *current, float *subFrame)
{
    if (reinterpret_cast<SupervisorTimerLayout *>(this)->gameSpeed <= 0.99f) {
        *subFrame += reinterpret_cast<SupervisorTimerLayout *>(this)->gameSpeed;
        *current = (int)*subFrame;
    } else {
        *current = *current + 1;
        *subFrame += 1.0f;
    }
}
