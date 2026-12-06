#include "ZunTimer.hpp"
#include "PlayerLifecycleView.hpp"

// Preserve the actual callback argument ABI while using the true Player and
// 0x484-byte constructed Shot allocation for every field.
struct PlayerShotUpdate2PlayerView;
struct PlayerShotUpdate2ShotView;
typedef char PlayerShot2NativeShapes[
    (offsetof(PlayerLifecycleView, transitionState) == 0x3031C &&
     offsetof(PlayerState3031CView, timer00) == 0 &&
     offsetof(PlayerState3031CView, shot) == 0x0C &&
     offsetof(PlayerShotCtorView, position) == 0x2A4 &&
     offsetof(PlayerShotCtorView, trailVectors) == 0x2B0 &&
     offsetof(PlayerShotCtorView, hitbox) == 0x430 &&
     offsetof(PlayerShotCtorView, velocity) == 0x43C &&
     offsetof(PlayerShotCtorView, trailSegmentCount) == 0x46A &&
     sizeof(PlayerShotCtorView) == 0x484) ? 1 : -1];

int __fastcall PlayerShotUpdateCallbackType2(
    PlayerShotUpdate2PlayerView *player,
    PlayerShotUpdate2ShotView *shot)
{
    PlayerLifecycleView *lifecycle = reinterpret_cast<PlayerLifecycleView *>(player);
    PlayerShotCtorView *nativeShot = reinterpret_cast<PlayerShotCtorView *>(shot);
    ZunTimer *stateTimer = &lifecycle->transitionState.timer00;

    if (*stateTimer <= 0)
    {
        *stateTimer = 0;
        lifecycle->transitionState.shot = 0;
        nativeShot->state = 0;
        return 1;
    }

    float velocityZ = nativeShot->velocity.z;
    nativeShot->position = lifecycle->position;
    float newX = velocityZ + nativeShot->position.x;
    nativeShot->position.z = 0.44f;
    nativeShot->position.x = newX;
    nativeShot->hitbox.y = nativeShot->position.y;
    nativeShot->vm.scale.y = nativeShot->position.y * (1.0f / 14.0f);
    nativeShot->position.y *= 0.5f;

    for (int i = 31; i > 0; --i)
    {
        nativeShot->trailVectors[i] = nativeShot->trailVectors[i - 1];
        nativeShot->trailVectors[i].y -= 1.0f;
    }

    // Original unbounded trail count increments its signed i386 loop word
    // with a wrapping DWORD INC, preserving the comparison below.
    for (int i = 0; i < nativeShot->trailSegmentCount;
         ++*reinterpret_cast<unsigned int *>(&i))
    {
        // The live even-indexed trail samples reside in the original 0x0C-byte
        // Float3 records at shot +0x2B0; use native i386 byte-address math.
        PlayerConstructedVector3View *point = reinterpret_cast<PlayerConstructedVector3View *>(
            reinterpret_cast<unsigned int>(&nativeShot->trailVectors[0]) +
            // Each paired sample index is multiplied in one real DWORD.
            (static_cast<unsigned int>(i) * 2u) * sizeof(nativeShot->trailVectors[0]));
        if (point->x >= -900.0f)
            lifecycle->CreateRectType4(
                reinterpret_cast<const PlayerRegionPointView *>(point),
                4.0f, 448.0f, 1, 1, 0);
    }

    nativeShot->trailVectors[0] =
        *reinterpret_cast<const PlayerConstructedVector3View *>(&nativeShot->position);
    (*stateTimer)--;
    return 0;
}
