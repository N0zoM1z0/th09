#include "PlayerShotInitializeView.hpp"
#include "PlayerEnemyTrackingNative.hpp"
#include "PlayerForwardAngleView.hpp"
#include <math.h>


int __fastcall PlayerShotSpawnCallbackType7(
    Player *player,
    PlayerShot *shot,
    int value,
    PlayerShtDescriptor *entry)
{
    if (value == entry->fireInterval)
    {
        PlayerEnemyTracking &tracking = player->tracking;
        float angle =
            reinterpret_cast<PlayerForwardAngleView *>(player)->AngleFromPlayerToPoint(
                reinterpret_cast<PlayerForwardAngleFloat3View *>(
                    &tracking.trackedX)) +
            entry->angle;

        if (tracking.trackedX < -144.0f)
            angle = -1.5707964f;

        reinterpret_cast<Player *>(player)->InitializeShot(
            reinterpret_cast<PlayerShot *>(shot),
            reinterpret_cast<PlayerShtDescriptor *>(entry));

        shot->velocity.x = cosf(angle) * entry->speed;
        shot->velocity.y = sinf(angle) * entry->speed;
        shot->angle = angle;
        return 1;
    }

    return 0;
}
