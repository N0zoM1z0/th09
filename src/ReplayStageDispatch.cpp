#include "ReplayManagerRuntimeView.hpp"

void __fastcall DispatchReplayStage(
    ReplayManager *manager, int replayMode)
{
    switch (replayMode)
    {
    case 0:
        ReplayManager::BeginRecordingStage(manager);
        break;
    case 1:
        ReplayManager::BeginPlaybackStage(manager);
        break;
    }
}
