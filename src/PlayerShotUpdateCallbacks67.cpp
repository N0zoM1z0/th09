#include <math.h>
#include "PlayerLifecycleView.hpp"

float AddNormalizeAngle(float angle, float delta);

struct PlayerShotUpdate67PlayerView
{
};

struct PlayerShotUpdate67ShotView;
int __fastcall PlayerShotUpdateCallbackType6(
    PlayerShotUpdate67PlayerView *,
    PlayerShotUpdate67ShotView *shot)
{
    PlayerShotCtorView *nativeShot =
        reinterpret_cast<PlayerShotCtorView *>(shot);
    float angle =
        AddNormalizeAngle(nativeShot->angle, 0.07853981852531433f);
    nativeShot->angle = angle;

    float speed = nativeShot->speed * 0.96f;
    nativeShot->speed = speed;
    nativeShot->velocity.x = cosf(angle) * speed;
    nativeShot->velocity.y = sinf(angle) * speed;
    return 0;
}

int __fastcall PlayerShotUpdateCallbackType7(
    PlayerShotUpdate67PlayerView *,
    PlayerShotUpdate67ShotView *shot)
{
    PlayerShotCtorView *nativeShot =
        reinterpret_cast<PlayerShotCtorView *>(shot);
    float angle =
        AddNormalizeAngle(nativeShot->angle, -0.07853981852531433f);
    nativeShot->angle = angle;

    float speed = nativeShot->speed * 0.96f;
    nativeShot->speed = speed;
    nativeShot->velocity.x = cosf(angle) * speed;
    nativeShot->velocity.y = sinf(angle) * speed;
    return 0;
}
