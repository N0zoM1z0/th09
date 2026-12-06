#include "ReplayRuntimeLeaves.hpp"

unsigned short RngRuntimeView::GetSeed()
{
    return this->seed;
}

void RngRuntimeView::ResetGenerationCount()
{
    this->generationCount = 0;
}

int SupervisorReplayView::IsSpeedhackDetected()
{
    return (this->volatileFlags >> 3) & 1;
}
