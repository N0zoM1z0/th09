#include <windows.h>
#include <stddef.h>
#include "Supervisor.hpp"
#include "AnmManager.hpp"
#include "AnmVmLifecycle.hpp"
#include "SupervisorDrawMainViews.hpp"
#include "ScreenEffect.hpp"
#include "SupervisorStartEffectView.hpp"
#include "TitleSupervisorRuntimeView.hpp"
#include "AnmCaptureRequest.hpp"
#include "SupervisorSetupLayoutView.hpp"
#include "AsciiManager.hpp"
#include "SupervisorLoadingSetupView.hpp"
#include "RngRuntimeLeaves.hpp"
#include "SupervisorFrameQueueStorageView.hpp"
#include "SupervisorNetworkState.hpp"
#include <mmsystem.h>
#include <string.h>
#include "Chain.hpp"
#include "SupervisorThreadStartView.hpp"

// --- Merged from src/SupervisorCriticalSectionLifecycle.cpp ---

// Both lock-lifetime leaves operate on the same five actual sections in
// the full Supervisor process-global, not a separate short prefix view.
void Supervisor::InitializeCriticalSections()
{
    for (int i = 0; i < 5; ++i)
        InitializeCriticalSection(&criticalSections[i]);
}

void Supervisor::DeleteCriticalSections()
{
    for (int i = 0; i < 5; ++i)
        DeleteCriticalSection(&criticalSections[i]);
}

// --- Merged from src/SupervisorDrawFps.cpp ---

namespace
{
struct SupervisorDrawFpsLayout
{
    unsigned char unknown000[0x478];
    int drawFpsVm;
};

typedef char SupervisorDrawFpsFieldAt478[
    (offsetof(SupervisorDrawFpsLayout, drawFpsVm) == 0x478) ? 1 : -1];
}

extern void __fastcall SupervisorCalculateFps(int shouldDraw);

int __fastcall SupervisorDrawFps(Supervisor *supervisor)
{
    SupervisorCalculateFps(1);

    SupervisorDrawFpsLayout *layout =
        reinterpret_cast<SupervisorDrawFpsLayout *>(supervisor);
    if (layout->drawFpsVm != 0)
    {
        g_Supervisor.ConfigureGameplayViewport(2);
        g_AnmManager->DrawNoRotation(g_Supervisor.networkMessageVm);
    }

    return 1;
}

// --- Merged from src/SupervisorDrawLoading.cpp ---

extern AnmVm g_SupervisorLoadingVms[3];

// These three original 0x2A4-byte startup animation VMs are an actual
// global array. Each callback rereads the live corresponding element.

int __fastcall SupervisorDrawLoading(Supervisor *unused)
{
    int i = 0;
    int count = 3;
    do
    {
        g_SupervisorLoadingVms[i].pos += g_SupervisorLoadingVms[i].pos2;
        g_AnmManager->Draw2D(&g_SupervisorLoadingVms[i]);
        g_SupervisorLoadingVms[i].pos -= g_SupervisorLoadingVms[i].pos2;
        i++;
    } while (--count != 0);

    return 1;
}

// --- Merged from src/SupervisorDrawMainLeaves.cpp ---

namespace
{
struct SupervisorDrawMainAnmStateView
{
    unsigned char unknown000000[0x123FC];
    void *surfaces[32];
    unsigned char unknown1247C[0x128E4 - 0x1247C];
    int spritesToDraw;
    unsigned char vertexStorage[0x2B28E8 - 0x128E8];
    void *vertexBufferEndPtr;
    void *vertexBufferStartPtr;
};

struct SupervisorDrawMainAsciiLayout
{
    unsigned char unknown0000[0x826B];
    unsigned char colorAlpha;
};

typedef char SupervisorDrawMainSurfaceAt123FC[
    (offsetof(SupervisorDrawMainAnmStateView, surfaces) == 0x123FC) ? 1 : -1];
typedef char SupervisorDrawMainSpritesAt128E4[
    (offsetof(SupervisorDrawMainAnmStateView, spritesToDraw) == 0x128E4) ? 1 : -1];
typedef char SupervisorDrawMainVertexStorageAt128E8[
    (offsetof(SupervisorDrawMainAnmStateView, vertexStorage) == 0x128E8) ? 1 : -1];
typedef char SupervisorDrawMainVertexEndAt2B28E8[
    (offsetof(SupervisorDrawMainAnmStateView, vertexBufferEndPtr) == 0x2B28E8) ? 1 : -1];
typedef char SupervisorDrawMainVertexStartAt2B28EC[
    (offsetof(SupervisorDrawMainAnmStateView, vertexBufferStartPtr) == 0x2B28EC) ? 1 : -1];
typedef char SupervisorDrawMainAsciiAlphaAt826B[
    (offsetof(SupervisorDrawMainAsciiLayout, colorAlpha) == 0x826B) ? 1 : -1];
}

