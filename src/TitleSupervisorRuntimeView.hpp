#pragma once

#include "SupervisorSetupLayoutView.hpp"
#include <stddef.h>

struct TitleFloat3View;

// Title callbacks borrow the complete native Supervisor allocation; only
// the separately original-bound Title method identities remain in this
// zero-extra-storage source-facing class.  Its anonymous status/FPs window
// is owned by Supervisor at +0x77C..+0x793, not duplicated here.
struct TitleSupervisorView : SupervisorSetupLayout {
    int ClearRecordingFpsWarningState();
    void HideLoadingVms();
};

typedef char TitleSupervisorUsesNativeStorage[
    (sizeof(TitleSupervisorView) == sizeof(Supervisor) &&
     offsetof(TitleSupervisorView, d3dDevice) == 0x08 &&
     offsetof(TitleSupervisorView, wantedState2) == 0x594 &&
     offsetof(TitleSupervisorView, framerateMultiplier) == 0x5B8 &&
     offsetof(TitleSupervisorView, textAnm) == 0x5CC &&
     offsetof(TitleSupervisorView, runningSubthreadHandle) == 0x6AC &&
     offsetof(TitleSupervisorView, subthreadCloseRequestActive) == 0x6B4 &&
     offsetof(TitleSupervisorView, subthreadActive) == 0x6B8 &&
     offsetof(TitleSupervisorView, loadingVmsHaveBeenSetup) == 0x740 &&
     offsetof(TitleSupervisorView, recordingFpsWarning) == 0x77C &&
     offsetof(TitleSupervisorView, playbackFpsWarning) == 0x780 &&
     offsetof(TitleSupervisorView, recordingFpsState3) == 0x790 &&
     offsetof(TitleSupervisorView, totalPlayTime) == 0x798) ? 1 : -1];
