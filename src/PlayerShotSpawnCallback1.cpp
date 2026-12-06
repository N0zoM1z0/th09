#include "PlayerShotInitializeView.hpp"
#include "ZunTimer.hpp"
#include "PlayerLifecycleView.hpp"

// This callback's +0x3031C timer/shot record is the same genuine
// PlayerState3031CView constructed by Player at 0x41EE20. It is not
// a second source-only 0x1C-byte callback state allocation.

typedef char PlayerShotSpawn1RealNativeState[
    (sizeof(PlayerState3031CView) == 0x1C &&
     offsetof(PlayerLifecycleView, transitionState) == 0x3031C &&
     offsetof(PlayerState3031CView, timer00) == 0x00 &&
     offsetof(PlayerState3031CView, shot) == 0x0C &&
     sizeof(PlayerShotCtorView) == 0x484 &&
     offsetof(PlayerShotCtorView, sourceOption) == 0x468 &&
     offsetof(PlayerShotCtorView, trailSegmentCount) == 0x46A &&
     offsetof(PlayerShotCtorView, trailVectors) == 0x2B0 &&
     offsetof(PlayerShtDescriptorView, positionOffsetX) == 0x04 &&
     offsetof(PlayerShtDescriptorView, positionOffsetY) == 0x08 &&
     offsetof(PlayerShtDescriptorView, sourceOptionIndex) == 0x20) ? 1 : -1];

int __fastcall PlayerShotSpawnCallbackType1(
    PlayerLifecycleView *player,
    PlayerShotCtorView *shot,
    int value,
    PlayerShtDescriptorView *entry)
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
