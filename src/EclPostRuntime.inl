#pragma once

#include "RuntimePolarMath.hpp"

#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "EclOpcodes.hpp"
#include "EclRunControl.inl"
#include "EnemyManager.hpp"
#include "ExAttackType8GameManagerView.hpp"
#include "Supervisor.hpp"
#include "SoundPlayer.hpp"

#include <stddef.h>

// Lexical fragment of the EclManager VC7.1 translation unit. TH09 sole
// callsites prove the two post-ECL owners at 0x00408180 and 0x00408560 use
// compiler-private ESI/EDI Enemy transport rather than ordinary member ABI.
// Their natural file-static source is canonical exact only in this TU; the
// adjacent-game member spelling is retained as historical corroboration only.

struct EnemyEclPlayerView;
typedef void (__fastcall *EnemySpecialInteractionCallback)(
    EnemyEclPlayerView *player,
    EnemyView *enemy);

#include "PlayerPositionCallbackView.hpp"

struct EnemyEclPlayerView
{
    unsigned char unknown00000[0x364];
    int interactionState364;
    unsigned char unknown00368[0x30408 - 0x00368];
    EnemySpecialInteractionCallback interactionCallback30408;
};
typedef char EnemyEclPlayerStateAt364[
    (offsetof(EnemyEclPlayerView, interactionState364) == 0x364) ? 1 : -1];
typedef char EnemyEclPlayerCallbackAt30408[
    (offsetof(EnemyEclPlayerView, interactionCallback30408) == 0x30408)
        ? 1
        : -1];

// Enemy OnUpdate and the two exact post-ECL callbacks walk the same
// native 0x5430-byte Enemy allocation. Keep one field layout; Float3
// arithmetic below bridges the established POD coordinate fields.
typedef EnemyView EnemyPostEclRuntimeView;

typedef char EnemyPostEclPrimaryVmAt0008[
    (offsetof(EnemyPostEclRuntimeView, primaryAnmVm) == 0x0008)
        ? 1
        : -1];
typedef char EnemyPostEclPositionAt2D74[
    (offsetof(EnemyPostEclRuntimeView, position) == 0x2D74) ? 1 : -1];
typedef char EnemyPostEclVelocityAt2D8C[
    (offsetof(EnemyPostEclRuntimeView, velocity) == 0x2D8C) ? 1 : -1];
typedef char EnemyPostEclMovementTimerAt2E28[
    (offsetof(EnemyPostEclRuntimeView, movementTimer) == 0x2E28)
        ? 1
        : -1];
typedef char EnemyPostEclLifeAt2E48[
    (offsetof(EnemyPostEclRuntimeView, life) == 0x2E48) ? 1 : -1];
typedef char EnemyPostEclPendingShotAt3088[
    (offsetof(EnemyPostEclRuntimeView, pendingShotInstruction) == 0x3088)
        ? 1
        : -1];
typedef char EnemyPostEclFlagsAt337C[
    (offsetof(EnemyPostEclRuntimeView, primaryFlags) == 0x337C)
        ? 1
        : -1];
typedef char EnemyPostEclDirectionAt3386[
    (offsetof(EnemyPostEclRuntimeView, anmDirection) == 0x3386)
        ? 1
        : -1];
typedef char EnemyPostEclMoveLeftAt3390[
    (offsetof(EnemyPostEclRuntimeView, moveLeftAnm) == 0x3390)
        ? 1
        : -1];

enum EnemyPostEclFlag
{
    ENEMY_MOVEMENT_POLAR = 0x00000200,
    ENEMY_MOVEMENT_INTERPOLATED = 0x00000400,
    ENEMY_MOVEMENT_ORBIT = 0x00000600,
    ENEMY_MOVEMENT_MODE_MASK = 0x00000600,
    ENEMY_MOVEMENT_EASING_SHIFT = 11,
    ENEMY_MIRROR_MOVEMENT_X = 0x00008000,
    ENEMY_ALTERNATE_ANM_BANK = 0x80000000,
    ENEMY_INTERACTION_KIND_MASK = 0x000001C0,
    ENEMY_INTERACTION_KIND_SHIFT = 6,
    ENEMY_INTERACTION_TRIGGERED = 0x00001000
};

static __forceinline EnemyPostEclRuntimeView *PostEclView(EnemyView *enemy)
{
    return enemy;
}

