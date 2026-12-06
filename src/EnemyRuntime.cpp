#include "EnemyManager.hpp"
#include "AsciiManager.hpp"
#include <stddef.h>
#include "EnemyChildEclBlocks.hpp"
#include "PlayerEnemyTrackingNative.hpp"
#include "ZunMemory.hpp"
#include "FileSystem.hpp"
#include "GameErrorContext.hpp"
#include "EnemyEclRawFileView.hpp"
#include "EnemyEclExInstructions.hpp"
#include "SoundPlayer.hpp"
#include "BulletManager.hpp"
#include "AnmManager.hpp"
#include "RngRuntimeLeaves.hpp"
#include "EffectManager.hpp"
#include "EnemyAttachedEffectStateView.hpp"
#include "ExAttackController.hpp"
#include "GameManagerRuntimeView.hpp"
#include "RuntimePolarMath.hpp"
#include "Supervisor.hpp"

// --- Merged from src/EnemyClampPosition.cpp ---

void Enemy::ClampPositionToMovementBounds()
{
    // The original +0x337E bit zero is native Enemy flag bit 16.
    if (!this->primaryFlagBits.clampPosition16)
        return;

    // Preserve the original Float3 conversion, then reference the real
    // vector whose first field is the returned float address.
    Float3 *position = reinterpret_cast<Float3 *>(
        reinterpret_cast<Float3 &>(this->position).operator float *());

    if (position->x < this->movementLowerBounds.x)
        position->x = this->movementLowerBounds.x;
    else if (position->x > this->movementUpperBounds.x)
        position->x = this->movementUpperBounds.x;

    if (position->y < this->movementLowerBounds.y)
        position->y = this->movementLowerBounds.y;
    else if (position->y > this->movementUpperBounds.y)
        position->y = this->movementUpperBounds.y;
}

// --- Merged from src/EnemyCleanupAfterDeactivation.cpp ---

// TH09 original-bound cleanup fields now point into the same native Enemy,
// manager and player allocations used by the full 3,900-byte Enemy update.
typedef char EnemyCleanupNativeSharedFields[
    (offsetof(Enemy, bossSlot) == 0x336B &&
     offsetof(Enemy, primaryFlags) == 0x337C &&
     offsetof(Enemy, lifeCallbackThresholds) == 0x33B0 &&
     offsetof(Enemy, timerCallbackThreshold) == 0x33D0 &&
     offsetof(Enemy, attachedEffectState) +
         offsetof(EnemyAttachedEffectState, count) == 0x5414 &&
     offsetof(EnemyManager, remoteSlots) == 0x2AC388 &&
     offsetof(Player, tracking) +
         offsetof(PlayerEnemyTracking, homingTarget) == 0x3037C)
         ? 1 : -1];

namespace Th09EclRunState
{
void __fastcall ReleaseAttachedEffects(Enemy *enemy);
}

void Enemy::CleanupAfterDeactivation()
{
    Enemy *enemy = this;

    if (enemy->primaryFlagBits.deathMode17 == 0)
        enemy->primaryFlagBits.active00 = 0;

    if (enemy->primaryFlagBits.boss01 != 0)
    {
        unsigned char slot = enemy->bossSlot;
        if (slot < 4)
        {
            enemy->manager->remoteSlots[slot] = 0;
            enemy->primaryFlagBits.boss01 = 0;
        }
    }

    if (enemy->attachedEffectState.count != 0)
        Th09EclRunState::ReleaseAttachedEffects(this);

    if (enemy->primaryFlagBits.boss01 != 0)
        enemy->manager->remoteSlots[enemy->bossSlot] = 0;

    enemy->lifeCallbackThresholds[0] = -1;
    enemy->lifeCallbackThresholds[1] = -1;
    enemy->lifeCallbackThresholds[2] = -1;
    enemy->lifeCallbackThresholds[3] = -1;

    int *timerThreshold = &enemy->timerCallbackThreshold;
    *timerThreshold = -1;
    EnemyCoreReleaseChildEclBlocks(this);

    Player *player =
        enemy->manager->sideState->playerLifecycle;
    if (player->tracking.homingTarget == this)
        player->tracking.homingTarget = 0;
}

