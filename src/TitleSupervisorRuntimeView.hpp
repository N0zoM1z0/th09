#pragma once

#include "SupervisorSetupLayoutView.hpp"
#include <stddef.h>

typedef char TitleSupervisorUsesNativeStorage[
    (offsetof(Supervisor, d3dDevice) == 0x08 &&
     offsetof(Supervisor, wantedState2) == 0x594 &&
     offsetof(Supervisor, framerateMultiplier) == 0x5B8 &&
     offsetof(Supervisor, textAnm) == 0x5CC &&
     offsetof(Supervisor, runningSubthreadHandle) == 0x6AC &&
     offsetof(Supervisor, subthreadCloseRequestActive) == 0x6B4 &&
     offsetof(Supervisor, subthreadActive) == 0x6B8 &&
     offsetof(Supervisor, loadingVmsHaveBeenSetup) == 0x740 &&
     offsetof(Supervisor, recordingFpsWarning) == 0x77C &&
     offsetof(Supervisor, playbackFpsWarning) == 0x780 &&
     offsetof(Supervisor, recordingFpsState3) == 0x790 &&
     offsetof(Supervisor, totalPlayTime) == 0x798) ? 1 : -1];