void SupervisorDrawMainAnmManagerView::ResetDrawState()
{
    SupervisorDrawMainAnmStateView *anm =
        reinterpret_cast<SupervisorDrawMainAnmStateView *>(this);
    void *vertexStart = &anm->vertexStorage[0];
    anm->spritesToDraw = 0;
    anm->vertexBufferEndPtr = vertexStart;
    anm->vertexBufferStartPtr = vertexStart;
}

void *SupervisorDrawMainAnmManagerView::GetSurface(int surfaceIndex)
{
    // The ANM manager owns 32 real four-byte surface pointers at +0x123FC.
    // The runtime signed surface ID selects a raw original i386 DWORD slot.
    SupervisorDrawMainAnmStateView *anm =
        reinterpret_cast<SupervisorDrawMainAnmStateView *>(this);
    return *reinterpret_cast<void **>(
        reinterpret_cast<unsigned int>(&anm->surfaces[0]) +
        static_cast<unsigned int>(surfaceIndex) * sizeof(anm->surfaces[0]));
}

void SupervisorDrawMainAsciiManagerView::SetAlpha(int alpha)
{
    reinterpret_cast<SupervisorDrawMainAsciiLayout *>(this)->colorAlpha =
        static_cast<unsigned char>(alpha);
}

// --- Merged from src/SupervisorEffectLeaf.cpp ---

ScreenEffect *g_SupervisorScreenEffect;

void SupervisorStartEffectView::StartEffect(int index)
{
    if (g_SupervisorScreenEffect == NULL)
    {
        g_SupervisorScreenEffect = ScreenEffect::RegisterChain(
            (ScreenEffectType)(index + SCREEN_EFFECT_FULL_FADE_HOLD),
            60, 0, 0, 0, 1, 2);
    }
}

// --- Merged from src/SupervisorLoadingTransitions.cpp ---

// Both independently exact loading callbacks own the same native 0x2A4-byte
// ANM VM array as the exact Supervisor loading-VM and capture installers.
typedef char SupervisorLoadingTransitionNativeVms[
    (sizeof(AnmVm) == 0x2A4 &&
     offsetof(AnmVm, pendingInterrupt) == 0x1FE) ? 1 : -1];
extern AnmVm g_SupervisorLoadingVms[3];
extern ScreenEffect *g_SupervisorScreenEffect;

void Supervisor::HideLoadingVms()
{
    if (loadingVmsHaveBeenSetup == 1)
    {
        g_SupervisorLoadingVms[0].SetInterrupt(1);
        g_SupervisorLoadingVms[1].SetInterrupt(1);
        g_SupervisorLoadingVms[2].SetInterrupt(1);
        loadingVmsHaveBeenSetup = 0;
    }

    if (g_SupervisorScreenEffect != 0)
    {
        g_SupervisorScreenEffect->BeginFadeRelease();
        g_SupervisorScreenEffect = 0;
    }
}

void SupervisorSetupLayout::SetupLoadingVmsAndInitCapture(
    SetupLoadingPosition *position)
{
    if (loadingVmsHaveBeenSetup == 0)
    {
        loadingAnm->ExecuteAnmIdx(&g_SupervisorLoadingVms[0], 0);
        loadingAnm->ExecuteAnmIdx(&g_SupervisorLoadingVms[1], 1);
        loadingAnm->ExecuteAnmIdx(&g_SupervisorLoadingVms[2], 2);
        loadingVmsHaveBeenSetup = 1;

        g_SupervisorLoadingVms[0].pos =
            *reinterpret_cast<Float3 *>(position);
        g_SupervisorLoadingVms[1].pos =
            *reinterpret_cast<Float3 *>(position);
        g_SupervisorLoadingVms[2].pos =
            *reinterpret_cast<Float3 *>(position);
    }

    reinterpret_cast<AnmCaptureRequestView *>(g_AnmManager)
        ->QueueCaptureRequest(8, 0, 0, 640, 480, 0, 0, 640, 480);
}

