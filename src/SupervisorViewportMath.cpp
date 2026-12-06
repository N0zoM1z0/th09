#include "SupervisorNetworkState.hpp"

// --- Merged from src/SupervisorViewportMath.cpp ---

extern "C" float __fastcall tanf(float value);

float __cdecl SupervisorCameraTan(float value)
{
    return tanf(value);
}

// --- Merged from src/SupervisorNetworkStateAccessors.cpp ---

int SupervisorNetworkState::GetRemotePeerId()
{
    return this->peerIds[1u - static_cast<unsigned int>(this->localSide)];
}
