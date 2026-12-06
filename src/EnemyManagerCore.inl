#include "EnemyNativeTrailRenderCapacity.hpp"
#include "EnemyNativePoolCapacity.hpp"
#include "AsciiGameManagerView.hpp"
#include "PlayerDamageView.hpp"
#include "FrontFactoryConstructView.hpp"
#include "BulletSpawnDescriptorCtorView.hpp"
#include "ZunTimer.hpp"
// Lexical member of EclManager.cpp; reuses Th09EclRunState::ManagerStateView.
#include "AsciiManager.hpp"
#include "EnemyManager.hpp"
#include "EnemyChildEclBlocks.hpp"
#include "EnemyAttachedEffectStateView.hpp"
#include "BulletManager.hpp"
#include "PlayerLifecycleView.hpp"
#include "PlayerCollisionQueryCapacity.hpp"
#include "Supervisor.hpp"
#include "SoundPlayer.hpp"
#include "AnmManager.hpp"
#include "ZunMemory.hpp"
#include "PlayerEnemyTrackingNative.hpp"
#include "PlayerSharedRuntimeView.hpp"

#include <math.h>
#include <stddef.h>
#include <string.h>

// The real comparison body preserves the original Player tracking allocation.
#include "ZunTimerGreater.inl"

// These three target-exact helpers share this translation unit with
// EnemyManager::OnUpdate. The real callee bodies alter VC7.1 copy scheduling
// in the 3,900-byte caller; original C++ TU partition is not proven.
Float3 Float3::operator/(float scalar) const
{
    float inverse = 1.0f / scalar;
    return Float3(this->x * inverse, this->y * inverse, this->z * inverse);
}

void PlayerCollisionQueryStateView::AppendBoxRecord(
    const PlayerPositionView *position,
    const PlayerPositionView *size,
    int unknown)
{
    if (count >= PlayerCollisionQueryCapacity::RecordCount)
        return;

    // Retail recomputes the live count seven times, addressing the original
    // 0x30-byte records through native modulo-32 byte arithmetic. A negative
    // native count must not become a C++ out-of-bounds array subscript.

    (*reinterpret_cast<PlayerCollisionQueryRecordView *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).position00 = *position;
    (*reinterpret_cast<PlayerCollisionQueryRecordView *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).halfSize = *size;
    (*reinterpret_cast<PlayerCollisionQueryRecordView *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).halfSize.x *= 0.5f;
    (*reinterpret_cast<PlayerCollisionQueryRecordView *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).halfSize.y *= 0.5f;
    (*reinterpret_cast<PlayerCollisionQueryRecordView *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).radius = 0.0f;
    (*reinterpret_cast<PlayerCollisionQueryRecordView *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).angle = 0.0f;
    (*reinterpret_cast<PlayerCollisionQueryRecordView *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).unknown2C = unknown;
    // The final INC DWORD wraps before the next append's signed bound test.
    count = static_cast<int>(static_cast<unsigned int>(count) + 1u);
}

void EnemyView::AppendPlayerCollisionBox(
    const Float3 *position,
    const Float3 *size)
{
    Float3 scaledSize;
    scaledSize = *size / 1.5f;

    manager->sideState->playerLifecycle->collisionQuery.AppendBoxRecord(
            reinterpret_cast<const PlayerPositionView *>(position),
            reinterpret_cast<const PlayerPositionView *>(&scaledSize),
            0);
}

// EnemyManager calc callback at 0x410730. The private views below expose
// target-observed offsets. Helper names describe their roles.

enum EnemyCoreFlags
{
    ENEMY_CORE_ACTIVE = 0x00000001,
    ENEMY_CORE_BOSS = 0x00000002,
    ENEMY_CORE_COLLISION = 0x00000004,
    ENEMY_CORE_DAMAGEABLE = 0x00000008,
    ENEMY_CORE_NO_SPRITE = 0x00000010,
    ENEMY_CORE_HIDE_PRIMARY = 0x00000020,
    ENEMY_CORE_ACCEPTS_DAMAGE = 0x00000040,
    ENEMY_CORE_FORCE_DEATH = 0x00000100,
    ENEMY_CORE_PERSIST_AFTER_DEATH = 0x00100000,
    ENEMY_CORE_HAS_BEEN_IN_BOUNDS = 0x00200000,
    ENEMY_CORE_ALLOW_OFFSCREEN = 0x02000000,
    ENEMY_CORE_SKIP_MOVEMENT = 0x04000000,
    ENEMY_CORE_PAUSE_WITH_PLAYER = 0x08000000
};

typedef char EnemyCoreLoadedSpriteNativeDimensions[
    (sizeof(AnmLoadedSprite) == 0x44 &&
     offsetof(AnmLoadedSprite, heightPx) == 0x30 &&
     offsetof(AnmLoadedSprite, widthPx) == 0x34) ? 1 : -1];

// Shared maintained ANM layout at the three target-observed VM slots.
// Nominal original class identity and complete product ownership remain open.
typedef char EnemyCoreNativeVmSize[sizeof(AnmVm) == 0x2A4 ? 1 : -1];
typedef char EnemyCoreNativeVmColor1[offsetof(AnmVm, color1) == 0x1F0 ? 1 : -1];
typedef char EnemyCoreNativeVmColor2[offsetof(AnmVm, color2) == 0x1F4 ? 1 : -1];
typedef char EnemyCoreNativeVmFlags[offsetof(AnmVm, flagsWord) == 0x1F8 ? 1 : -1];
typedef char EnemyCoreNativeVmScript[offsetof(AnmVm, scriptIndex) == 0x21A ? 1 : -1];
typedef char EnemyCoreNativeVmSprite[offsetof(AnmVm, loadedSprite) == 0x224 ? 1 : -1];


