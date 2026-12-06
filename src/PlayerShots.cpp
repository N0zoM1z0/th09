#include "PlayerLifecycleView.hpp"
#include "AsciiGameManagerView.hpp"
#include "AnmManager.hpp"
#include "PlayerShotInitializeView.hpp"
#include "ZunTimer.hpp"
#include "EffectManager.hpp"
#include "PlayerSpawnFrameView.hpp"

// --- Merged from src/PlayerShotCollisionCallbacks.cpp ---

// Preserve the original callback ABI tags; the player is the full native
// Player and the position argument remains opaque here.
struct PlayerShotCallbackPlayerView;
struct PlayerShotCallbackPositionView;
int __fastcall PlayerShotCollisionCallbackType1(
    PlayerShotCallbackPlayerView *player,
    void *,
    PlayerShotCallbackPositionView *)
{
    Player *nativePlayer =
        reinterpret_cast<Player *>(player);
    ++nativePlayer->shotCollisionCount;
    return 0;
}

int __fastcall PlayerShotCollisionCallbackType2(
    PlayerShotCallbackPlayerView *,
    void *,
    PlayerShotCallbackPositionView *)
{
    return 1;
}

// --- Merged from src/PlayerShotDrawCallback1.cpp ---

struct PlayerShotDraw1PlayerView;
// Retain the original callback's opaque argument tag for its ABI symbol.
struct PlayerShotDraw1ShotView;

int __fastcall PlayerShotDrawCallbackType1(
    PlayerShotDraw1PlayerView *,
    PlayerShotDraw1ShotView *shot)
{
    // Recover the full constructed PlayerShot allocation instead of
    // maintaining a second sparse view of its VM/history/trail tail.
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
    unsigned int alpha = nativeShot->vm.color1Bytes[3];
    int index = 0;

    if (2 * nativeShot->trailSegmentCount > 0)
    {
        int alphaAccumulator = 0;
        PlayerVector3 *point = nativeShot->trailVectors;

        do
        {
            if (*reinterpret_cast<int *>(&point->x) ==
                static_cast<int>(0xC479C000u))
            {
                // The invalid-history sentinel exits this drawn-trail path
                // after restoring the shared VM alpha byte.
                nativeShot->vm.color1Bytes[3] = static_cast<unsigned char>(alpha);
                return 0;
            }

            nativeShot->vm.pos.x =
                g_GameManager.TransformPopupX(point->x);
            nativeShot->vm.pos.y =
                g_GameManager.TransformPopupY(point->y);
            nativeShot->vm.pos.z = 0.0f;

            nativeShot->vm.color1Bytes[3] = static_cast<unsigned char>(
                alpha -
                alphaAccumulator /
                    (2 * nativeShot->trailSegmentCount));

            g_AnmManager->Draw2D(
                &nativeShot->vm);

            ++index;
            // The original drawn trail advances through genuine contiguous
        // 0x0C-byte shot history records using an i386 DWORD address,
        // not a guessed independent C++ pointer/array bound.
        point = reinterpret_cast<PlayerVector3 *>(
            reinterpret_cast<unsigned int>(point) + sizeof(*point));
            alphaAccumulator += alpha;
        }
        while (index < 2 * nativeShot->trailSegmentCount);
        nativeShot->vm.color1Bytes[3] = static_cast<unsigned char>(alpha);
        return 0;
    }

    // The zero-trip path has a separate physical restore/return tail in TH09.
    nativeShot->vm.color1Bytes[3] = static_cast<unsigned char>(alpha);
    return 0;
}

// --- Merged from src/PlayerShotDrawCallback2.cpp ---

struct PlayerShotDraw2PlayerView;