// --- Merged from src/EnemyCoreReleaseChildEclBlocks.cpp ---

void __fastcall EnemyCoreReleaseChildEclBlocks(Enemy *enemyObject)
{

    for (int childIndex = 0; childIndex < 4; childIndex++)
    {
        if (enemyObject->childEclBlocks[childIndex] != 0)
        {
            g_ZunMemory.Free(enemyObject->childEclBlocks[childIndex]);
            enemyObject->childEclBlocks[childIndex] = 0;
        }
    }
}

// --- Merged from src/EnemyEclLoad.cpp ---

extern GameErrorContext g_GameErrorContext;
extern const char g_EnemyEclLoadError[] = "\x93\x47\x83\x66\x81\x5B\x83\x5E\x82\xCC\x93\xC7\x82\xDD\x8D\x9E\x82\xDD\x82\xC9\x8E\xB8\x94\x73\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81\x41\x83\x66\x81\x5B\x83\x5E\x82\xAA\x89\xF3\x82\xEA\x82\xC4\x82\xE9\x82\xA9\x8E\xB8\x82\xED\x82\xEA\x82\xC4\x82\xA2\x82\xDC\x82\xB7\r\n"; // 敵データの読み込みに失敗しました、データが壊れてるか失われています\r\n
extern const char g_EnemyEclVersionError[] = "\x93\x47\x83\x66\x81\x5B\x83\x5E\x82\xCC\x83\x6F\x81\x5B\x83\x57\x83\x87\x83\x93\x82\xAA\x88\xE1\x82\xA2\x82\xDC\x82\xB7\r\n"; // 敵データのバージョンが違います\r\n

int EclManager::Load(char *path)
{
    EnemyEclRawFile *file =
        reinterpret_cast<EnemyEclRawFile *>(
            FileSystem::OpenFile(path, 0, 0));
    this->rawFile = file;
    if (file == 0)
    {
        g_GameErrorContext.Log(g_EnemyEclLoadError);
        return -1;
    }

    if (file->version != 0x900)
    {
        g_GameErrorContext.Log(g_EnemyEclVersionError);
        return -1;
    }

    // The on-disk ECL header declares only the first offset, but retail
    // relocates a variable-length table through native 32-bit byte addresses.
    for (int i = 0;
         i < this->rawFile->subroutineCount;
         ++i)
    {
        unsigned int *offset = reinterpret_cast<unsigned int *>(
            reinterpret_cast<unsigned int>(&this->rawFile->subroutineOffsets[0]) +
            static_cast<unsigned int>(i) * sizeof(this->rawFile->subroutineOffsets[0]));
        *offset += reinterpret_cast<unsigned int>(this->rawFile);
    }

    // The secondary table begins immediately after the signed-count primary
    // table. Keep signed loop gates and live file/manager field reloads.
    EnemyEclRawFile *raw = this->rawFile;
    this->subroutineTable = reinterpret_cast<EclInstruction **>(
        reinterpret_cast<unsigned int>(
            &raw->subroutineOffsets[0]) +
            static_cast<unsigned int>(raw->subroutineCount) *
            sizeof(raw->subroutineOffsets[0]));

    for (int i = 0;
         i < this->rawFile->secondaryTableCount;
         ++i)
    {
        unsigned int *offset =
            reinterpret_cast<unsigned int *>(
                reinterpret_cast<unsigned int>(this->subroutineTable) +
                static_cast<unsigned int>(i) * sizeof(unsigned int));
        *offset += reinterpret_cast<unsigned int>(this->rawFile);
    }

    return 0;
}

// --- Merged from src/EnemyEclManagerReleaseRawFile.cpp ---

extern ZunMemory g_ZunMemory;

void EnemyEclManagerReleaseView::ReleaseRawFile()
{
    if (rawFile != 0)
        g_ZunMemory.Free(rawFile);
    rawFile = 0;
}

// --- Merged from src/EnemyEclOpcode1.cpp ---

void __fastcall EnemyEclExInstruction1(
    Enemy *enemy, EnemyEclExInstructionView *instruction)
{
    enemy->manager->sideState->flagBits.bit0 =
            instruction->value10;

    enemy->manager->opposingSideState->flagBits.bit0 =
            instruction->value10;

    if (instruction->value10 != 0)
        g_SoundPlayer.PlaySoundByIdx(SOUND_TIME_STOP, 0);
}

