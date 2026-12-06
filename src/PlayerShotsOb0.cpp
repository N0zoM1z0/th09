#include "PlayerLifecycleView.hpp"
#include "PlayerShotInitializeView.hpp"
#include "AnmManager.hpp"
#include "SoundPlayer.hpp"
#include <math.h>
#include "PlayerEnemyTrackingNative.hpp"
#include "PlayerForwardAngleView.hpp"
#include "ZunTimer.hpp"

// --- Merged from src/PlayerCollisionRotate.cpp ---

// The TH09 executable calls the compiler-provided single-precision math
// helpers at 0x401070 and 0x401060. Keep their real C/fastcall signatures
// visible here; including math.h would allow VC7.1 /Oi to inline FSIN/FCOS.
extern "C" float __fastcall sinf(float angle);
extern "C" float __fastcall cosf(float angle);

// Original callers pass output in ECX, input in EDX and angle on the stack.
void __fastcall RotatePlayerCollisionVector(
    PlayerPosition *outVector,
    PlayerPosition *point,
    float angle)
{
    float sinOut = sinf(angle);
    float cosOut = cosf(angle);
    PlayerPosition &nativePoint = *point;

    outVector->x = cosOut * nativePoint.x - sinOut * nativePoint.y;
    float rotatedY = cosOut * nativePoint.y;
    outVector->y = rotatedY + sinOut * nativePoint.x;
}

// --- Merged from src/PlayerHeaderConstructor.cpp ---

// The original 0x41EE00 constructor calls ZunTimer::ZunTimer on the three
// constructed timer members at +0x00, +0x5C, and +0x68. An ordinary empty
// out-of-line VC7.1 special member naturally emits that 28-byte sequence.
// The target cannot reveal whether retail C++ authored this body explicitly
// or received the identical body from implicit special-member generation.
PlayerHeaderState::PlayerHeaderState()
{
}

// --- Merged from src/PlayerInitializeShot.cpp ---

void __fastcall Player::InitializeShot(
    PlayerShot *shot,
    PlayerShtDescriptor *entry)
{
    Player &nativePlayer = *this;
    PlayerShot &nativeShot = *shot;
    PlayerShtDescriptor &nativeEntry = *entry;
    if (nativeEntry.sourceOptionIndex == 0)
        nativeShot.position = nativePlayer.position;
    else
        reinterpret_cast<Float3 &>(nativeShot.position) =
            nativePlayer.optionStates[nativeEntry.sourceOptionIndex - 1].position;

    // The original conversion is retained; its result points at the x
    // member of the genuine shot Float3, not a stand-alone float array.
    Float3 *position = reinterpret_cast<Float3 *>(
        reinterpret_cast<Float3 &>(nativeShot.position).operator float *());
    position->x += nativeEntry.positionOffsetX;
    float &positionY = position->y;
    positionY += nativeEntry.positionOffsetY;
    position->z = 0.495f;

    nativeShot.hitbox.x = nativeEntry.hitboxX;
    nativeShot.hitbox.y = nativeEntry.hitboxY;
    nativeShot.hitbox.z = 1.0f;

    nativeShot.angle = nativeEntry.angle;
    nativeShot.speed = nativeEntry.speed;
    nativeShot.velocity.x = cosf(nativeEntry.angle) * nativeEntry.speed;
    nativeShot.velocity.y = sinf(nativeEntry.angle) * nativeEntry.speed;

    nativeShot.timer = 0;
    nativeShot.mode = 0;
    nativeShot.shotType = nativeEntry.shotType;
    nativeShot.damage = nativeEntry.damage;
    nativeShot.animationIndex = nativeEntry.animationIndex;

    if (nativeEntry.soundIndex >= 0)
        g_SoundPlayer.PlaySoundPositionedByIdx(
            nativeEntry.soundIndex, nativePlayer.position.x);

    nativePlayer.header.anmFile->SetAndExecuteScriptIdx(
        reinterpret_cast<AnmVm *>(shot), nativeEntry.animationIndex + 5);
    nativeShot.tintFlag = 0;
}

// --- Merged from src/PlayerOwnerStateConstructor.cpp ---