// Preserve the callback ABI's original opaque parameter tag.
struct PlayerShotDraw2ShotView;
int __fastcall PlayerShotDrawCallbackType2(
    PlayerShotDraw2PlayerView *,
    PlayerShotDraw2ShotView *shot)
{
    // This callback shares the same constructed 0x484-byte shot allocation
    // as the Type1 draw path. Its four samples are the first four native
    // trail vectors, and its scale/color members are embedded in the ANM VM.
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
    unsigned int savedRed = nativeShot->vm.color1Bytes[2];
    unsigned int savedGreen = nativeShot->vm.color1Bytes[1];
    unsigned int savedBlue = nativeShot->vm.color1Bytes[0];
    unsigned int savedAlpha = nativeShot->vm.color1Bytes[3];

    int index = 0;
    int alphaAccumulator = 0;
    int greenAccumulator = 0;
    int redAccumulator = 0;
    PlayerVector3 *point = nativeShot->trailVectors;

    do
    {
        if (*reinterpret_cast<int *>(&point->x) ==
            static_cast<int>(0xC479C000u))
        {
            break;
        }

        float progress = static_cast<float>(index) * 0.33333334f;
        nativeShot->vm.color1Bytes[2] = static_cast<unsigned char>(
            redAccumulator / 4 + 63);
        nativeShot->vm.scale.x = 3.0f - progress;
        nativeShot->vm.color1Bytes[1] = static_cast<unsigned char>(
            greenAccumulator / 4 + 63);
        nativeShot->vm.scale.y = 4.0f - progress;
        nativeShot->vm.color1Bytes[3] = static_cast<unsigned char>(
            alphaAccumulator / 4 + 63);

        g_AnmManager->Draw2D(
            &nativeShot->vm);

        ++index;
        // The original drawn trail advances through genuine contiguous
        // 0x0C-byte shot history records using an i386 DWORD address,
        // not a guessed independent C++ pointer/array bound.
        point = reinterpret_cast<PlayerVector3 *>(
            reinterpret_cast<unsigned int>(point) + sizeof(*point));
        redAccumulator += savedRed;
        greenAccumulator += savedGreen;
        alphaAccumulator += savedAlpha;
    }
    while (index < 4);

    nativeShot->vm.color1Bytes[2] = static_cast<unsigned char>(savedRed);
    nativeShot->vm.color1Bytes[1] = static_cast<unsigned char>(savedGreen);
    nativeShot->vm.color1Bytes[0] = savedBlue;
    nativeShot->vm.color1Bytes[3] = static_cast<unsigned char>(savedAlpha);
    return 0;
}

// --- Merged from src/PlayerShotSpawnCallback1.cpp ---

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

// --- Merged from src/PlayerShotSpawnCallback3.cpp ---

struct PlayerShotSpawn3DescriptorView
{
    short scheduleValue00;
    unsigned char unknown02[0x36];
};

// Preserve the original shot callback parameter's ABI spelling.  Its
// physical +0x43C..+0x448 velocity fields are PlayerShot's
// native Float3, already used by movement and the exact update callback.
struct PlayerShotSpawn3ShotView;
typedef char PlayerShotSpawn3NativeVelocityAt43C[
    (offsetof(PlayerShot, velocity) == 0x43C) ? 1 : -1];

// Keep the recorded function-pointer ABI symbol; its receiver is the real
// Player, not an independent 0x1CE4-byte player model.
struct PlayerShotSpawn3PlayerView;

int __fastcall PlayerShotSpawnCallbackType3(
    PlayerShotSpawn3PlayerView *player,
    PlayerShotSpawn3ShotView *shot,
    int value,
    PlayerShotSpawn3DescriptorView *entry)
{
    if (value == entry->scheduleValue00)
    {
        reinterpret_cast<Player *>(player)->InitializeShot(
            reinterpret_cast<PlayerShot *>(shot),
            reinterpret_cast<PlayerShtDescriptor *>(entry));
        PlayerShot *nativeShot =
            reinterpret_cast<PlayerShot *>(shot);
        nativeShot->velocity.x = 0.0f;
        nativeShot->velocity.y = -24.0f;
        Player *lifecycle =
            reinterpret_cast<Player *>(player);
        lifecycle->movement.speedMultiplier1 = 0.5f;
        lifecycle->movement.speedMultiplier0 = 0.5f;
        return 1;
    }

    return 0;
}