// --- Merged from src/EnemyEclOpcode2.cpp ---

typedef char EnemyEclOpcode2NativeContextAndSideAt3C[
    (offsetof(Enemy, activeContext) == 0x2CE0 &&
     offsetof(EclContext, floatVariables3C) == 0x3C &&
     offsetof(EnemyManager, sideState) == 0x320 &&
     offsetof(EnemyManager, opposingSideState) == 0x324 &&
     offsetof(GameManagerSide, etama) == 0x08) ? 1 : -1];

struct BulletTransformResetView
{
    void ResetTransformRuntime();
};

extern RngRuntimeView g_ReplayRng;

void __fastcall EnemyEclExInstruction2(
    Enemy *enemy, EnemyEclExInstructionView *)
{
    GameManagerSide *side = enemy->manager->sideState;

    Bullet *bullet = side->etama->primaryBullets;
    int remaining = 536;
    do
    {
        if (bullet->state != 0 && bullet->state != 6)
        {
            if (bullet->sprites.bulletVm.spriteSize.y <= 16.0f)
            {
                bullet->controller->bulletAnm->SetSprite(
                    &bullet->sprites.bulletVm,
                    bullet->sprites.unknownD44 + 15);
            }

            bullet->speed = 0.0f;
            *reinterpret_cast<int *>(&bullet->unknownD74[0]) = 0;
            *reinterpret_cast<int *>(&bullet->unknownD74[4]) = 0;
            bullet->angle =
                g_ReplayRng.GetRandomF32SignedInRange(3.1415927f);
            *reinterpret_cast<int *>(&bullet->unknownD80[0]) = 0;
            *reinterpret_cast<int *>(&bullet->unknownD80[4]) = 0;
            bullet->velocity.x = 0.0f;
            bullet->velocity.y = 0.0f;
            bullet->velocity.z = 0.0f;

            reinterpret_cast<BulletTransformResetView *>(bullet)
                ->ResetTransformRuntime();

            bullet->InstallWaitTransform(0, 0, 60);
            bullet->InstallVectorAccelerationTransform(
                1, 0, 60,
                enemy->activeContext->floatVariables3C[0],
                -999.0f);
        }

        ++bullet;
    }
    while (--remaining != 0);

    GameManagerSide *opposing = enemy->manager->opposingSideState;

    bullet = opposing->etama->primaryBullets;
    for (int i = 0; i < 536; ++i, ++bullet)
    {
        if (bullet->state != 0 && bullet->state != 6)
        {
            if (bullet->sprites.bulletVm.spriteSize.y <= 16.0f &&
                static_cast<int>(bullet->sprites.unknownD44) < 343)
            {
                bullet->controller->bulletAnm->SetSprite(
                    &bullet->sprites.bulletVm,
                    bullet->sprites.unknownD44 + 15);
            }

            bullet->speed = 0.0f;
            *reinterpret_cast<int *>(&bullet->unknownD74[0]) = 0;
            *reinterpret_cast<int *>(&bullet->unknownD74[4]) = 0;
            bullet->angle =
                g_ReplayRng.GetRandomF32SignedInRange(3.1415927f);
            *reinterpret_cast<int *>(&bullet->unknownD80[0]) = 0;
            *reinterpret_cast<int *>(&bullet->unknownD80[4]) = 0;
            bullet->velocity.x = 0.0f;
            bullet->velocity.y = 0.0f;
            bullet->velocity.z = 0.0f;

            reinterpret_cast<BulletTransformResetView *>(bullet)
                ->ResetTransformRuntime();

            if ((i & 1) == 0 &&
                bullet->sprites.bulletVm.spriteSize.y == 16.0f)
            {
                bullet->bulletType = 0;
                bullet->InstallSpriteTransform(0, 0, 0, 15);
                bullet->InstallWaitTransform(1, 0, 60);
                bullet->InstallVectorAccelerationTransform(
                    2, 0, 60,
                    enemy->activeContext->floatVariables3C[0],
                    -999.0f);
            }
            else
            {
                bullet->InstallWaitTransform(0, 0, 60);
                bullet->InstallVectorAccelerationTransform(
                    1, 0, 60,
                    enemy->activeContext->floatVariables3C[0],
                    -999.0f);
            }
        }
    }

    g_SoundPlayer.PlaySoundByIdx(SOUND_TIME_STOP, 0);
}

