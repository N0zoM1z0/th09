#pragma once
#include "TitleScreenReplayView.hpp"
#include <stddef.h>

// Both native TitleScreen replay renderers consume the same 50 original
// replay rows and paths, split between two 25-row on-screen columns.
struct TitleReplayNativeSlots
{
    enum
    {
        ReplayCount = sizeof(((TitleScreen *)0)->replays) /
                      sizeof(((TitleScreen *)0)->replays[0]),
        PathCount = sizeof(((TitleScreen *)0)->replayPaths) /
                    sizeof(((TitleScreen *)0)->replayPaths[0]),
        ColumnCount = 2,
        RowsPerColumn = ReplayCount / ColumnCount,
        StageCount = sizeof(((ReplayDataView *)0)->frameStart[0]) /
                     sizeof(((ReplayDataView *)0)->frameStart[0][0])
    };
};
typedef char TitleReplayNativeSlotDimensions[
    (TitleReplayNativeSlots::ReplayCount == 50 &&
     TitleReplayNativeSlots::PathCount == 50 &&
     TitleReplayNativeSlots::ColumnCount == 2 &&
     TitleReplayNativeSlots::RowsPerColumn == 25 &&
     TitleReplayNativeSlots::StageCount == 10 &&
     offsetof(TitleScreen, replays) == 0x68E4 &&
     sizeof(((TitleScreen *)0)->replays) == 0x6018 &&
     offsetof(TitleScreen, currentReplay) ==
         offsetof(TitleScreen, replays) +
         sizeof(((TitleScreen *)0)->replays) &&
     offsetof(TitleScreen, selectedReplay) == 0xC908 &&
     offsetof(TitleScreen, replayPaths) == 0x28C &&
     sizeof(ReplayDataView) == 0x1EC) ? 1 : -1];