// The complete native 0x44-byte Player owner state has constructed timers
// at +0x14 and +0x20. VC7.1 naturally generates two real ZunTimer calls.
// Whether the original game authored an explicit empty body or the compiler
// generated the same body implicitly cannot be determined from original PE.
PlayerOwnerState::PlayerOwnerState()
{
}

// --- Merged from src/PlayerShotSpawnCallback7.cpp ---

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

// --- Merged from src/PlayerShotUpdateCallback1.cpp ---

namespace Th09EclRunControl
{
float __stdcall VectorAngle(float y, float x);
}


int __fastcall PlayerShotUpdateCallbackType1(
    Player *player,
    PlayerShot *shot)
{
    float xDelta;
    float yDelta;
    float magnitude;

    if (shot->state == 1 &&
        static_cast<int>(shot->timer) >= 40 &&
        shot->timer.HasTicked())
    {
        const PlayerEnemyTracking &tracking = player->tracking;
        if (tracking.trackedX > -900.0f)
        {
            // Preserve the independently original-bound operator float*()
            // call, but access the actual PlayerPosition x/y subobject
            // rather than indexing past a pointer to its first float member.
            float *positionBytes = shot->position.operator float *();
            const PlayerPosition &position =
                *reinterpret_cast<const PlayerPosition *>(positionBytes);
            xDelta = tracking.trackedX - position.x;
            yDelta = tracking.trackedY - position.y;

            magnitude =
                sqrtf(xDelta * xDelta + yDelta * yDelta) /
                (shot->speed * 0.25f);
            if (magnitude < 1.0f)
                magnitude = 1.0f;

            xDelta = xDelta / magnitude + shot->velocity.x;
            yDelta = yDelta / magnitude + shot->velocity.y;
            magnitude = sqrtf(xDelta * xDelta + yDelta * yDelta);

            shot->speed = magnitude > 10.0f ? 10.0f : magnitude;
            if (shot->speed < 1.0f)
                shot->speed = 1.0f;

            shot->velocity.x =
                xDelta * shot->speed / magnitude;
            shot->velocity.y =
                yDelta * shot->speed / magnitude;
        }
        else if (shot->speed < 10.0f)
        {
            shot->speed += 0.33333334f;
            xDelta = shot->velocity.x;
            yDelta = shot->velocity.y;
            magnitude = sqrtf(xDelta * xDelta + yDelta * yDelta);
            shot->velocity.x =
                xDelta * shot->speed / magnitude;
            shot->velocity.y =
                yDelta * shot->speed / magnitude;
        }
    }

    shot->angle =
        Th09EclRunControl::VectorAngle(
            shot->velocity.y, shot->velocity.x);
    return 0;
}

// --- Merged from src/PlayerShotUpdateCallback3.cpp ---

float AddNormalizeAngle(float angle, float delta);

namespace Th09EclRunControl
{
float __stdcall VectorAngle(float y, float x);
}


int __fastcall PlayerShotUpdateCallbackType3(
    Player *player,
    PlayerShot *shot)
{
    if (shot->state == 1 && static_cast<int>(shot->timer) == 30)
    {
        float angle;

        const PlayerEnemyTracking &tracking = player->tracking;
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

// --- Merged from src/PlayerShotUpdateCallbacks67.cpp ---

float AddNormalizeAngle(float angle, float delta);

struct PlayerShotUpdate67PlayerView
{
};

struct PlayerShotUpdate67ShotView;
int __fastcall PlayerShotUpdateCallbackType6(
    PlayerShotUpdate67PlayerView *,
    PlayerShotUpdate67ShotView *shot)
{
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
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
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
    float angle =
        AddNormalizeAngle(nativeShot->angle, -0.07853981852531433f);
    nativeShot->angle = angle;

    float speed = nativeShot->speed * 0.96f;
    nativeShot->speed = speed;
    nativeShot->velocity.x = cosf(angle) * speed;
    nativeShot->velocity.y = sinf(angle) * speed;
    return 0;
}

// --- Merged from src/PlayerState3031CConstructor.cpp ---

// The original Player +0x3031C embedded 0x1C-byte state constructs the
// ZunTimer at offset zero (the shot pointer is at +0x0C). VC7.1 naturally
// emits the complete 12-byte original constructor for this ordinary source.
// Explicit versus implicit historic special-member authorship is unknown.
PlayerTransitionState::PlayerTransitionState()
{
}