// --- Merged from src/EnemyEclStateEffects.cpp ---

namespace Th09EclRunState
{

// Release operates on the same concrete Enemy allocation as Enemy update.
// The effect's +0xC6 byte is the native two-byte field's first lane.
typedef char EnemyReleaseAttachedEffectsNativeLayout[
    (offsetof(Enemy, attachedEffectState) == 0x53B4 &&
     offsetof(EnemyAttachedEffectState, count) == 0x60 &&
     offsetof(Effect, unknown0C6) == 0xC6) ? 1 : -1];

void __fastcall ReleaseAttachedEffects(Enemy *enemy)
{
    for (int i = 0; i < enemy->attachedEffectState.count; ++i)
    {
        Effect *effect = enemy->attachedEffectState.effects[i];
        if (effect != 0)
        {
            effect->unknown0C6[0] = 1;
            enemy->attachedEffectState.effects[i] = 0;
        }
    }

    enemy->attachedEffectState.count = 0;
}

}

// --- Merged from src/EnemyExAttackLeaves.cpp ---

typedef char EnemyExAttackNativePositionAt2D74[
    (offsetof(Enemy, position) == 0x2D74 &&
     offsetof(Enemy, manager) == 0x00 &&
     sizeof(((Enemy *)0)->position) == sizeof(Float3)) ? 1 : -1];


#define DEFINE_EXATTACK_WRAPPER(name, typeValue) \
void __fastcall name(Enemy *enemy, EnemyEclExInstructionView *) \
{ \
    g_GameManager.exAttackController->Spawn( \
        typeValue, reinterpret_cast<const Float3 *>(&enemy->position), \
        1 - enemy->manager->sideIndex, 0); \
}

DEFINE_EXATTACK_WRAPPER(EnemyEclExInstruction0, 1)
DEFINE_EXATTACK_WRAPPER(EnemyEclExInstruction3, 7)
DEFINE_EXATTACK_WRAPPER(EnemyEclExInstruction5, 8)
DEFINE_EXATTACK_WRAPPER(EnemyEclExInstruction4, 9)
DEFINE_EXATTACK_WRAPPER(EnemyEclExInstruction10, 0x17)
DEFINE_EXATTACK_WRAPPER(EnemyEclExInstruction11, 0x18)

// The reviewed twelve-callable prefix; no following zero/padding is invented.
EnemyEclExInstruction g_EnemyEclExInstructions[12] =
{
    EnemyEclExInstruction0,
    EnemyEclExInstruction1,
    EnemyEclExInstruction2,
    EnemyEclExInstruction3,
    EnemyEclExInstruction4,
    EnemyEclExInstruction5,
    EnemyEclExInstruction6,
    EnemyEclExInstruction7,
    EnemyEclExInstruction8,
    EnemyEclExInstruction9,
    EnemyEclExInstruction10,
    EnemyEclExInstruction11
};

// --- Merged from src/EnemyExAttackMoreLeaves.cpp ---

typedef char EnemyExAttackMoreNativeContextFields[
    (offsetof(Enemy, activeContext) == 0x2CE0 &&
     offsetof(EclContext, floatVariables3C) == 0x3C &&
     offsetof(EclContext, floatVariables6C) == 0x6C &&
     offsetof(Enemy, position) == 0x2D74 &&
     offsetof(Enemy, manager) == 0x00) ? 1 : -1];


void __fastcall EnemyEclExInstruction6(
    Enemy *enemy, EnemyEclExInstructionView *)
{

    Float3 position;
    position.x = enemy->activeContext->floatVariables6C[0];
    position.y = enemy->activeContext->floatVariables6C[1];
    position.z = 0.0f;
    g_GameManager.exAttackController->Spawn(
        10, &position,
        1 - enemy->manager->sideIndex, 0);
}