void __fastcall FinishLoading(Supervisor *supervisor)
{
    if (supervisor->loadingVmsHaveBeenSetup == 1)
    {
        g_SupervisorLoadingVms[0].SetInterrupt(2);
        g_SupervisorLoadingVms[1].SetInterrupt(2);
        g_SupervisorLoadingVms[2].SetInterrupt(2);
        supervisor->loadingVmsHaveBeenSetup = 2;
    }

    if (g_SupervisorScreenEffect != 0)
    {
        g_SupervisorScreenEffect->BeginFadeRelease();
        g_SupervisorScreenEffect = 0;
    }
}

// --- Merged from src/SupervisorLoadingVms.cpp ---

extern AnmVm g_SupervisorLoadingVms[3];

void SupervisorLoadingSetupView::SetupLoadingVms(Float3 *position)
{
    if (this->loadingVmsHaveBeenSetup != 0)
        return;

    this->loadingAnm->ExecuteAnmIdx(&g_SupervisorLoadingVms[0], 0);
    this->loadingAnm->ExecuteAnmIdx(&g_SupervisorLoadingVms[1], 1);
    this->loadingAnm->ExecuteAnmIdx(&g_SupervisorLoadingVms[2], 2);
    this->loadingVmsHaveBeenSetup = 1;

    g_SupervisorLoadingVms[0].pos = *position;
    g_SupervisorLoadingVms[1].pos = *position;
    g_SupervisorLoadingVms[2].pos = *position;
}

// --- Merged from src/SupervisorMode4Reset.cpp ---

typedef char TitleResetNativeSupervisorState[
    (offsetof(Supervisor, networkTiming) == 0x458 &&
     offsetof(Supervisor, networkBusy) == 0x478 &&
     offsetof(Supervisor, frameEntries) == 0x47C &&
     sizeof(((Supervisor *)0)->frameEntries) == 0xF0 &&
     offsetof(Supervisor, lastReceivedFrames) == 0x56C &&
     sizeof(((Supervisor *)0)->lastReceivedFrames) == 0x18) ? 1 : -1];

extern RngRuntimeView g_ReplayRng;
extern void __fastcall SupervisorNetworkMarkActive(void *state);

void __fastcall ResetTitleMode4Supervisor(Supervisor *supervisor)
{
    supervisor->networkTiming.frameCounter = 0;
    supervisor->networkTiming.confirmedFrame = 0;
    supervisor->networkTiming.frameMode = 0;

    unsigned int now = timeGetTime();
    supervisor->networkTiming.frameStartTime = now;
    supervisor->networkTiming.lastFrameTime = now;
    supervisor->networkTiming.connectionTime = now;
    supervisor->networkBusy = 0;

    memset(supervisor->frameEntries, 0, sizeof(supervisor->frameEntries));
    memset(supervisor->lastReceivedFrames, 0, sizeof(supervisor->lastReceivedFrames));

    // The native Supervisor owns this queue and these two sentinels.
    g_Supervisor.InsertReceivedFrame(
        0, -9999, 0, (short)g_ReplayRng.GetSeed());
    g_Supervisor.InsertReceivedFrame(
        1, -9999, 0, (short)g_ReplayRng.GetSeed());

    SupervisorNetworkMarkActive(g_SupervisorNetworkState);
    g_SupervisorNetworkState->connectionState = 0;
}

// --- Merged from src/SupervisorRegisterChain.cpp ---

namespace
{
struct SupervisorRegisterLayout
{
    unsigned char unknown000[0x454];
    int calcCount;
    unsigned char unknown458[0x58C - 0x458];
    int wantedState;
    int curState;
};

typedef char SupervisorRegisterCalcCountAt454[
    (offsetof(SupervisorRegisterLayout, calcCount) == 0x454) ? 1 : -1];
typedef char SupervisorRegisterWantedAt58C[
    (offsetof(SupervisorRegisterLayout, wantedState) == 0x58C) ? 1 : -1];
typedef char SupervisorRegisterCurrentAt590[
    (offsetof(SupervisorRegisterLayout, curState) == 0x590) ? 1 : -1];
}

