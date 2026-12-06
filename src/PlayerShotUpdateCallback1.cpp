#include "ZunTimer.hpp"
#include "PlayerEnemyTrackingNative.hpp"
#include <math.h>

namespace Th09EclRunControl
{
float __stdcall VectorAngle(float y, float x);
}


int __fastcall PlayerShotUpdateCallbackType1(
    PlayerLifecycleView *player,
    PlayerShotCtorView *shot)
{
    float xDelta;
    float yDelta;
    float magnitude;

    if (shot->state == 1 &&
        static_cast<int>(shot->timer) >= 40 &&
        shot->timer.HasTicked())
    {
        const PlayerEnemyTrackingNativeView &tracking = player->tracking;
        if (tracking.trackedX > -900.0f)
        {
            // Preserve the independently original-bound operator float*()
            // call, but access the actual PlayerPositionView x/y subobject
            // rather than indexing past a pointer to its first float member.
            float *positionBytes = shot->position.operator float *();
            const PlayerPositionView &position =
                *reinterpret_cast<const PlayerPositionView *>(positionBytes);
            xDelta = tracking.trackedX - position.x;
            yDelta = tracking.trackedY - position.y;

            magnitude =
                sqrtf(xDelta * xDelta + yDelta * yDelta) /
                (shot->speed * 0.25f);
            if (magnitude < 1.0f)
                magnitude = 1.0f;

            xDelta = xDelta / magnitude + shot->velocity.x;
            yDelta = yDelta / magnitude + shot->velocity.y;
            magnitude = sqrtf(xDelta * xDelta + yDelta * yDelta);

            shot->speed = magnitude > 10.0f ? 10.0f : magnitude;
            if (shot->speed < 1.0f)
                shot->speed = 1.0f;

            shot->velocity.x =
                xDelta * shot->speed / magnitude;
            shot->velocity.y =
                yDelta * shot->speed / magnitude;
        }
        else if (shot->speed < 10.0f)
        {
            shot->speed += 0.33333334f;
            xDelta = shot->velocity.x;
            yDelta = shot->velocity.y;
            magnitude = sqrtf(xDelta * xDelta + yDelta * yDelta);
            shot->velocity.x =
                xDelta * shot->speed / magnitude;
            shot->velocity.y =
                yDelta * shot->speed / magnitude;
        }
    }

    shot->angle =
        Th09EclRunControl::VectorAngle(
            shot->velocity.y, shot->velocity.x);
    return 0;
}
