#include "PlayerEnemyTrackingNative.hpp"
#include <math.h>

float AddNormalizeAngle(float angle, float delta);

namespace Th09EclRunControl
{
float __stdcall VectorAngle(float y, float x);
}


int __fastcall PlayerShotUpdateCallbackType3(
    PlayerLifecycleView *player,
    PlayerShotCtorView *shot)
{
    if (shot->state == 1 && static_cast<int>(shot->timer) == 30)
    {
        float angle;

        const PlayerEnemyTrackingNativeView &tracking = player->tracking;
        if (tracking.trackedX >= -144.0f)
        {
            float xDelta =
                tracking.trackedX -
                shot->position.x;
            float yDelta =
                tracking.trackedY -
                shot->position.y;

            if (yDelta == 0.0f && xDelta == 0.0f)
            {
                angle = shot->angle + 1.5707964f;
            }
            else
            {
                angle =
                    Th09EclRunControl::VectorAngle(yDelta, xDelta) +
                    shot->angle;
            }
        }
        else
        {
            angle = -1.5707964f;
        }

        angle = AddNormalizeAngle(angle, 0.0f);
        shot->velocity.x = cosf(angle) * shot->speed;
        shot->velocity.y = sinf(angle) * shot->speed;
        shot->angle = angle;
    }

    return 0;
}
