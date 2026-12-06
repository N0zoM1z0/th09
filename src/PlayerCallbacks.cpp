#include "PlayerLifecycleView.hpp"
#include "RngRuntimeLeaves.hpp"
#include "ZunTimer.hpp"
#include <stddef.h>
#include "ExAttackController.hpp"
#include "GameManagerRuntimeView.hpp"
#include "PlayerPositionCallbackView.hpp"
#include "PlayerForwardAngleView.hpp"
#include "RuntimePolarMath.hpp"
#include "AsciiManager.hpp"

// --- Merged from src/PlayerEnemyCallbacks30408.cpp ---

struct PlayerEnemyCallback30408EnemyView
{
    unsigned char unknown0000[0x2D98];
    float value2D98;
    float value2D9C;
    int value2DA0;
    unsigned char unknown2DA4[0x5424 - 0x2DA4];
    ZunTimer specialAttackTimer;
};

typedef char PlayerEnemy30408ValueAt2D98[
    (offsetof(PlayerEnemyCallback30408EnemyView, value2D98) == 0x2D98) ? 1 : -1];
typedef char PlayerEnemy30408TimerAt5424[
    (offsetof(PlayerEnemyCallback30408EnemyView, specialAttackTimer) == 0x5424) ? 1 : -1];

extern RngRuntimeView g_ReplayRng;

int __fastcall PlayerEnemyCallback30408Default(
    Player *,
    PlayerEnemyCallback30408EnemyView *enemy)
{
    enemy->value2D98 = g_ReplayRng.GetRandomF32SignedInRange(0.1f);
    float value;
    if (enemy->specialAttackTimer > 120)
        value = -1.0f;
    else
        value = static_cast<float>(enemy->specialAttackTimer) *
            -0.008333333767950535f;
    enemy->value2D9C = value;
    enemy->value2DA0 = 0;
    enemy->specialAttackTimer++;
    return 0;
}

int __fastcall PlayerEnemyCallback30408Type2(
    Player *,
    PlayerEnemyCallback30408EnemyView *enemy)
{
    enemy->value2D98 = 0.0f;
    enemy->value2D9C = 0.0f;
    enemy->value2DA0 = 0;
    enemy->specialAttackTimer++;
    return 0;
}

int __fastcall PlayerEnemyCallback30408Type4(
    Player *,
    PlayerEnemyCallback30408EnemyView *enemy)
{
    enemy->value2D98 = g_ReplayRng.GetRandomF32SignedInRange(0.1f);
    float value;
    if (enemy->specialAttackTimer > 120)
        value = -1.5f;
    else
        value = static_cast<float>(enemy->specialAttackTimer) *
            -0.012500000186264515f;
    enemy->value2D9C = value;
    enemy->value2DA0 = 0;
    enemy->specialAttackTimer++;
    return 0;
}

// --- Merged from src/PlayerOwnerRewardCallbacks.cpp ---

// Reward callbacks receive the real Player +0x30410 owner-state window.
// Its +0x30 spawn counter and +0x34 accumulated reward are shared with
// exact ApplyReward; there is no separate callback state allocation.
typedef char PlayerRewardCallbackNativeStateAt34[
    (sizeof(PlayerOwnerState) == 0x44 &&
     offsetof(PlayerOwnerState, playerOwner) == 0x00 &&
     offsetof(PlayerOwnerState, spawnCounter) == 0x30 &&
     offsetof(PlayerOwnerState, value34) == 0x34) ? 1 : -1];


