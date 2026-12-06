#include "Supervisor.hpp"
#include "SupervisorThreadStartView.hpp"
#include "Midi.hpp"
#include "GameManagerRuntimeView.hpp"
#include "PbgArchive.hpp"
#include "ReplayManagerRuntimeView.hpp"
#include "SoundPlayer.hpp"
#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "TextHelper.hpp"
#include "ZunMemory.hpp"

#include <stddef.h>
#include <new>
#include <stdlib.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

namespace
{
struct DeletedMidiOutputView
{
    void PlayFile(int index);
};

// Both the exact startup caller and this full 405-byte delete callback
// own the same original Supervisor device, MIDI, startup VM and version
// fields. Keep the separate non-inline MIDI PlayFile declaration above.
typedef char DeletedDummyTimerAt384[
    (offsetof(Supervisor, dummyMidiTimer) == 0x384) ? 1 : -1];
typedef char DeletedMusicModeAt436[
    (offsetof(Supervisor, cfg) +
         offsetof(GameConfiguration, musicMode) == 0x436) ? 1 : -1];
typedef char DeletedStartupVmAt584[
    (offsetof(Supervisor, networkMessageVm) == 0x584) ? 1 : -1];
typedef char DeletedMidiAt5BC[
    (offsetof(Supervisor, midiOutput) == 0x5BC) ? 1 : -1];
typedef char DeletedVersionAt7AC[
    (offsetof(Supervisor, versionData) == 0x7AC) ? 1 : -1];
typedef char DeletedDevicesAt0C[
    (offsetof(Supervisor, dinputIface) == 0x0C &&
     offsetof(Supervisor, keyboard) == 0x10 &&
     offsetof(Supervisor, controller0) == 0x14 &&
     offsetof(Supervisor, controller1) == 0x18) ? 1 : -1];

typedef char DeletedGameManagerNativeSideAllocationOffsets[
    (offsetof(AsciiGameManagerSideView, runtime) == 0x1C &&
     offsetof(AsciiGameManagerView, sides) == 0 &&
     sizeof(AsciiGameManagerSideView) == 0x38) ? 1 : -1];
}


extern int SaveTitleScoreData();
extern void ReleaseEtamaAnm();
extern void SupervisorDeletedReleaseSubsystemC();

int SupervisorDeletedCallback(Supervisor *supervisor)
{
    Supervisor *globalSupervisor = &g_Supervisor;
    Supervisor *callbackSupervisor = supervisor;
    reinterpret_cast<SupervisorThreadStartView *>(&g_Supervisor)->ThreadClose();

    if (globalSupervisor->versionData != NULL)
    {
        g_ZunMemory.Free(globalSupervisor->versionData);
        globalSupervisor->versionData = NULL;
    }

    if (g_GameManager.sides[0].runtime != NULL)
        operator delete(g_GameManager.sides[0].runtime);
    g_GameManager.sides[0].runtime = NULL;

    if (g_GameManager.sides[1].runtime != NULL)
        operator delete(g_GameManager.sides[1].runtime);
    g_GameManager.sides[1].runtime = NULL;

    if (globalSupervisor->networkMessageVm != NULL)
    {
        operator delete(globalSupervisor->networkMessageVm);
        globalSupervisor->networkMessageVm = NULL;
    }

    g_AnmManager->ReleaseVertexBuffer();
    g_AnmManager->ReleaseAnm(0);
    g_AnmManager->ReleaseAnm(2);
    g_AnmManager->ReleaseSurface(8);

    AsciiManager::CutChain();
    g_SoundPlayer.QueueCommand(4, 0, "dummy");

    if (globalSupervisor->cfg.musicMode == 2 && globalSupervisor->midiOutput != NULL)
        reinterpret_cast<DeletedMidiOutputView *>(globalSupervisor->midiOutput)->PlayFile(30);

    g_GameManager.replayManager->Release();
    g_GameManager.replayManager = NULL;
    TextHelper::ReleaseTextBuffer();

    if (callbackSupervisor->keyboard != NULL)
        callbackSupervisor->keyboard->Unacquire();
    if (callbackSupervisor->keyboard != NULL)
    {
        callbackSupervisor->keyboard->Release();
        callbackSupervisor->keyboard = NULL;
    }

    if (callbackSupervisor->controller0 != NULL)
        callbackSupervisor->controller0->Unacquire();
    if (callbackSupervisor->controller1 != NULL)
        callbackSupervisor->controller1->Unacquire();
    if (callbackSupervisor->controller0 != NULL)
    {
        callbackSupervisor->controller0->Release();
        callbackSupervisor->controller0 = NULL;
    }
    if (callbackSupervisor->controller1 != NULL)
    {
        callbackSupervisor->controller1->Release();
        callbackSupervisor->controller1 = NULL;
    }
    if (callbackSupervisor->dinputIface != NULL)
    {
        callbackSupervisor->dinputIface->Release();
        callbackSupervisor->dinputIface = NULL;
    }

    g_PbgArchive.Release();

    if (globalSupervisor->dummyMidiTimer != NULL)
    {
        globalSupervisor->dummyMidiTimer->StopTimer();
        delete globalSupervisor->dummyMidiTimer;
        globalSupervisor->dummyMidiTimer = NULL;
    }

    SaveTitleScoreData();
    ReleaseEtamaAnm();
    SupervisorDeletedReleaseSubsystemC();
    return 0;
}