static __forceinline EnemyEclPlayerView *PostEclPlayer(
    EnemyPostEclRuntimeView *enemy)
{
    return reinterpret_cast<EnemyEclPlayerView *>(
        enemy->manager->sideState->playerLifecycle);
}

enum EnemyPostEclMovementMode
{
    ENEMY_MOVEMENT_MODE_NONE = 0,
    ENEMY_MOVEMENT_MODE_POLAR_VELOCITY = 1,
    ENEMY_MOVEMENT_MODE_INTERPOLATED = 2,
    ENEMY_MOVEMENT_MODE_ORBIT = 3,
};

enum EnemyPostEclMovementEasing
{
    ENEMY_EASING_LINEAR = 0,
    ENEMY_EASING_IN_QUAD = 1,
    ENEMY_EASING_IN_CUBIC = 2,
    ENEMY_EASING_IN_QUART = 3,
    ENEMY_EASING_OUT_QUAD = 4,
    ENEMY_EASING_OUT_CUBIC = 5,
    ENEMY_EASING_OUT_QUART = 6,
};

enum EnemyHorizontalFacing
{
    ENEMY_FACING_IDLE = 0,
    ENEMY_FACING_LEFT = 1,
    ENEMY_FACING_RIGHT = 2,
};

static void EnemyPostEclUpdateMovement(EnemyView *thisEnemy)
{
    EnemyPostEclRuntimeView *enemy = PostEclView(thisEnemy);

    switch (enemy->primaryFlagBits.movementMode09_10)
    {
    case ENEMY_MOVEMENT_MODE_ORBIT:
    {
        float polarVelocity[3];

        enemy->orbitAngle = Th09EclRunControl::AddNormalizeAngle(
            enemy->orbitAngle,
            g_Supervisor.framerateMultiplier *
                enemy->orbitAngularVelocity);
        enemy->orbitRadius =
            g_GameManager.speed * enemy->radialVelocity *
                g_Supervisor.framerateMultiplier +
            enemy->orbitRadius;
        SetPolar2D(reinterpret_cast<Float2 *>(reinterpret_cast<Float3 *>(polarVelocity)),
            enemy->orbitAngle, enemy->orbitRadius);
        enemy->velocity.x =
            polarVelocity[0] + enemy->movementOrigin.x -
            enemy->position.x;
        enemy->velocity.y =
            polarVelocity[1] + enemy->movementOrigin.y -
            enemy->position.y;
        enemy->movementAngle = Th09EclRunControl::VectorAngle(
            enemy->velocity.y, enemy->velocity.x);
        if (enemy->movementDuration > 0)
        {
            enemy->movementTimer -= g_GameManager.speed;
            if (enemy->movementTimer <= 0)
                enemy->primaryFlagBits.movementMode09_10 = ENEMY_MOVEMENT_MODE_NONE;
        }
        break;
    }

    case ENEMY_MOVEMENT_MODE_POLAR_VELOCITY:
        enemy->movementAngle = Th09EclRunControl::AddNormalizeAngle(
            enemy->movementAngle,
            g_Supervisor.framerateMultiplier * enemy->angularVelocity);
        enemy->speed =
            g_Supervisor.framerateMultiplier * enemy->acceleration +
            enemy->speed;
        SetPolar2D(reinterpret_cast<Float2 *>(&(reinterpret_cast<Float3 &>(enemy->velocity))),
            enemy->movementAngle, enemy->speed);
        // Preserve the original Float3::operator float* conversion, then
        // write the z member of that real three-float native vector. The
        // returned first-float pointer does not own an independent float[3].
        reinterpret_cast<Float3 *>(
            reinterpret_cast<Float3 &>(enemy->velocity).operator float *())->z = 0.0f;
        if (enemy->movementDuration > 0)
        {
            enemy->movementTimer--;
            if (enemy->movementTimer <= 0)
                enemy->primaryFlagBits.movementMode09_10 = ENEMY_MOVEMENT_MODE_NONE;
        }
        break;

    case ENEMY_MOVEMENT_MODE_INTERPOLATED:
    {
        float progress;

        enemy->movementTimer--;
        progress = 1.0f -
            static_cast<float>(enemy->movementTimer) /
                enemy->movementDuration;
        if (progress < 0.0f)
            progress = 0.0f;

        unsigned int movementFlags = enemy->primaryFlags;
        switch (enemy->primaryFlagBits.movementEasing11_13)
        {
        case ENEMY_EASING_IN_QUAD:
            progress *= progress;
            break;
        case ENEMY_EASING_IN_CUBIC:
            progress = progress * progress * progress;
            break;
        case ENEMY_EASING_IN_QUART:
            progress = progress * progress * progress * progress;
            break;
        case ENEMY_EASING_OUT_QUAD:
            progress = 1.0f - progress;
            progress *= progress;
            progress = 1.0f - progress;
            break;
        case ENEMY_EASING_OUT_CUBIC:
            progress = 1.0f - progress;
            progress = progress * progress * progress;
            progress = 1.0f - progress;
            break;
        case ENEMY_EASING_OUT_QUART:
            progress = 1.0f - progress;
            progress = progress * progress * progress * progress;
            progress = 1.0f - progress;
            break;
        default:
            break;
        }

        reinterpret_cast<Float3 &>(enemy->velocity) =
            reinterpret_cast<const Float3 &>(enemy->movementOrigin) +
            reinterpret_cast<const Float3 &>(enemy->movementDelta) * progress -
            reinterpret_cast<const Float3 &>(enemy->position);
        if ((movementFlags & ENEMY_MIRROR_MOVEMENT_X) != 0)
            enemy->velocity.x = -enemy->velocity.x;
        enemy->movementAngle = Th09EclRunControl::VectorAngle(
            enemy->velocity.y, enemy->velocity.x);
        if (enemy->movementTimer <= 0)
        {
            movementFlags &= ~ENEMY_MOVEMENT_MODE_MASK;
            enemy->primaryFlags = movementFlags;
            reinterpret_cast<Float3 &>(enemy->position) =
                reinterpret_cast<const Float3 &>(enemy->movementOrigin) +
                reinterpret_cast<const Float3 &>(enemy->movementDelta);
            reinterpret_cast<Float3 &>(enemy->velocity) = Float3(0.0f, 0.0f, 0.0f);
        }
        break;
    }

    default:
        break;
    }

    if ((enemy->secondaryFlags & ENEMY_INTERACTION_KIND_MASK) != 0)
    {
        if ((enemy->secondaryFlags & ENEMY_INTERACTION_TRIGGERED) == 0)
        {
            EnemyEclPlayerView *player = PostEclPlayer(enemy);
            if (player->interactionState364 != 0 &&
                reinterpret_cast<PlayerPositionCallbackView *>(player)
                    ->InvokePositionCallback(
                        reinterpret_cast<PlayerPositionView *>(&enemy->position)))
            {
                enemy->secondaryFlags |= ENEMY_INTERACTION_TRIGGERED;
                enemy->manager->enemyAnm->SetAndExecuteScriptIdx(
                    &thisEnemy->primaryAnmVm,
                    ((enemy->secondaryFlags >>
                      ENEMY_INTERACTION_KIND_SHIFT) & 7) + 22);
                thisEnemy->moveLeftAnm = -1;
                g_SoundPlayer.PlaySoundByIdx(
                    SOUND_SPIRIT_ACTIVATE, enemy->manager->sideIndex != 0 ? 500 : -500);
            }
        }

        if ((enemy->secondaryFlags & ENEMY_INTERACTION_TRIGGERED) != 0)
        {
            EnemyEclPlayerView *player = PostEclPlayer(enemy);
            player->interactionCallback30408(player, thisEnemy);
        }
    }
}

