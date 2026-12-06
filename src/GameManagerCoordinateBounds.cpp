#include "GameManagerResetView.hpp"

void GameManagerResetView::InitializeCoordinateBounds()
{
    coordinateOffsetX = -144.0f;
    coordinateOffsetY = 0.0f;
    playfieldWidth = 288.0f;
    playfieldHeight = 448.0f;
    playfieldMinX = -136.0f;
    playfieldMinY = 16.0f;
    playfieldClampWidth = 272.0f;
    playfieldClampHeight = 416.0f;
}