void __fastcall EnemyEclExInstruction7(
    Enemy *enemy, EnemyEclExInstructionView *)
{

    Float3 position;
    position.x = enemy->activeContext->floatVariables6C[0];
    position.y = enemy->activeContext->floatVariables6C[1];
    position.z = enemy->activeContext->floatVariables3C[0];
    g_GameManager.exAttackController->Spawn(
        11, &position,
        1 - enemy->manager->sideIndex, 0);
}

void __fastcall EnemyEclExInstruction8(
    Enemy *enemy, EnemyEclExInstructionView *)
{

    Float3 position;
    position.x = enemy->activeContext->floatVariables6C[0];
    position.y = enemy->activeContext->floatVariables6C[1];
    position.z = enemy->activeContext->floatVariables3C[0];
    g_GameManager.exAttackController->Spawn(
        12, &position,
        1 - enemy->manager->sideIndex, 0);
}

void __fastcall EnemyEclExInstruction9(
    Enemy *enemy, EnemyEclExInstructionView *)
{

    Float3 parameter;

    SetPolar2D(reinterpret_cast<Float2 *>(&(parameter)), 1.5707964f, 64.0f);
    parameter += reinterpret_cast<const Float3 &>(enemy->position);
    parameter.z = 1.5707964f;
    g_GameManager.exAttackController->Spawn(
        22, reinterpret_cast<const Float3 *>(&enemy->position), 1 - enemy->manager->sideIndex,
        reinterpret_cast<int>(&parameter));

    SetPolar2D(reinterpret_cast<Float2 *>(&(parameter)), 1.2566371f, 64.0f);
    parameter += reinterpret_cast<const Float3 &>(enemy->position);
    parameter.z = 1.2566371f;
    g_GameManager.exAttackController->Spawn(
        22, reinterpret_cast<const Float3 *>(&enemy->position), 1 - enemy->manager->sideIndex,
        reinterpret_cast<int>(&parameter));

    SetPolar2D(reinterpret_cast<Float2 *>(&(parameter)), 1.8849556f, 64.0f);
    parameter += reinterpret_cast<const Float3 &>(enemy->position);
    parameter.z = 1.8849556f;
    g_GameManager.exAttackController->Spawn(
        22, reinterpret_cast<const Float3 *>(&enemy->position), 1 - enemy->manager->sideIndex,
        reinterpret_cast<int>(&parameter));
}

// --- Merged from src/EnemyIntegrateMotion.cpp ---

void Enemy::IntegrateMotion()
{
    // Float3's exact original operator- takes typed vector operands; both
    // source buffers and the destination now belong to the real Enemy.

    reinterpret_cast<Float3 &>(this->displacement) =
        reinterpret_cast<const Float3 &>(this->position) -
        reinterpret_cast<const Float3 &>(this->previousPosition);
    this->previousPosition = this->position;

    if (this->secondaryFlagBits.movement.interactionTriggered12 != 0)
    {
        this->position.x +=
            g_Supervisor.framerateMultiplier *
            this->alternateVelocity.x;
        this->position.y +=
            g_Supervisor.framerateMultiplier *
            this->alternateVelocity.y;
    }
    else
    {
        if (this->primaryFlagBits.mirrorMovementX15 == 0)
            this->position.x +=
                g_Supervisor.framerateMultiplier *
                this->velocity.x;
        else
            this->position.x -=
                g_Supervisor.framerateMultiplier *
                this->velocity.x;
        this->position.y +=
            g_Supervisor.framerateMultiplier * this->velocity.y;
    }
}

// --- Merged from src/EnemySmallLeaves.cpp ---

int EclManager::GetSubroutineCount()
{
    return rawFile->subroutineCount;
}

// The decoded ECL file owns a real, contiguous table of subroutine pointers.
// VC7.1 scales the signed native index by the pointer stride directly.
void *EclManager::GetSubroutine(int index)
{
    return rawFile->resolvedSubroutines[index];
}

void Enemy::ResetBulletRankInfluence()
{
    bulletRankSpeedLow = -0.5f;
    bulletRankSpeedHigh = 0.5f;
    bulletRankCount1Low = 0;
    bulletRankCount1High = 0;
    bulletRankCount2Low = 0;
    bulletRankCount2High = 0;
}
