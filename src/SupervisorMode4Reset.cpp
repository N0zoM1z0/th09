#include "RngRuntimeLeaves.hpp"
#include "Supervisor.hpp"
#include "SupervisorFrameQueueStorageView.hpp"
#include "SupervisorNetworkState.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include <stddef.h>

// Keep the existing target-bound function argument and global symbol name,
// but share the real Supervisor's 0x7B0 storage.  No alternate 0x584-byte
// network/queue object is allocated in TH09.
struct TitleSupervisorView : Supervisor {};
typedef char TitleResetNativeSupervisorState[
    (sizeof(TitleSupervisorView) == sizeof(Supervisor) &&
     offsetof(TitleSupervisorView, networkTiming) == 0x458 &&
     offsetof(TitleSupervisorView, networkBusy) == 0x478 &&
     offsetof(TitleSupervisorView, frameEntries) == 0x47C &&
     sizeof(((TitleSupervisorView *)0)->frameEntries) == 0xF0 &&
     offsetof(TitleSupervisorView, lastReceivedFrames) == 0x56C &&
     sizeof(((TitleSupervisorView *)0)->lastReceivedFrames) == 0x18) ? 1 : -1];

extern TitleSupervisorView g_TitleSupervisor;
extern RngRuntimeView g_ReplayRng;
extern void __fastcall SupervisorNetworkMarkActive(void *state);

void __fastcall ResetTitleMode4Supervisor(TitleSupervisorView *supervisor)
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

    // The native title Supervisor owns this queue and these two sentinels.
    g_TitleSupervisor.InsertReceivedFrame(
        0, -9999, 0, (short)g_ReplayRng.GetSeed());
    g_TitleSupervisor.InsertReceivedFrame(
        1, -9999, 0, (short)g_ReplayRng.GetSeed());

    SupervisorNetworkMarkActive(g_SupervisorNetworkState);
    g_SupervisorNetworkState->connectionState = 0;
}
