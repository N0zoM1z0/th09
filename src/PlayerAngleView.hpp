#pragma once

#include <stddef.h>

struct PlayerAngleFloat3View
{
    float x;
    float y;
    float z;

    operator float *();
};

struct PlayerAngleView
{
    unsigned char unknown000[0x1B88];
    PlayerAngleFloat3View position;

    float AngleToPoint(PlayerAngleFloat3View *position);
};

typedef char PlayerAnglePositionAt1B88[
    (offsetof(PlayerAngleView, position) == 0x1B88) ? 1 : -1];