typedef char EnemyCoreTrailSampleSizeIs1C[
    (sizeof(EnemyCoreTrailSampleView) == 0x1C) ? 1 : -1];

// ECL's trail writer and the exact draw owner both use a separate vertex
// array at +0x3E68. It is not an extension of the 96 history records.

typedef char EnemyCoreTrailVertexSizeIs1C[
    (sizeof(EnemyCoreTrailVertexView) == 0x1C) ? 1 : -1];

struct EnemyCoreView;


// The live +0x320 side pointer in the 3,900-byte Enemy calc callback
// addresses the same 0x38-byte GameManager side as ECL/Etama. Its +0x08
// Etama and +0x20 character value are not a separate Enemy side copy.
typedef char EnemyCoreRealGameManagerSpawnSide[
    (sizeof(AsciiGameManagerSideView) == 0x38 &&
     sizeof(EnemySideStateView) == 0x38 &&
     offsetof(AsciiGameManagerSideView, etama) == 0x08 &&
     offsetof(AsciiGameManagerSideView, characterId) == 0x20 &&
     offsetof(EnemySideStateView, etama) == 0x08 &&
     offsetof(EnemySideStateView, characterId) == 0x20 &&
     offsetof(EnemyManagerView, sideState) == 0x320) ? 1 : -1];

typedef char EnemyCoreSideStateSizeIs38[
    (sizeof(EnemyCoreSideStateView) == 0x38 &&
     offsetof(EnemyCoreSideStateView, cardAttack) == 0x14 &&
     offsetof(EnemyCoreSideStateView, characterId) == 0x20 &&
     offsetof(EnemyCoreSideStateView, flags) == 0x34) ? 1 : -1];

// The reset copy and the native Etama call use the same 0x214-byte payload.
// Keep the independently reviewed offsets without a second descriptor class.
typedef char EnemyCoreNativeDescriptorResetAt2E74[
    (offsetof(EnemyView, bulletDescriptor) == 0x2E74 &&
     sizeof(((EnemyView *)0)->bulletDescriptor) == 0x214) ? 1 : -1];
typedef char EnemyCoreBulletDescriptorMatchesEtamaFields[
    (sizeof(BulletSpawnDescriptor) == 0x214 &&
     offsetof(BulletSpawnDescriptor, bulletType) == 0x00 &&
     offsetof(BulletSpawnDescriptor, color) == 0x02 &&
     offsetof(BulletSpawnDescriptor, position) == 0x04 &&
     offsetof(BulletSpawnDescriptor, angle) == 0x10 &&
     offsetof(BulletSpawnDescriptor, angleStep) == 0x14 &&
     offsetof(BulletSpawnDescriptor, speed1) == 0x18 &&
     offsetof(BulletSpawnDescriptor, speed2) == 0x1C &&
     offsetof(BulletSpawnDescriptor, count1) == 0x1F4 &&
     offsetof(BulletSpawnDescriptor, count2) == 0x1F6 &&
     offsetof(BulletSpawnDescriptor, aimMode) == 0x1F8 &&
     offsetof(BulletSpawnDescriptor, unknown1FA) == 0x1FA &&
     offsetof(BulletSpawnDescriptor, transformFlags) == 0x1FC &&
     offsetof(BulletSpawnDescriptor, templateSprites) == 0x210) ? 1 : -1];


typedef char EnemyCoreViewSizeIs5430[
    (sizeof(EnemyView) == 0x5430) ? 1 : -1];
typedef char EnemyCoreWorldAt2DD4[
    (offsetof(EnemyView, worldPosition) == 0x2DD4) ? 1 : -1];
typedef char EnemyCoreFlagsAt337C[
    (offsetof(EnemyView, primaryFlags) == 0x337C) ? 1 : -1];
typedef char EnemyCoreTrailAt33E8[
    (offsetof(EnemyView, trailSamples) == 0x33E8) ? 1 : -1];
typedef char EnemyCoreTrailVerticesAt3E68[
    (offsetof(EnemyView, trailVertices) == 0x3E68) ? 1 : -1];
typedef char EnemyCoreTrailHistoryEndsAtVertices[
    (offsetof(EnemyView, trailSamples) +
     sizeof(((EnemyView *)0)->trailSamples) ==
     offsetof(EnemyView, trailVertices)) ? 1 : -1];
typedef char EnemyCoreTrailVerticesEndAt53A0[
    (offsetof(EnemyView, trailVertices) +
     sizeof(((EnemyView *)0)->trailVertices) ==
     offsetof(EnemyView, trailFlags)) ? 1 : -1];
typedef char EnemyCoreTrailFlagsAt53A0[
    (offsetof(EnemyView, trailFlags) == 0x53A0) ? 1 : -1];
typedef char EnemyCoreAttachedEffectStateAt53B4[
    (offsetof(EnemyView, attachedEffectState) == 0x53B4) ? 1 : -1];
typedef char EnemyCorePhaseEndSecondsAt5420[
    (offsetof(EnemyView, phaseEndSeconds) == 0x5420) ? 1 : -1];
typedef char EnemyCoreDamageTimerAt53A8[
    (offsetof(EnemyView, damageReductionTimer) == 0x53A8) ? 1 : -1];


typedef char EnemyManagerCoreSizeIs2AC450[
    (sizeof(EnemyManagerCoreView) == 0x2AC450) ? 1 : -1];
typedef char EnemyManagerCoreEnemiesAt5758[
    (offsetof(EnemyManagerCoreView, enemies) == 0x5758) ? 1 : -1];
