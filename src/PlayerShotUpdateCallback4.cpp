#include "ZunTimer.hpp"
#include "PlayerLifecycleView.hpp"

// Preserve the canonical callback's parameter type in its mangled ABI.
// The actual shot record used by this callback is PlayerShotCtorView.
struct PlayerShotUpdate4ShotView;
typedef char PlayerShotUpdate4NativeShotOffsets[
    (offsetof(PlayerShotCtorView, position) == 0x2A4 &&
     offsetof(PlayerShotCtorView, velocity) == 0x43C &&
     offsetof(PlayerShotCtorView, timer) == 0x454 &&
     offsetof(PlayerShotCtorView, state) == 0x462) ? 1 : -1];

// Preserve only the original callback parameter type; the Player and shot
// data are the constructed native allocations, including position/center.
struct PlayerShotUpdate4PlayerView;

int __fastcall PlayerShotUpdateCallbackType4(
    PlayerShotUpdate4PlayerView *player,
    PlayerShotUpdate4ShotView *shot)
{
    PlayerLifecycleView *lifecycle =
        reinterpret_cast<PlayerLifecycleView *>(player);
    PlayerShotCtorView *nativeShot =
        reinterpret_cast<PlayerShotCtorView *>(shot);
    PlayerPositionView *position = &nativeShot->position;
    *position = lifecycle->position;
    // Retain the target's FLD position.y / FADD velocity.y order on VC7.1.
    // The temporary also keeps this 249-byte callback's exact x87 schedule
    // while the shot storage belongs to the native PlayerShotCtorView.
    float velocityY = nativeShot->velocity.y;
    nativeShot->position.y += velocityY;
    nativeShot->velocity.y -= 1.0f;

    PlayerTimerCtorView &timer = nativeShot->timer;
    if (timer >= 15)
    {
        lifecycle->movement.speedMultiplier1 = 1.0f;
        lifecycle->movement.speedMultiplier0 = 1.0f;
    }

    if (nativeShot->state == 1)
    {
        float width = static_cast<float>(timer) + 80.0f;
        PlayerPositionView center = *position;
        center.y -= 16.0f;
        center.x -= (width - 96.0f) * 0.5f;

        lifecycle->CreateRectType0(
            reinterpret_cast<const PlayerRegionPointView *>(&center), width, 40.0f, 15, 0, 0);
        lifecycle->CreateRectType1(
            reinterpret_cast<const PlayerRegionPointView *>(&center), width, 30.0f, 0, 0);
    }

    return 0;
}
