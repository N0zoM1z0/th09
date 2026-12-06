#include "RngRuntimeLeaves.hpp"
#include "Supervisor.hpp"
#include "SupervisorFrameQueueStorageView.hpp"
#include "SupervisorNetworkState.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include <stddef.h>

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