typedef char EnemyManagerCoreBossSlotsAt2AC388[
    (offsetof(EnemyManagerCoreView, remoteSlots) == 0x2AC388 &&
     sizeof(((EnemyManagerCoreView *)0)->remoteSlots) == 0x24 &&
     offsetof(EnemyManagerCoreView, activeEnemyCount) ==
         offsetof(EnemyManagerCoreView, remoteSlots) +
         sizeof(((EnemyManagerCoreView *)0)->remoteSlots)) ? 1 : -1];
typedef char EnemyManagerCoreDrawHeadsAt2AC410[
    (offsetof(EnemyManagerCoreView, drawGroupHeads) == 0x2AC410) ? 1 : -1];
typedef char EnemyManagerCoreLateProtocolAt2AC3DC[
    (offsetof(EnemyManagerCoreView, protocolValue) == 0x2AC3DC &&
     offsetof(EnemyManagerCoreView, scheduleRuntime) == 0x2AC3E0) ? 1 : -1];
typedef char EnemyManagerCoreTimelineAt2AC440[
    (offsetof(EnemyManagerCoreView, timelineSpawnsSuppressed) == 0x2AC440 &&
     offsetof(EnemyManagerCoreView, priorityEnemy) == 0x2AC444) ? 1 : -1];

extern AsciiManager g_AsciiManager;
// Initialization and reset write the same 256-entry schedule that update reads.
unsigned char g_EnemySubroutineSchedule[256];

// Reconstruction aliases for the shared physical leaf at 0x0044AB20.
// Its complete body is xor eax,eax;ret, not an unreconstructed callback stub.
// The ignored receiver and original source ownership remain unresolved.
int EnemyCoreRunLifeCallback(EnemyView *enemy)
{
    return 0;
}

int EnemyCoreRunTimerCallback(EnemyView *enemy)
{
    return 0;
}
// Use the actual Th09EclRunState release API declared by EclRunState.inl.
static void EnemyCoreUpdateAttachedEffects(EnemyView *enemy);

// This exact Enemy effect updater and the Effect ring/fan callbacks touch
// the same physical per-effect origin, radius and phase. Keep one shared
// bounded runtime view, while leaving the unknown original C++ type open.
#include "EffectRingRuntimeView.hpp"
typedef char EnemyCoreAttachedEffectNativeOffsets[
    (offsetof(EffectRingRuntimeView, origin) == 0x48 &&
     sizeof(((EffectRingRuntimeView *)0)->origin) == sizeof(Float3) &&
     sizeof(EnemyFloat3) == sizeof(Float3) &&
     offsetof(EnemyFloat3, x) == offsetof(Float3, x) &&
     offsetof(EnemyFloat3, y) == offsetof(Float3, y) &&
     offsetof(EnemyFloat3, z) == offsetof(Float3, z) &&
     offsetof(EnemyView, position) == 0x2D74 &&
     offsetof(EffectRingRuntimeView, radius) == 0x7C &&
     offsetof(EffectRingRuntimeView, angle) == 0x80) ? 1 : -1];

#include "RuntimeAngleMath.hpp"
extern long double __stdcall AnmProjectionAbs(float value);

// Attached effects occupy the real 24-element Enemy pool at +0x53B4.
// The runtime's live index selects the native pointer slot directly.
static inline Effect *& NativeEnemyAttachedEffectSlot(EnemyView *enemy, int index)
{
    return enemy->attachedEffectState.effects[index];
}

static void EnemyCoreUpdateAttachedEffects(EnemyView *nativeEnemy)
{
    // The exact effect updater shares the constructed Enemy with RunEcl,
    // EnemyManager::OnUpdate and native Enemy cleanup.
    for (int i = 0; i < nativeEnemy->attachedEffectState.count; ++i)
    {
        EffectRingRuntimeView *effect =
            reinterpret_cast<EffectRingRuntimeView *>(
                NativeEnemyAttachedEffectSlot(nativeEnemy, i));
        if (effect != 0)
        {
            effect->origin =
                reinterpret_cast<const Float3 &>(nativeEnemy->position);
            if (effect->radius < nativeEnemy->attachedEffectState.distance)
                effect->radius += 0.3f;
            else
                effect->radius = nativeEnemy->attachedEffectState.distance;
            effect->angle =
                AddNormalizeAngle(effect->angle, 0.031415928f);
        }
    }
}


// The 3,900-byte Enemy calc walks the same native 129-slot pool consumed by
// its exact callers and the ECL interpreter.  The separately named CoreView
// remains only for still-unresolved lexical ECL helper source/ABI.  The
// native EnemyFloat3 and old Float3 share three physical float words; the
// explicit Float3 views preserve original vector-operator calls and copies.
// The third hitbox component at +0x2DC4 is still opaque to the shared Enemy
// layout, but is accessed as a vector component in this original calc path.
typedef char EnemyCoreCalcNativePoolAndFields[
    (sizeof(EnemyView) == 0x5430 &&
     offsetof(EnemyManagerView, enemies) == 0x5758 &&
     offsetof(EnemyView, primaryAnmVm) == 0x08 &&
     offsetof(EnemyView, hitboxDimensions) == 0x2DBC &&
     offsetof(EnemyView, secondaryHitboxDimensions) == 0x2DC8 &&
     offsetof(EnemyView, worldPosition) == 0x2DD4 &&
     offsetof(EnemyView, deathEffectVariant0) == 0x3368 &&
     offsetof(EnemyView, shootIntervalFrames) == 0x30B4 &&
     offsetof(EnemyView, trailSamples) == 0x33E8) ? 1 : -1];

// Script-controlled trail positions belong to the native EnemyView
// trailSamples array. Keep original live signed script indices and
// avoid adding a new bounds gate or a separate scratch allocation.
static __forceinline EnemyTrailSampleView &NativeEnemyTrailSample(
    EnemyView *enemy, int index)
{
    return enemy->trailSamples[index];
}