// --- Merged from src/PlayerShotSpawnCallback6.cpp ---

struct PlayerShotSpawn6DescriptorView;
struct PlayerShotSpawn6ShotView;
struct PlayerShotSpawn6PlayerView;

int __fastcall PlayerShotSpawnCallbackType6(
    PlayerShotSpawn6PlayerView *player,
    PlayerShotSpawn6ShotView *shot,
    int value,
    PlayerShotSpawn6DescriptorView *entry)
{
    PlayerShtDescriptor *nativeEntry =
        reinterpret_cast<PlayerShtDescriptor *>(entry);
    if (value == nativeEntry->fireInterval)
    {
        PlayerShot *nativeShot =
            reinterpret_cast<PlayerShot *>(shot);
        reinterpret_cast<Player *>(player)->InitializeShot(
            nativeShot, nativeEntry);
        EffectFixedSlotManagerView *effectManager =
            reinterpret_cast<EffectFixedSlotManagerView *>(
                reinterpret_cast<Player *>(player)
                    ->sideState->effectManager);
        reinterpret_cast<EffectFloat3 &>(nativeShot->position) =
            reinterpret_cast<Effect *>(
                effectManager->GetFixedSlotEffect(5))->position;
        nativeShot->angle = -1.5707964f;
        nativeShot->velocity.x = 0.0f;
        nativeShot->velocity.y = -nativeEntry->speed;
        return 1;
    }
    return 0;
}

// --- Merged from src/PlayerShotSpawnCallbacks.cpp ---

struct PlayerShotSpawnPlayerView;
struct PlayerShotSpawnShotView;
struct PlayerShotSpawnDescriptorView;

int __fastcall PlayerShotSpawnCallbackType2(
    PlayerShotSpawnPlayerView *player,
    PlayerShotSpawnShotView *shot,
    int value,
    PlayerShotSpawnDescriptorView *entry)
{
    PlayerShtDescriptor *nativeEntry =
        reinterpret_cast<PlayerShtDescriptor *>(entry);
    if (value == nativeEntry->fireInterval)
    {
        PlayerShot *nativeShot =
            reinterpret_cast<PlayerShot *>(shot);
        reinterpret_cast<Player *>(player)->InitializeShot(
            nativeShot, nativeEntry);
        nativeShot->velocity.x = 0.0f;
        nativeShot->velocity.y = 0.0f;
        nativeShot->angle = nativeEntry->angle;
        return 1;
    }

    return 0;
}

int __fastcall PlayerShotSpawnCallbackType4(
    PlayerShotSpawnPlayerView *player,
    PlayerShotSpawnShotView *,
    int value,
    PlayerShotSpawnDescriptorView *entry)
{
    Player *nativePlayer =
        reinterpret_cast<Player *>(player);
    if (value == reinterpret_cast<PlayerShtDescriptor *>(entry)->fireInterval)
    {
        nativePlayer->sideState->effectManager->SpawnEffectInFixedSlot(
            TH09_EFFECT_PLAYER_SHOT_SPAWN,
            reinterpret_cast<const EffectFloat3 *>(&nativePlayer->position),
            5,
            static_cast<unsigned int>(-1));
    }
    return 0;
}

int __fastcall PlayerShotSpawnCallbackType5(
    PlayerShotSpawnPlayerView *player,
    PlayerShotSpawnShotView *shot,
    int value,
    PlayerShotSpawnDescriptorView *entry)
{
    Player *nativePlayer =
        reinterpret_cast<Player *>(player);
    EffectFixedSlotManagerView *effectManager =
        reinterpret_cast<EffectFixedSlotManagerView *>(
            nativePlayer->sideState->effectManager);
    Effect *effect = reinterpret_cast<Effect *>(
        effectManager->GetFixedSlotEffect(5));

    if (effect->active == 0 &&
        value == reinterpret_cast<PlayerShtDescriptor *>(entry)->fireInterval)
    {
        nativePlayer->InitializeShot(
            reinterpret_cast<PlayerShot *>(shot),
            reinterpret_cast<PlayerShtDescriptor *>(entry));
        return 1;
    }

    return 0;
}