int __fastcall PlayerOwnerRewardCallbackType1(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 3 * (40 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            2,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 4 * g_GameManager.rankLevel - 120;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType2(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 2 * (45 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            3,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 2 * g_GameManager.rankLevel - 90;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType3(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 70 - 3 * g_GameManager.rankLevel)
    {
        g_GameManager.exAttackController->Spawn(
            13,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 -= 70;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType4(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 5 * (28 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            14,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 5 * g_GameManager.rankLevel - 140;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType5(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 25 - g_GameManager.rankLevel / 2)
    {
        g_GameManager.exAttackController->Spawn(
            5,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += g_GameManager.rankLevel / 2 - 25;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType6(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 100 - 3 * g_GameManager.rankLevel)
    {
        g_GameManager.exAttackController->Spawn(
            15,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 5 * g_GameManager.rankLevel - 140;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType7(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 200 - 3 * g_GameManager.rankLevel)
    {
        g_GameManager.exAttackController->Spawn(
            6,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        int oldValue30 = state->spawnCounter;
        state->value34 += 3 * g_GameManager.rankLevel - 200;
        state->spawnCounter = oldValue30 - 5;
        if (state->spawnCounter < 0)
            state->spawnCounter = 0;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType8(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 100 - 3 * g_GameManager.rankLevel)
    {
        g_GameManager.exAttackController->Spawn(
            16,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 3 * g_GameManager.rankLevel - 100;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType9(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 2 * (30 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            17,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 2 * g_GameManager.rankLevel - 60;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType10(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 4 * (25 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            18,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 4 * g_GameManager.rankLevel - 100;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType11(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 5 * (28 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            19,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 5 * g_GameManager.rankLevel - 140;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType12(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 4 * (40 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            20,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 4 * g_GameManager.rankLevel - 160;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType13(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 5 * (28 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            21,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 5 * g_GameManager.rankLevel - 140;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType14(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 100 - 3 * g_GameManager.rankLevel)
    {
        g_GameManager.exAttackController->Spawn(
            25,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 5 * g_GameManager.rankLevel - 140;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType15(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 80 - 3 * g_GameManager.rankLevel)
    {
        g_GameManager.exAttackController->Spawn(
            26,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 3 * g_GameManager.rankLevel - 80;
    }
    return 0;
}

int __fastcall PlayerOwnerRewardCallbackType0(
    PlayerOwnerState *base, PlayerPosition *position)
{
    PlayerOwnerState *state = base;

    while (state->value34 >= 5 * (28 - g_GameManager.rankLevel))
    {
        g_GameManager.exAttackController->Spawn(
            0,
            reinterpret_cast<const Float3 *>(position),
            state->playerOwner->sideIndex,
            0);
        state->value34 += 5 * g_GameManager.rankLevel - 140;
    }
    return 0;
}

// --- Merged from src/PlayerPositionCallback.cpp ---

int PlayerPositionCallbackView::InvokePositionCallback(
    PlayerPosition *position)
{
    return callback30404(this, position);
}

// --- Merged from src/PlayerPositionCallback30404Type1.cpp ---

struct PlayerType1RangeSourceView
{
    unsigned char unknown00[0x84];
    float scale84;
};

struct PlayerPositionCallbackType1View
{
    unsigned char unknown00000[0x368];
    PlayerType1RangeSourceView *rangeSource368;
    unsigned char unknown0036C[0x1B88 - 0x36C];
    PlayerPosition position;
};

int __fastcall PlayerPositionCallback30404Type1(
    PlayerPositionCallbackType1View *player,
    const PlayerPosition *other)
{
    float playerY = player->position.y + 32.0f;
    if (playerY <= other->y)
        return 0;

    float shiftedY = other->y - (playerY - 448.0f);
    float deltaX = other->x - player->position.x;

    float limit =
        (200704.0f - shiftedY * shiftedY) *
        player->rangeSource368->scale84 *
        player->rangeSource368->scale84;
    if (limit < 196.0f)
        limit = 196.0f;

    return deltaX * deltaX <= limit;
}

// --- Merged from src/PlayerPositionCallback30404Type2.cpp ---

struct PlayerType2RangeSourceView
{
    unsigned char unknown00[0x7C];
    float radius;
    float angle;
    float width84;
};

struct PlayerPositionCallbackType2View
{
    unsigned char unknown00000[0x368];
    PlayerType2RangeSourceView *rangeSource368;
    unsigned char unknown0036C[0x1B88 - 0x36C];
    PlayerPosition position;
};

long double __stdcall AnmProjectionAbs(float value);

int __fastcall PlayerPositionCallback30404Type2(
    PlayerPositionCallbackType2View *player,
    const PlayerPosition *other)
{
    PlayerPosition delta = player->position - *other;
    PlayerType2RangeSourceView *source = player->rangeSource368;
    float radius = source->radius;

    if (delta.x * delta.x + delta.y * delta.y < radius * radius)
    {
        float angle =
            reinterpret_cast<PlayerForwardAngleView *>(player)
                ->AngleFromPlayerToPoint(
                    reinterpret_cast<PlayerForwardAngleFloat3View *>(
                        const_cast<PlayerPosition *>(other))) -
            source->angle;

        if (static_cast<float>(AnmProjectionAbs(angle)) > 3.1415927f)
        {
            if (angle > 0.0f)
                angle -= 6.2831855f;
            else
                angle += 6.2831855f;
        }

        return AnmProjectionAbs(angle) <= source->width84 * 0.5f;
    }

    return 0;
}

// --- Merged from src/PlayerPositionCallback30404Type9.cpp ---

struct PlayerType9RangeSourceView
{
    unsigned char unknown00[0x7C];
    float radius;
    float angle;
};

struct PlayerPositionCallbackType9View
{
    unsigned char unknown00000[0x368];
    PlayerType9RangeSourceView *rangeSource368;
    unsigned char unknown0036C[0x1B88 - 0x36C];
    PlayerPosition position;
};

typedef char PlayerType9RangeSourceAt368[
    (offsetof(PlayerPositionCallbackType9View, rangeSource368) == 0x368) ? 1 : -1];
typedef char PlayerType9PositionAt1B88[
    (offsetof(PlayerPositionCallbackType9View, position) == 0x1B88) ? 1 : -1];
// The polar helper writes only the first two coordinates of the real
// twelve-byte PlayerPosition. They share Float2's x/y word layout.
typedef char PlayerType9NativePolarCoordinates[
    (sizeof(PlayerPosition) == sizeof(Float3) &&
     offsetof(PlayerPosition, x) == offsetof(Float3, x) &&
     offsetof(PlayerPosition, y) == offsetof(Float3, y)) ? 1 : -1];

float AddNormalizeAngle(float angle, float delta);

int __fastcall PlayerPositionCallback30404Type9(
    PlayerPositionCallbackType9View *player,
    const PlayerPosition *other)
{
    PlayerPosition delta = player->position - *other;
    float distanceSquared =
        delta.x * delta.x + delta.y * delta.y;

    if (distanceSquared <
        player->rangeSource368->radius *
            player->rangeSource368->radius)
        return 1;

    if (distanceSquared >
        (player->rangeSource368->radius + 24.0f) *
            (player->rangeSource368->radius + 24.0f))
        return 0;

    SetPolar2D(reinterpret_cast<Float2 *>(&delta),
        player->rangeSource368->angle,
        player->rangeSource368->radius + 24.0f);
    delta += player->position;
    delta = delta - *other;
    if (delta.x * delta.x + delta.y * delta.y < 576.0f)
        return 1;

    float angle = AddNormalizeAngle(player->rangeSource368->angle, 1.0471976f);
    SetPolar2D(reinterpret_cast<Float2 *>(&delta),
        angle, player->rangeSource368->radius + 24.0f);
    delta += player->position;
    delta = delta - *other;
    if (delta.x * delta.x + delta.y * delta.y < 576.0f)
        return 1;

    angle = AddNormalizeAngle(player->rangeSource368->angle, 2.0943952f);
    SetPolar2D(reinterpret_cast<Float2 *>(&delta),
        angle, player->rangeSource368->radius + 24.0f);
    delta += player->position;
    delta = delta - *other;
    if (delta.x * delta.x + delta.y * delta.y < 576.0f)
        return 1;

    angle = AddNormalizeAngle(player->rangeSource368->angle, 3.1415927f);
    SetPolar2D(reinterpret_cast<Float2 *>(&delta),
        angle, player->rangeSource368->radius + 24.0f);
    delta += player->position;
    delta = delta - *other;
    if (delta.x * delta.x + delta.y * delta.y < 576.0f)
        return 1;

    angle = AddNormalizeAngle(player->rangeSource368->angle, 4.1887903f);
    SetPolar2D(reinterpret_cast<Float2 *>(&delta),
        angle, player->rangeSource368->radius + 24.0f);
    delta += player->position;
    delta = delta - *other;
    if (delta.x * delta.x + delta.y * delta.y < 576.0f)
        return 1;

    angle = AddNormalizeAngle(player->rangeSource368->angle, 5.2359877f);
    SetPolar2D(reinterpret_cast<Float2 *>(&delta),
        angle, player->rangeSource368->radius + 24.0f);
    delta += player->position;
    delta = delta - *other;
    return delta.x * delta.x + delta.y * delta.y < 576.0f;
}

// --- Merged from src/PlayerPositionPredicates30404.cpp ---

struct PlayerPredicateRangeSourceView
{
    unsigned char unknown00[0x7C];
    float radius;
};

struct PlayerPositionPredicateView
{
    unsigned char unknown00000[0x368];
    PlayerPredicateRangeSourceView *rangeSource368;
    unsigned char unknown0036C[0x1B88 - 0x36C];
    PlayerPosition position;
};

int __fastcall PlayerPositionCallback30404Type6(
    PlayerPositionPredicateView *player,
    const PlayerPosition *other)
{
    PlayerPosition delta = player->position - *other;
    float radius = player->rangeSource368->radius;
    return delta.x * delta.x < radius * radius;
}

int __fastcall PlayerPositionCallback30404Type7(
    PlayerPositionPredicateView *player,
    const PlayerPosition *other)
{
    PlayerPosition delta = player->position - *other;
    PlayerPredicateRangeSourceView *source = player->rangeSource368;
    float y = delta.y - source->radius * 1.5f;
    return delta.x * delta.x + y * y <
        source->radius * source->radius;
}

int __fastcall PlayerPositionCallback30404Type14(
    PlayerPositionPredicateView *player,
    const PlayerPosition *other)
{
    PlayerPosition delta = player->position - *other;
    float radius = player->rangeSource368->radius;
    return delta.y * delta.y < radius * radius;
}

int __fastcall PlayerPositionCallback30404Type15(
    PlayerPositionPredicateView *player,
    const PlayerPosition *other)
{
    PlayerPosition delta = player->position - *other;
    if (delta.x * delta.x <
            player->rangeSource368->radius *
                player->rangeSource368->radius ||
        delta.y * delta.y <
            player->rangeSource368->radius *
                player->rangeSource368->radius)
        return 1;
    return 0;
}

// --- Merged from src/PlayerPositionRangeCallback.cpp ---

struct PlayerRangeSourceView
{
    unsigned char unknown00[0x7C];
    float radius;
};

struct PlayerPositionRangeCallbackView
{
    unsigned char unknown00000[0x368];
    PlayerRangeSourceView *rangeSource368;
    unsigned char unknown0036C[0x1B88 - 0x36C];
    PlayerPosition position;
};

typedef char PlayerPositionRangeSourceAt368[
    (offsetof(PlayerPositionRangeCallbackView, rangeSource368) == 0x368) ? 1 : -1];
typedef char PlayerPositionRangePositionAt1B88[
    (offsetof(PlayerPositionRangeCallbackView, position) == 0x1B88) ? 1 : -1];

int __fastcall PlayerPositionCallbackWithinRange(
    PlayerPositionRangeCallbackView *player,
    const PlayerPosition *other)
{
    PlayerPosition delta = player->position - *other;
    float radius = player->rangeSource368->radius;
    return delta.x * delta.x + delta.y * delta.y < radius * radius;
}