static void EnemyPostEclUpdateShotAndAnm(EnemyView *thisEnemy)
{
    EnemyPostEclRuntimeView *enemy = PostEclView(thisEnemy);
    int direction;
    float horizontalVelocity;
    AnmLoaded *anm;

    if (enemy->life <= 0)
        return;

    if (enemy->shootIntervalFrames > 0)
    {
        enemy->shootIntervalTimer++;
        if (enemy->shootIntervalTimer >=
            enemy->shootIntervalFrames)
        {
            Th09EclRunBullet::DispatchShotInstruction(
                thisEnemy,
                reinterpret_cast<Th09EclRawInstructionHeaderView *>(
                    enemy->pendingShotInstruction));
            enemy->shootIntervalTimer = 0;
        }
    }

    if (thisEnemy->moveLeftAnm < 0)
        return;

    direction = 0;
    horizontalVelocity = enemy->velocity.x;
    if (enemy->primaryFlagBits.mirrorMovementX15 != 0)
        horizontalVelocity = -horizontalVelocity;
    if (horizontalVelocity < -0.01f)
        direction = 1;
    else if (horizontalVelocity > 0.01f)
        direction = 2;

    if (static_cast<unsigned char>(enemy->anmDirection) == direction)
        return;

    anm = enemy->primaryFlagBits.alternateAnmBank31 != 0
        ? enemy->manager->opposingEnemyAnm
        : enemy->manager->enemyAnm;

    switch (direction)
    {
    case ENEMY_FACING_IDLE:
        if (static_cast<unsigned char>(enemy->anmDirection) == 0xFF)
        {
            anm->SetAndExecuteScriptIdx(
                &thisEnemy->primaryAnmVm, thisEnemy->idleInitialAnm);
        }
        else if (enemy->anmDirection == ENEMY_FACING_LEFT)
        {
            anm->SetAndExecuteScriptIdx(
                &thisEnemy->primaryAnmVm, thisEnemy->idleFromLeftAnm);
        }
        else
        {
            anm->SetAndExecuteScriptIdx(
                &thisEnemy->primaryAnmVm, thisEnemy->idleFromRightAnm);
        }
        break;

    case ENEMY_FACING_LEFT:
        anm->SetAndExecuteScriptIdx(
            &thisEnemy->primaryAnmVm, thisEnemy->moveLeftAnm);
        break;

    case ENEMY_FACING_RIGHT:
        anm->SetAndExecuteScriptIdx(
            &thisEnemy->primaryAnmVm, thisEnemy->moveRightAnm);
        break;

    default:
        break;
    }

    enemy->anmDirection = static_cast<unsigned char>(direction);
}