// Hit-flash channels are the native ANM VM's B/G/R/A color2 union fields.
// This is the same four-byte color storage used by the ANM script interpreter.
typedef char EnemyHitFlashNativeVmColors[
    (offsetof(AnmVmBase, color2Script) + offsetof(AnmVmScriptColor, r) == 0x1F6 &&
     offsetof(AnmVmBase, color2Script) + offsetof(AnmVmScriptColor, g) == 0x1F5 &&
     offsetof(AnmVmBase, color2Script) + offsetof(AnmVmScriptColor, b) == 0x1F4 &&
     offsetof(AnmVmBase, color2Script) + offsetof(AnmVmScriptColor, a) == 0x1F7)
        ? 1 : -1];

// Both append paths address the real four-element EnemyManager draw-head
// array. Keep the native byte index unguarded and use its typed pointer stride.
int __fastcall EnemyManagerView::OnUpdate(EnemyManagerView *manager)
{
    int bombHit = 0;
    int damageOccurred;
    int trailIndex;
    int hitKind;
    int enemyIndex;

    if ((g_GameManager.flags & 0x1800) != 0)
        return 1;

    g_GameManager.frontFactory->SetSideEnemyIndicatorPosition(
        manager->sideIndex, &Float3(-999.0f, 0.0f, 0.0f));
    g_Supervisor.SelectSide(manager->sideIndex);

    manager->drawGroupHeads[EnemyNativeTrailRenderCapacity::DrawGroupCount - 1] = 0;
    manager->drawGroupHeads[2] = 0;
    manager->drawGroupHeads[1] = 0;
    manager->drawGroupHeads[0] = 0;

    if (g_GameManager.frontFactory->transitionVmCount1095C == 0)
    {
        if (manager->scheduledSubroutine != 0)
        {
            manager->scheduleRuntime.Run();
        }
        else if (manager->normalEnemyCount == 0 ||
                 (manager->sideTimer > 0))
        {
            // Read the real native enemy schedule table, preserving the
            // second read's live postincrement on its original byte index.
            manager->scheduleHighBit =
                g_EnemySubroutineSchedule[static_cast<unsigned int>(manager->scheduleIndex)] >> 7;
            manager->scheduledSubroutine =
                manager->primaryEclManager.GetSubroutine(
                    g_EnemySubroutineSchedule[static_cast<unsigned int>(manager->scheduleIndex++)] & 0x7F);
            manager->scheduleRuntime.timer00 = 0;
        }
    }

    manager->activeEnemyCount = 0;
    manager->normalEnemyCount = 0;
    manager->priorityEnemy = 0;
    manager->firstActiveEnemy = 0;
    manager->specialEnemyCount = 0;
    manager->rewardEnemyCount = 0;

    EnemyView *enemy = manager->enemies;
    if (manager->sideState->playerLifecycle->focusEffect != NULL)
        manager->sideTimer = 0;
    else
        manager->sideTimer++;

    // The native EnemyView pool has 128 active records and a sentinel.
    // Keep its original signed loop comparison and native ++enemy pointer
    // advancement across each complete EnemyView, without a new bound.
    for (enemyIndex = 0;
         enemyIndex < EnemyNativePoolCapacity::ActiveSlots;
         ++enemyIndex,
         ++enemy)
    {
        const Th09EclEnemyPrimaryFlagBits &primaryFlags = enemy->primaryFlagBits;

        if (primaryFlags.active00 == 0)
        {
            // The shared native Player owns the tracking record at +0x30364.
            if (manager->sideState->playerLifecycle->tracking.homingTarget == enemy)
                manager->sideState->playerLifecycle->tracking.homingTarget = NULL;
            continue;
        }

        // The native side +0x34 gate is the shared GameManager bitfield.
        if (manager->sideState->flagBits.bit0 != 0)
        {
            const unsigned int sideCategory =
                enemy->secondaryFlagBits.category.sideCategory10_11;
            if (sideCategory != 1 && sideCategory != 2)
            {
                if (primaryFlags.noSprite04 != 0)
                    continue;
                EnemyView **drawHead = &manager->drawGroupHeads[enemy->drawGroup];
                enemy->nextInDrawGroup = *drawHead;
                *drawHead = enemy;
                continue;
            }
        }

        {
            damageOccurred = 0;

            if (primaryFlags.forceDeath08 != 0)
            {
                reinterpret_cast<Float3 &>(enemy->worldPosition) =
                    reinterpret_cast<const Float3 &>(enemy->position) +
                    reinterpret_cast<const Float3 &>(enemy->positionOffset);
                enemy->worldPosition.z = 0.0f;
                goto process_enemy_death;
            }

            manager->activeEnemyCount = static_cast<int>(
                    static_cast<unsigned int>(manager->activeEnemyCount) + 1u);
            if ((enemy->secondaryFlagBits.movement.effectCategory06_08 == 0 &&
                enemy->secondaryFlagBits.category.sideCategory10_11 == 0 &&
                enemy->secondaryFlagBits.movement.secondaryFlag4000_14 == 0))
                manager->normalEnemyCount = static_cast<int>(
                    static_cast<unsigned int>(manager->normalEnemyCount) + 1u);
            if (enemy->secondaryFlagBits.category.sideCategory10_11 != 0)
                manager->specialEnemyCount = static_cast<int>(
                    static_cast<unsigned int>(manager->specialEnemyCount) + 1u);
            if (enemy->secondaryFlagBits.movement.effectCategory06_08 != 0)
                manager->rewardEnemyCount = static_cast<int>(
                    static_cast<unsigned int>(manager->rewardEnemyCount) + 1u);

            if (enemy->secondaryFlagBits.category.interactionTriggered12 != 0)
            {
                if (enemy->specialAttackTimer.HasTickedEvery(2))
                {
                    manager->sideState->effectManager->SpawnEffect(
                        TH09_EFFECT_SPECIAL_ATTACK_TRAIL,
                        reinterpret_cast<EffectFloat3 *>(&enemy->position),
                        1,
                        static_cast<unsigned int>(-1));
                }

                if (enemy->specialAttackTimer >
                        manager->specialAttackThreshold)
                {
                    BulletSpawnDescriptorCtorView storage;
                    BulletSpawnDescriptor &descriptor = storage.descriptor;
                    // The native Enemy position and Etama descriptor both
                    // use the same three-float vector storage.
                    descriptor.position =
                        reinterpret_cast<const Float3 &>(enemy->position);
                    EnemySideStateView &spawnSide = *manager->sideState;
                    descriptor.aimMode = 0;
                    descriptor.bulletType = 1;
                    descriptor.count1 =
                        static_cast<short>(spawnSide.characterId == 13 ? 1 : 3);
                    descriptor.speed1 =
                        static_cast<float>(g_GameManager.rankLevel) * 0.1f +
                        1.0f;
                    descriptor.count2 = 1;
                    descriptor.angle = 0.0f;
                    descriptor.angleStep = 0.15707964f;
                    descriptor.speed2 = 0.0f;
                    descriptor.unknown1FA = 0;
                    descriptor.transformFlags = 4;
                    descriptor.color = 2;
                    spawnSide.etama->SpawnBulletPatternPrimary(
                        &descriptor);
                    enemy->primaryFlagBits.active00 = 0;
                    enemy->CleanupAfterDeactivation();
                    continue;
                }
            }

            if ((enemy->primaryFlagBits.pauseWithPlayer27 != 0 &&
                 manager->sideState->playerLifecycle->GetUpdateState() != 0) ||
                enemy->secondaryFlagBits.movement.bossTimerPause04 != 0)
            {
                enemy->bossTimer--;
                goto update_damage_flash;
            }

        run_enemy_ecl:
            if (manager->primaryEclManager.RunEcl(
                    enemy) == -1)
            {
                enemy->primaryFlagBits.active00 = 0;
                enemy->CleanupAfterDeactivation();
                continue;
            }

            if (enemy->primaryFlagBits.skipMovement26 == 0)
            {
                enemy->ClampPositionToMovementBounds();
                enemy->IntegrateMotion();
                enemy->ClampPositionToMovementBounds();
                reinterpret_cast<Float3 &>(enemy->worldPosition) =
                    reinterpret_cast<const Float3 &>(enemy->position) +
                    reinterpret_cast<const Float3 &>(enemy->positionOffset);
                enemy->worldPosition.z = 0.0f;
            }
            else
            {
                reinterpret_cast<Float3 &>(enemy->worldPosition) =
                    reinterpret_cast<const Float3 &>(enemy->position) +
                    reinterpret_cast<const Float3 &>(enemy->positionOffset);
                enemy->worldPosition.z = 0.0f;
            }

            if (enemy->trailFlags != 0)
            {
                for (trailIndex = enemy->trailHistoryLength - 1;
                     trailIndex > 0; --trailIndex)
                {
                    NativeEnemyTrailSample(enemy, trailIndex).position00 =
                        NativeEnemyTrailSample(enemy, trailIndex - 1).position00;
                    NativeEnemyTrailSample(enemy, trailIndex).velocity =
                        NativeEnemyTrailSample(enemy, trailIndex - 1).velocity;
                    NativeEnemyTrailSample(enemy, trailIndex).angle =
                        NativeEnemyTrailSample(enemy, trailIndex - 1).angle;
                }
                enemy->trailSamples[0].position00 =
                    reinterpret_cast<const Float3 &>(enemy->worldPosition);
                enemy->trailSamples[0].velocity =
                    reinterpret_cast<const Float3 &>(enemy->velocity);
                enemy->trailSamples[0].angle = enemy->movementAngle;
            }

            AnmLoadedSprite *loadedSprite =
                enemy->primaryAnmVm.loadedSprite;
            if (loadedSprite == 0)
                enemy->primaryFlagBits.noSprite04 = 1;

            const Float3 *worldPosition;
            if (enemy->primaryFlagBits.noSprite04 == 0 &&
                enemy->primaryFlagBits.hasBeenInBounds21 == 0 &&
                (worldPosition = reinterpret_cast<const Float3 *>(
                     reinterpret_cast<Float3 &>(
                         enemy->worldPosition).operator float *()),
                 g_GameManager.IsWithinPlayfield(
                    worldPosition->x,
                    worldPosition->y,
                    loadedSprite->widthPx,
                    loadedSprite->heightPx)))
            {
                enemy->primaryFlagBits.hasBeenInBounds21 = 1;
            }
            else if (enemy->primaryFlagBits.hasBeenInBounds21 != 0 &&
                     enemy->primaryFlagBits.allowOffscreen25 == 0)
            {
                if ((enemy->trailFlags == 0 &&
                     !g_GameManager.IsWithinPlayfield(
                         enemy->worldPosition.x,
                         enemy->worldPosition.y,
                        enemy->primaryAnmVm.loadedSprite->widthPx,
                        enemy->primaryAnmVm.loadedSprite->heightPx)) ||
                    (enemy->trailFlags != 0 &&
                     !g_GameManager.IsWithinPlayfield(
                         enemy->worldPosition.x,
                         enemy->worldPosition.y,
                        enemy->primaryAnmVm.loadedSprite->widthPx,
                        enemy->primaryAnmVm.loadedSprite->heightPx) &&
                     !g_GameManager.IsWithinPlayfield(
                        NativeEnemyTrailSample(enemy, enemy->trailHistoryLength - 1).position00.x,
                        NativeEnemyTrailSample(enemy, enemy->trailHistoryLength - 1).position00.y,
                        enemy->primaryAnmVm.loadedSprite->widthPx,
                        enemy->primaryAnmVm.loadedSprite->heightPx)))
                {
                    enemy->primaryFlagBits.active00 = 0;
                    enemy->CleanupAfterDeactivation();
                    continue;
                }
            }

            if (EnemyCoreRunLifeCallback(enemy))
                goto run_enemy_ecl;
            if (enemy->timerCallbackThreshold >= 0 &&
                EnemyCoreRunTimerCallback(enemy))
                goto run_enemy_ecl;

            enemy->primaryAnmVm.color1 = enemy->displayColor;
            g_AnmManager->ExecuteScript(&enemy->primaryAnmVm);
            enemy->displayColor = enemy->primaryAnmVm.color1;
            // The renderer and ECL dispatcher address the same native
            // secondary VM allocation; reread each original slot on demand.
            for (int vmIndex = 0;
                 vmIndex < static_cast<int>(
                     EnemyNativeTrailRenderCapacity::SecondaryVmCount);
                 ++vmIndex)
            {
                if (Th09EclRunState::SecondaryVm(enemy, vmIndex).scriptIndex >= 0 &&
                    g_AnmManager->ExecuteScript(
                        &Th09EclRunState::SecondaryVm(enemy, vmIndex)))
                {
                    Th09EclRunState::SecondaryVm(enemy, vmIndex).scriptIndex = -1;
                }
            }

            hitKind = 0;
            if ((enemy->primaryFlagBits.noSprite04 == 0 &&
                 enemy->primaryFlagBits.hidePrimary05 == 0))
            {
                if (enemy->primaryFlagBits.collision02 != 0 &&
                    (enemy->secondaryFlagBits.movement.effectCategory06_08 == 0 ||
                     manager->sideState->characterId != 11))
                {
                    enemy->AppendPlayerCollisionBox(
                            reinterpret_cast<const Float3 *>(
                                &enemy->worldPosition),
                            reinterpret_cast<const Float3 *>(
                                &enemy->hitboxDimensions));
                    if (enemy->trailFlags != 0)
                    {
                        Float3 trailHitbox = reinterpret_cast<const Float3 &>(
                            enemy->hitboxDimensions);
                        // This signed script-controlled trail index is a
                        // native i386 DWORD incremented by six each step.
                        // Retain the original signed comparison and exact
                        // live hitbox reads even after a 32-bit wrap.
                        for (trailIndex = 1;
                             trailIndex < enemy->trailCollisionLength;
                             trailIndex = static_cast<int>(
                                 static_cast<unsigned int>(trailIndex) + 6u))
                        {
                            if ((enemy->trailFlags & 2) != 0)
                            {
                                trailHitbox = reinterpret_cast<const Float3 &>(
                                    enemy->hitboxDimensions) -
                                    (reinterpret_cast<const Float3 &>(
                                         enemy->hitboxDimensions) *
                                     static_cast<float>(trailIndex)) /
                                    static_cast<float>(
                                        enemy->trailCollisionLength);
                            }
                            enemy->AppendPlayerCollisionBox(
                                    // Trail collision length is script-controlled.
                                    // Retail scales this signed index by the
                                    // native 0x1C-byte sample stride with i386
                                    // modulo-32 address arithmetic, not a
                                    // bounded C++ subscript.
                                    &reinterpret_cast<EnemyTrailSampleView *>(
                                        reinterpret_cast<unsigned int>(
                                            &enemy->trailSamples[0]) +
                                        static_cast<unsigned int>(trailIndex) *
                                            sizeof(enemy->trailSamples[0]))->position00,
                                    &trailHitbox);
                        }
                    }
                }

                enemy->lastDamage = 0;
                if (enemy->primaryFlagBits.acceptsDamage06 != 0)
                {
                    int damage = manager->sideState->playerLifecycle->CalcDamageToEnemy(
                        reinterpret_cast<PlayerDamageFloat3 *>(
                            &enemy->worldPosition),
                        reinterpret_cast<PlayerDamageFloat3 *>(
                            &enemy->hitboxDimensions),
                        &enemy->primaryDamageAccumulator,
                        &bombHit,
                        &enemy->secondaryDamageAccumulator);
                    if (enemy->secondaryHitboxDimensions.x > 0.0f)
                    {
                        manager->sideState->playerLifecycle->CalcDamageToEnemy(
                            reinterpret_cast<PlayerDamageFloat3 *>(
                                &enemy->worldPosition),
                            reinterpret_cast<PlayerDamageFloat3 *>(
                                &enemy->secondaryHitboxDimensions),
                            &enemy->primaryDamageAccumulator,
                            &bombHit,
                            &enemy->secondaryDamageAccumulator);
                    }

                    if (damage > 0)
                    {
                        if (enemy->primaryFlagBits.damageable03 != 0)
                        {
                            if (enemy->damageReductionTimer > 0)
                            {
                                if (enemy->primaryFlagBits.boss01 != 0)
                                    damage /= 9;
                                else
                                    damage = 0;
                            }

                            if (damage == enemy->primaryDamageAccumulator)
                                hitKind = 1;
                            if (damage == enemy->secondaryDamageAccumulator)
                                hitKind = 2;

                            if (enemy->secondaryFlagBits.movement.effectCategory06_08 != 0)
                            {
                                int secondaryPart = static_cast<int>(
                                    static_cast<unsigned int>(damage) -
                                    static_cast<unsigned int>(enemy->primaryDamageAccumulator));
                                int primaryPart;
                                if (enemy->secondaryFlagBits.movement.interactionTriggered12 == 0)
                                    primaryPart =
                                        enemy->primaryDamageAccumulator / 4;
                                else
                                    primaryPart =
                                        enemy->primaryDamageAccumulator / 2;
                                damage = static_cast<int>(
                                    static_cast<unsigned int>(primaryPart) +
                                    static_cast<unsigned int>(secondaryPart) * 4u);
                            }

                            enemy->life = static_cast<int>(
                                static_cast<unsigned int>(enemy->life) -
                                static_cast<unsigned int>(damage));
                            enemy->lastDamage = damage;
                        }
                        damageOccurred = 1;
                    }

                    EnemyCoreSideStateView *side = manager->sideState;
                    Float3 oldTargetDelta =
                        reinterpret_cast<const Float3 &>(
                            side->playerLifecycle->tracking.trackedX) -
                        reinterpret_cast<const Float3 &>(
                            side->playerLifecycle->position);
                    PlayerLifecycleView *player = side->playerLifecycle;
                    Float3 newTargetDelta =
                        reinterpret_cast<const Float3 &>(enemy->worldPosition) -
                        reinterpret_cast<const Float3 &>(player->position);
                    if (oldTargetDelta.x * oldTargetDelta.x +
                            oldTargetDelta.y * oldTargetDelta.y >
                        newTargetDelta.x * newTargetDelta.x +
                            newTargetDelta.y * newTargetDelta.y)
                    {
                        reinterpret_cast<Float3 &>(
                            player->tracking.trackedX) =
                            reinterpret_cast<const Float3 &>(enemy->worldPosition);
                    }

                    player = manager->sideState->playerLifecycle;
                    if (static_cast<float>(AnmProjectionAbs(
                            enemy->worldPosition.x -
                            player->position.x)) < 64.0f)
                    {
                        EnemyView *homing = player->tracking.homingTarget;
                        if (homing == 0 ||
                            homing->position.y > enemy->worldPosition.y)
                        {
                            player->tracking.homingTarget = enemy;
                        }
                    }
                }
            }

            if (enemy->secondaryFlagBits.movement.deathFlag00 != 0 && enemy->life > 0)
                enemy->secondaryFlagBits.movement.deathFlag00 = 0;
            if (enemy->life > 0 || (enemy->secondaryFlagBits.movement.deathFlag00 != 0 ||
                 enemy->secondaryFlagBits.movement.noDeath03 != 0))
                goto update_damage_flash;

        process_enemy_death:
            enemy->secondaryFlagBits.movement.deathFlag00 = 1;
            // The retail signed quotient follows a native i386 DWORD
            // subtraction: perform that subtraction modulo 2^32 before
            // interpreting its result as a signed frame count.
            enemy->phaseEndSeconds =
                static_cast<int>(
                    static_cast<unsigned int>(enemy->timerCallbackThreshold) -
                    static_cast<unsigned int>(static_cast<int>(enemy->bossTimer))) / 60;
            enemy->timerCallbackThreshold = -1;
            // Death resets the native ECL callback and child-pointer rows,
            // preserving the original distinct reads and frees.
            for (int callbackIndex = 0;
                 callbackIndex < static_cast<int>(
                     sizeof(enemy->lifeCallbackThresholds) /
                     sizeof(enemy->lifeCallbackThresholds[0]));
                 ++callbackIndex)
                Th09EclRunState::LifeCallbackThreshold(enemy, callbackIndex) = -1;
            for (int childIndex = 0;
                 childIndex < static_cast<int>(
                     sizeof(enemy->childEclBlocks) / sizeof(enemy->childEclBlocks[0]));
                 ++childIndex)
            {
                if (Th09EclRunState::ChildSlotRef(enemy, childIndex) != 0)
                {
                    g_ZunMemory.Free(Th09EclRunState::ChildSlotRef(enemy, childIndex));
                    Th09EclRunState::ChildSlotRef(enemy, childIndex) = 0;
                }
            }

            switch (enemy->primaryFlagBits.deathMode17)
            {
            case 3:
            {
                enemy->primaryFlagBits.damageable03 = 0;
                enemy->primaryFlagBits.deathMode17 = 0;
                enemy->life = 1;
                if (enemy->deathEffectVariant0 >= 0)
                {
                    manager->sideState->effectManager->SpawnEffect(
                        enemy->deathEffectVariant0 + 20,
                        reinterpret_cast<EffectFloat3 *>(
                            &enemy->worldPosition),
                        1,
                        static_cast<unsigned int>(-1));
                    manager->sideState->effectManager->SpawnEffect(
                        enemy->deathEffectVariant0 + 20,
                        reinterpret_cast<EffectFloat3 *>(
                            &enemy->worldPosition),
                        1,
                        static_cast<unsigned int>(-1));
                    manager->sideState->effectManager->SpawnEffect(
                        enemy->deathEffectVariant0 + 20,
                        reinterpret_cast<EffectFloat3 *>(
                            &enemy->worldPosition),
                        1,
                        static_cast<unsigned int>(-1));
                }
                PlayerLifecycleView *player = manager->sideState->playerLifecycle;
                if (player->GetUpdateState() == 0)
                {
                    player->timer303C8 = 90;
                    manager->sideState->playerLifecycle->SetUpdateState(3);
                }
                enemy->primaryFlagBits.pauseWithPlayer27 = 0;
                enemy->primaryFlagBits.noDamageDuringStop28 = 0;
                break;
            }

            case 1:
                reinterpret_cast<AsciiGameManagerSideView *>(
                    manager->sideState)->AddScore(enemy->score);
                enemy->primaryFlagBits.collision02 = 0;
                enemy->primaryFlagBits.damageable03 = 0;
                enemy->primaryFlagBits.acceptsDamage06 = 0;
                enemy->primaryFlagBits.persistAfterDeath20 = 1;
                goto release_death_effects;

            case 0:
                reinterpret_cast<AsciiGameManagerSideView *>(
                    manager->sideState)->AddScore(enemy->score);
                enemy->primaryFlagBits.active00 = 0;
            release_death_effects:
                if (enemy->primaryFlagBits.boss01 != 0)
                    Th09EclRunState::ReleaseAttachedEffects(
                        enemy);
            case 2:
                enemy->life = 0;
                break;

            default:
                break;
            }

            if (enemy->primaryFlagBits.forceDeath08 == 0)
            {
                enemy->HandleDeathRewards(hitKind);
            }

            if (enemy->deathCallbackSubId >= 0)
            {
                enemy->ResetBulletRankInfluence();
                enemy->activeCallDepth = 0;
                for (int callbackIndex = 0;
                 callbackIndex < static_cast<int>(
                     sizeof(enemy->lifeCallbackThresholds) /
                     sizeof(enemy->lifeCallbackThresholds[0]));
                 ++callbackIndex)
                    Th09EclRunState::LifeCallbackThreshold(enemy, callbackIndex) = -1;
                enemy->timerCallbackThreshold = -1;
                EnemyCoreReleaseChildEclBlocks(
                    enemy);
                // The death callback resets exactly the native 0x214-byte
                // bullet descriptor from the manager's spawn template, not
                // the neighboring pending-shot/timer fields.
                EnemyView *nativeEnemy = enemy;
                EnemyManagerView *nativeManager = nativeEnemy->manager;
                nativeEnemy->bulletDescriptor =
                    nativeManager->spawnTemplate.bulletDescriptor;
                enemy->shootIntervalFrames = 0;
                manager->primaryEclManager.InitializeSubroutine(
                        &enemy->mainContext,
                        enemy->deathCallbackSubId);
                enemy->deathCallbackSubId = -1;
            }

        update_damage_flash:
            if (enemy->damageFlashTimer != 0)
            {
                --enemy->damageFlashTimer;
                enemy->primaryAnmVm.flag17 = 0;
            }
            else if (damageOccurred)
            {
                if (enemy->secondaryFlagBits.movement.bossMarkerState01_02 < 2)
                    g_SoundPlayer.PlaySoundPositionedByIdx(SOUND_DAMAGE, enemy->worldPosition.x);
                else
                    g_SoundPlayer.PlaySoundPositionedByIdx(SOUND_DAMAGE_LOW_HEALTH, enemy->worldPosition.x);

                enemy->primaryAnmVm.color2Script.r = 0xFF;
                enemy->primaryAnmVm.color2Script.g = 0x60;
                enemy->primaryAnmVm.color2Script.b = 0x80;
                enemy->primaryAnmVm.color2Script.a =
                    static_cast<unsigned char>(
                        enemy->primaryAnmVm.color1 >> 24);
                enemy->primaryAnmVm.flag17 = 1;
                enemy->damageFlashTimer = 1;
            }
            else
            {
                enemy->primaryAnmVm.flag17 = 0;
            }

            // The target retains this boss-kind limit even though the observed
            // TH09 field is one bit. The adjacent TH08 source has the same check.
            unsigned int boss = enemy->primaryFlagBits.boss01;
            if (boss != 0 && boss < 4)
            {
                Float3 markerPosition;
                if (enemy->primaryFlagBits.noSprite04 == 0)
                    markerPosition.x = enemy->worldPosition.x + 32.0f;
                else
                    markerPosition.x = -999.0f;
                markerPosition.y = 472.0f;
                markerPosition.z = 0.0f;
                g_AsciiManager.SetBossMarkerPosition(enemy->bossSlot,
                                                   &markerPosition);
                int markerState = enemy->secondaryFlagBits.movement.bossMarkerState01_02;
                if (markerState == 0)
                    g_AsciiManager.SetBossMarkerState(enemy->bossSlot,
                        (enemy->primaryAnmVm.flagsWord >> 17) & 1);
                else
                    g_AsciiManager.SetBossMarkerState(enemy->bossSlot,
                                                    markerState + 1);
            }

            if (((enemy->secondaryFlagBits.movement.movementMode09_10 & 1) != 0 &&
                 manager->priorityEnemy == 0) ||
                enemy->secondaryFlagBits.movement.interactionTriggered12 != 0)
            {
                manager->priorityEnemy = enemy;
            }
            if (manager->firstActiveEnemy == 0)
                manager->firstActiveEnemy = enemy;
            if (enemy->secondaryFlagBits.category.sideCategory10_11 == 3)
            {
                g_GameManager.frontFactory->SetSideEnemyIndicatorPosition(
                    manager->sideIndex, reinterpret_cast<const Float3 *>(&enemy->position));
                manager->priorityEnemy = enemy;
            }
            else if (enemy->secondaryFlagBits.category.cardAttackIndicator13 != 0)
            {
                manager->priorityEnemy = enemy;
            }

            EnemyCoreUpdateAttachedEffects(enemy);
            enemy->bossTimer++;
            if (enemy->damageReductionTimer > 0)
                enemy->damageReductionTimer--;
        }

        if (enemy->primaryFlagBits.noSprite04 == 0 &&
            enemy->primaryFlagBits.active00 != 0)
        {
            EnemyView **drawHead = &manager->drawGroupHeads[enemy->drawGroup];
            enemy->nextInDrawGroup = *drawHead;
            *drawHead = enemy;
        }
    }

    manager->frameTimer++;
    return 1;
}
