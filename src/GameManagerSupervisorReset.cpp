#include "GameManagerResetView.hpp"

#include <string.h>

void GameManagerResetView::ResetForSupervisorAdded()
{
    memset(this, 0, sizeof(*this));
    InitializeCoordinateBounds();
    resetFlag = 0;
    side0LifeSetting = 10;
    side1LifeSetting = 10;
}