// --- Merged from src/PlayerShotUpdateCallback2.cpp ---

// Preserve the actual callback argument ABI while using the true Player and
// 0x484-byte constructed Shot allocation for every field.
struct PlayerShotUpdate2PlayerView;
struct PlayerShotUpdate2ShotView;
typedef char PlayerShot2NativeShapes[
    (offsetof(Player, transitionState) == 0x3031C &&
     offsetof(PlayerTransitionState, timer00) == 0 &&
     offsetof(PlayerTransitionState, shot) == 0x0C &&
     offsetof(PlayerShot, position) == 0x2A4 &&
     offsetof(PlayerShot, trailVectors) == 0x2B0 &&
     offsetof(PlayerShot, hitbox) == 0x430 &&
     offsetof(PlayerShot, velocity) == 0x43C &&
     offsetof(PlayerShot, trailSegmentCount) == 0x46A &&
     sizeof(PlayerShot) == 0x484) ? 1 : -1];

int __fastcall PlayerShotUpdateCallbackType2(
    PlayerShotUpdate2PlayerView *player,
    PlayerShotUpdate2ShotView *shot)
{
    Player *lifecycle = reinterpret_cast<Player *>(player);
    PlayerShot *nativeShot = reinterpret_cast<PlayerShot *>(shot);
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
        PlayerVector3 *point = reinterpret_cast<PlayerVector3 *>(
            reinterpret_cast<unsigned int>(&nativeShot->trailVectors[0]) +
            // Each paired sample index is multiplied in one real DWORD.
            (static_cast<unsigned int>(i) * 2u) * sizeof(nativeShot->trailVectors[0]));
        if (point->x >= -900.0f)
            lifecycle->CreateRectType4(
                reinterpret_cast<const PlayerRegionPointView *>(point),
                4.0f, 448.0f, 1, 1, 0);
    }

    nativeShot->trailVectors[0] =
        *reinterpret_cast<const PlayerVector3 *>(&nativeShot->position);
    (*stateTimer)--;
    return 0;
}

// --- Merged from src/PlayerShotUpdateCallback4.cpp ---

// Preserve the canonical callback's parameter type in its mangled ABI.
// The actual shot record used by this callback is PlayerShot.
struct PlayerShotUpdate4ShotView;
typedef char PlayerShotUpdate4NativeShotOffsets[
    (offsetof(PlayerShot, position) == 0x2A4 &&
     offsetof(PlayerShot, velocity) == 0x43C &&
     offsetof(PlayerShot, timer) == 0x454 &&
     offsetof(PlayerShot, state) == 0x462) ? 1 : -1];

// Preserve only the original callback parameter type; the Player and shot
// data are the constructed native allocations, including position/center.
struct PlayerShotUpdate4PlayerView;

int __fastcall PlayerShotUpdateCallbackType4(
    PlayerShotUpdate4PlayerView *player,
    PlayerShotUpdate4ShotView *shot)
{
    Player *lifecycle =
        reinterpret_cast<Player *>(player);
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
    PlayerPosition *position = &nativeShot->position;
    *position = lifecycle->position;
    // Retain the target's FLD position.y / FADD velocity.y order on VC7.1.
    // The temporary also keeps this 249-byte callback's exact x87 schedule
    // while the shot storage belongs to the native PlayerShot.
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
        PlayerPosition center = *position;
        center.y -= 16.0f;
        center.x -= (width - 96.0f) * 0.5f;

        lifecycle->CreateRectType0(
            reinterpret_cast<const PlayerRegionPointView *>(&center), width, 40.0f, 15, 0, 0);
        lifecycle->CreateRectType1(
            reinterpret_cast<const PlayerRegionPointView *>(&center), width, 30.0f, 0, 0);
    }

    return 0;
}

