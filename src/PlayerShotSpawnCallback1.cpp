#include "PlayerShotInitializeView.hpp"
#include "ZunTimer.hpp"
#include "PlayerLifecycleView.hpp"

// This callback's +0x3031C timer/shot record is the same genuine
// PlayerTransitionState constructed by Player at 0x41EE20. It is not
// a second source-only 0x1C-byte callback state allocation.

typedef char PlayerShotSpawn1RealNativeState[
    (sizeof(PlayerTransitionState) == 0x1C &&
     offsetof(Player, transitionState) == 0x3031C &&
     offsetof(PlayerTransitionState, timer00) == 0x00 &&
     offsetof(PlayerTransitionState, shot) == 0x0C &&
     sizeof(PlayerShot) == 0x484 &&
     offsetof(PlayerShot, sourceOption) == 0x468 &&
     offsetof(PlayerShot, trailSegmentCount) == 0x46A &&
     offsetof(PlayerShot, trailVectors) == 0x2B0 &&
     offsetof(PlayerShtDescriptor, positionOffsetX) == 0x04 &&
     offsetof(PlayerShtDescriptor, positionOffsetY) == 0x08 &&
     offsetof(PlayerShtDescriptor, sourceOptionIndex) == 0x20) ? 1 : -1];

int __fastcall PlayerShotSpawnCallbackType1(
    Player *player,
    PlayerShot *shot,
    int value,
    PlayerShtDescriptor *entry)
{
    if (value != entry->fireInterval)
        return 0;

    player->transitionState.timer00 = 30;
    player->transitionState.shot = shot;

    shot->sourceOption = entry->sourceOptionIndex;
    shot->velocity.z = entry->positionOffsetX;
    shot->auxiliary = entry->positionOffsetY;
    shot->trailSegmentCount = 15;

    player->InitializeShot(shot, entry);
    shot->shotType = 2;

    for (int i = 31; i >= 0; --i)
        shot->trailVectors[i].x = -999.0f;
    shot->position.x = -999.0f;

    return 1;
}
