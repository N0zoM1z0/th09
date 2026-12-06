#include "AsciiGameManagerView.hpp"
#include "Supervisor.hpp"

float GameManager::TransformPopupX(float value)
{
    return (float)g_Supervisor.renderCoordinateOrigin->x + value - this->coordinateOffsetX;
}

float GameManager::TransformPopupY(float value)
{
    return (float)g_Supervisor.renderCoordinateOrigin->y + value - this->coordinateOffsetY;
}

float GameManager::InverseTransformPopupX(float value)
{
    return value - (float)g_Supervisor.renderCoordinateOrigin->x + this->coordinateOffsetX;
}

float GameManager::InverseTransformPopupY(float value)
{
    return value - (float)g_Supervisor.renderCoordinateOrigin->y + this->coordinateOffsetY;
}
