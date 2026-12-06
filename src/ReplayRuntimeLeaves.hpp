#pragma once

#include "RngRuntimeLeaves.hpp"
#include "Supervisor.hpp"

typedef char SupervisorReplayFpsAt5C8[
    (offsetof(Supervisor, recordedFps) == 0x5C8 &&
     offsetof(Supervisor, volatileFlags) == 0x5D4 &&
     offsetof(Supervisor, playbackFpsWarning) == 0x780 &&
     offsetof(Supervisor, exeChecksum) == 0x7A0 &&
     offsetof(Supervisor, exeSize) == 0x7A4) ? 1 : -1];