// --- Merged from src/PlayerShotUpdateCallbacks.cpp ---

struct PlayerShotUpdate5PlayerView
{
};

struct PlayerShotUpdate5ShotView;
int __fastcall PlayerShotUpdateCallbackType5(
    PlayerShotUpdate5PlayerView *,
    PlayerShotUpdate5ShotView *shot)
{
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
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

// --- Merged from src/PlayerSpawnFrame.cpp ---

int __fastcall PlayerSpawnFrameView::SpawnShotWhenFrameMatches(
    PlayerShotInitShotView *shot,
    int value,
    PlayerShotInitDescriptorView *entry)
{
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
    PlayerShtDescriptor *nativeEntry =
        reinterpret_cast<PlayerShtDescriptor *>(entry);
    if (value == nativeEntry->fireInterval)
    {
        reinterpret_cast<Player *>(this)->InitializeShot(
            nativeShot, nativeEntry);
        return 1;
    }
    return 0;
}

// --- Merged from src/PlayerSpawnShots.cpp ---

// The SHT format stores spawn callbacks as encoded function-pointer words.
// Narrow the native descriptor's void * only at the actual callback site.
typedef int (__fastcall *PlayerSpawnCallback)(
    Player *player,
    PlayerShot *shot,
    int value,
    PlayerShtDescriptor *entry);

void __fastcall Player::SpawnShots(int value, int powerLevel)
{
    // The loader's native SHT power-level descriptor array and Player's
    // native shot records are the same objects used by update/draw.
    // The loader provides a variable-count native 0x08-byte SHT power
    // table (the declared C++ wire view only projects its first record).
    PlayerShtDescriptor *entry =
        reinterpret_cast<const PlayerShtPowerLevel *>(
            reinterpret_cast<unsigned int>(&primaryShtFile->shotPowerLevels[0]) +
            static_cast<unsigned int>(powerLevel) * sizeof(primaryShtFile->shotPowerLevels[0])
        )->descriptors;
    PlayerShot *shot = shots;
    int result;

    // The scanned 0x484-byte slots are the Player's actual 128-shot array;
    // do not give the shot producer an unrelated capacity constant.
    for (int i = 0; i < static_cast<int>(sizeof(shots) / sizeof(shots[0]));
         i = static_cast<int>(static_cast<unsigned int>(i) + 1u),
         shot = reinterpret_cast<PlayerShot *>(
             reinterpret_cast<unsigned int>(shot) + sizeof(*shot)))
    {
        if (shot->state != 0)
            continue;

processEntry:
        if (entry->spawnCallback != 0)
            result = reinterpret_cast<PlayerSpawnCallback>(entry->spawnCallback)(this, shot, value, entry);
        else
            result = reinterpret_cast<PlayerSpawnFrameView *>(this)
                ->SpawnShotWhenFrameMatches(
                    reinterpret_cast<PlayerShotInitShotView *>(shot), value,
                    reinterpret_cast<PlayerShotInitDescriptorView *>(entry));

        if (result == 1)
        {
            shot->vm.flagsWord |= 0x2000u;
            shot->state = 1;
            shot->descriptor = entry;
            shot->updateCallback = reinterpret_cast<PlayerShotUpdateCallback>(entry->updateCallback);
            shot->drawCallback = reinterpret_cast<PlayerShotDrawCallback>(entry->drawCallback);
            shot->collisionCallback = entry->collisionCallback;
        }

        // Each file-backed SHT spawn descriptor is a genuine 0x38-byte
        // record; advance the live pointer with original i386 DWORD wrap.
        entry = reinterpret_cast<PlayerShtDescriptor *>(
            reinterpret_cast<unsigned int>(entry) + sizeof(*entry));
        if (entry->fireInterval < 0)
            return;
        if (result == 0)
            goto processEntry;
    }
}