extern Chain g_Chain;
extern int __fastcall SupervisorDeletedCallback(Supervisor *supervisor);
extern int __fastcall SupervisorDrawFps(Supervisor *supervisor);
extern int __fastcall SupervisorDrawMain(Supervisor *supervisor);
extern int __fastcall SupervisorDrawLoading(Supervisor *unused);

int SupervisorRegisterChain()
{
    SupervisorRegisterLayout *supervisor =
        reinterpret_cast<SupervisorRegisterLayout *>(&g_Supervisor);

    supervisor->wantedState = 0;
    supervisor->curState = -1;
    supervisor->calcCount = 0;

    ChainElem *elem = g_Chain.CreateElem((ChainCallback)Supervisor::OnUpdate);
    elem->arg = &g_Supervisor;
    elem->addedCallback = (ChainLifetimeCallback)Supervisor::AddedCallback;
    elem->deletedCallback = (ChainLifetimeCallback)SupervisorDeletedCallback;

    int result = g_Chain.AddToCalcChain(elem, 0);
    if (result != 0)
        return result;

    elem = g_Chain.CreateElem((ChainCallback)SupervisorDrawFps);
    elem->arg = &g_Supervisor;
    g_Chain.AddToDrawChain(elem, 31);

    elem = g_Chain.CreateElem((ChainCallback)SupervisorDrawMain);
    elem->arg = &g_Supervisor;
    g_Chain.AddToDrawChain(elem, 0);

    elem = g_Chain.CreateElem((ChainCallback)SupervisorDrawLoading);
    elem->arg = &g_Supervisor;
    g_Chain.AddToDrawChain(elem, 2);

    return 0;
}

// --- Merged from src/SupervisorSubthread.cpp ---

// The exact 14-byte subthread predicate belongs to the same Supervisor
// +0x6AC thread-handle storage as the complete gameplay setup owner.
typedef char SupervisorSubthreadHandleAt6AC[
    (offsetof(Supervisor, runningSubthreadHandle) == 0x6AC) ? 1 : -1];

int __fastcall SupervisorSubthreadIsRunning(Supervisor *supervisor)
{
    return supervisor->runningSubthreadHandle != 0;
}

// --- Merged from src/SupervisorThreadClose.cpp ---

typedef char SupervisorThreadHandleAt6AC[
    (offsetof(SupervisorThreadCloseView, runningSubthreadHandle) == 0x6AC) ? 1 : -1];
typedef char SupervisorThreadCloseAt6B4[
    (offsetof(SupervisorThreadCloseView, subthreadCloseRequestActive) == 0x6B4) ? 1 : -1];
typedef char SupervisorThreadActiveAt6B8[
    (offsetof(SupervisorThreadCloseView, subthreadActive) == 0x6B8) ? 1 : -1];

void SupervisorThreadCloseView::ThreadClose()
{
    this->runningSubthreadHandle = NULL;
    this->subthreadCloseRequestActive = 0;
    this->subthreadActive = 0;
}

// --- Merged from src/SupervisorThreadStart.cpp ---

void SupervisorThreadStartView::ThreadClose()
{
    if (this->runningSubthreadHandlePtr != NULL)
    {
        this->subthreadCloseRequestActive = 1;
        while (WaitForSingleObject(this->runningSubthreadHandlePtr, 1000) == WAIT_TIMEOUT)
            Sleep(1);
        CloseHandle(this->runningSubthreadHandlePtr);
        this->runningSubthreadHandlePtr = NULL;
        this->subthreadCloseRequestActive = 0;
    }
}

int SupervisorThreadStartView::ThreadStart(
    LPTHREAD_START_ROUTINE startFunction, void *startParam)
{
    ThreadClose();
    runningSubthreadHandlePtr = CreateThread(
        NULL, 0, startFunction, startParam, 0, &runningSubthreadId);
    subthreadActive = 1;
    return runningSubthreadHandlePtr != NULL ? 0 : -1;
}