namespace Th09EclRunBullet
{

struct ShotInstructionArgs
{
    short bulletType00;
    short color02;
    int count104;
    int count208;
    float speed10C;
    float speed210;
    float angle;
    float angleStep18;
    unsigned int transformFlags1C;
};

static void DispatchShotInstruction(
    EnemyView *enemy,
    Th09EclRawInstructionHeaderView *instruction)
{
    EnemyBulletView *view = View(enemy);
    // The shot packet occupies the original variable-length ECL tail.
    ShotInstructionArgs *args =
        reinterpret_cast<ShotInstructionArgs *>(instruction->arguments);
    BulletSpawnDescriptor *descriptor = &view->bulletDescriptor;

    // The native Enemy fields are POD XYZ storage; the exact bullet math
    // still uses the real Float3 addition contract on those same bytes.
    descriptor->position =
        reinterpret_cast<const Float3 &>(view->worldPosition) +
        reinterpret_cast<const Float3 &>(view->shootOffset);
    int bulletType = args->bulletType00;
    descriptor->bulletType = static_cast<short>(
        (instruction->parameterMask & 1)
            ? Th09EclRunControl::ResolveInt(enemy, bulletType)
            : bulletType);
    descriptor->aimMode =
        instruction->opcode - TH09_ECL_OPCODE_SHOOT_FAN_AIMED;
    descriptor->count1 = static_cast<short>(
        (instruction->parameterMask & 4)
            ? Th09EclRunControl::ResolveInt(enemy, args->count104)
            : args->count104);
    descriptor->count2 = static_cast<short>(
        (instruction->parameterMask & 8)
            ? Th09EclRunControl::ResolveInt(enemy, args->count208)
            : args->count208);
    descriptor->angle = (instruction->parameterMask & 0x40)
                            ? enemy->ResolveFloat(args->angle)
                            : args->angle;
    descriptor->speed1 = (instruction->parameterMask & 0x10)
                             ? enemy->ResolveFloat(args->speed10C)
                             : args->speed10C;
    descriptor->angleStep = (instruction->parameterMask & 0x80)
                                ? enemy->ResolveFloat(args->angleStep18)
                                : args->angleStep18;
    descriptor->speed2 = (instruction->parameterMask & 0x20)
                             ? enemy->ResolveFloat(args->speed210)
                             : args->speed210;
    descriptor->unknown1FA = 0;
    descriptor->transformFlags = args->transformFlags1C;
    int color = args->color02;
    descriptor->color = static_cast<short>(
        (instruction->parameterMask & 2)
            ? Th09EclRunControl::ResolveInt(enemy, color)
            : color);
    Controller(enemy)->SpawnBulletPatternSecondary(descriptor);
}

} // namespace Th09EclRunBullet
