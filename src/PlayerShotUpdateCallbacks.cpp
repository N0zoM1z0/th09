#include "PlayerLifecycleView.hpp"

struct PlayerShotUpdate5PlayerView
{
};

struct PlayerShotUpdate5ShotView;
int __fastcall PlayerShotUpdateCallbackType5(
    PlayerShotUpdate5PlayerView *,
    PlayerShotUpdate5ShotView *shot)
{
    PlayerShotCtorView *nativeShot =
        reinterpret_cast<PlayerShotCtorView *>(shot);
    if (nativeShot->mode == 1)
    {
        nativeShot->velocity.x = 0.0f;
        nativeShot->velocity.y = 0.0f;
        if (nativeShot->timer >= 90)
            nativeShot->state = 0;
    }

    nativeShot->flag = 1;
    return 0;
}
