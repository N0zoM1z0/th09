#include "ReplayRuntimeLeaves.hpp"
#include <stddef.h>
#include "ReplayInputState.hpp"
#include "ReplayManagerRuntimeView.hpp"

// --- Merged from src/ReplayRuntimeLeaves.cpp ---

unsigned short RngRuntimeView::GetSeed()
{
    return this->seed;
}

void RngRuntimeView::ResetGenerationCount()
{
    this->generationCount = 0;
}

int Supervisor::IsSpeedhackDetected()
{
    return (this->volatileFlags >> 3) & 1;
}

// --- Merged from src/ReplayInputIsHeld.cpp ---

typedef unsigned short u16;

u16 ReplayInputState::IsHeld(u16 mask)
{
    return historyCurrent & mask;
}

// --- Merged from src/ReplayInputWasPressed.cpp ---

unsigned short ReplayInputState::WasPressed(unsigned short buttons)
{
    return historyPressed & buttons;
}

// --- Merged from src/ReplayStageDispatch.cpp ---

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
