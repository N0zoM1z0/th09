#include "EnemyManagerCardAttackSpawn.hpp"
#include "AsciiManager.hpp"
#include "EnemyNativePoolCapacity.hpp"
#include <stddef.h>
#include "EnemyNativeTrailRenderCapacity.hpp"
#include "EnemyManager.hpp"
#include "AnmManager.hpp"
#include "Supervisor.hpp"
#include "EnemyChildEclBlocks.hpp"
#include "Chain.hpp"
#include "RngRuntimeLeaves.hpp"
#include <new>
#include <stdlib.h>
#include <string.h>
#include "PlayerLifecycleView.hpp"
#include "AsciiGameManagerView.hpp"
#include "PlayerCollisionRegionCreate.hpp"
#include "SoundPlayer.hpp"

// --- Merged from src/EnemyManagerCardAttackSpawn.cpp ---

void *EnemyManagerCardAttackSpawnView::SpawnFromCardAttack(
    int subroutine,
    CardAttackSpawnPosition *position,
    int life,
    int defeatTokenType,
    int score,
    int mirrorMovementX)
{
    return SpawnEnemyRecord(
        subroutine,
        position,
        life,
        static_cast<char>(defeatTokenType),
        score,
        mirrorMovementX,
        1);
}

// --- Merged from src/EnemyManagerClear.cpp ---

#include "EclRunRemote.inl"
#include "EclRunState.inl"


extern AsciiManager g_AsciiManager;

// The ABI owner is still provisional, but both manager and its 129 Enemy
// records use the independently established native allocations.  A mismatch
// between ECL and native field coordinates must fail this source build.
typedef char EnemyClearNativeLayout[
    (sizeof(EnemyManager) == sizeof(EnemyManagerCoreView) &&
     sizeof(Enemy) == 0x5430 &&
     offsetof(EnemyManager, enemies) ==
         offsetof(EnemyManagerCoreView, enemies) &&
     offsetof(EnemyManager, sideIndex) ==
         offsetof(EnemyManagerCoreView, sideIndex) &&
     sizeof(((EnemyManager *)0)->enemies) ==
         sizeof(((EnemyManagerCoreView *)0)->enemies) &&
     offsetof(Enemy, trailSamples) == 0x33E8 &&
     offsetof(Enemy, deathCallbackSubId) == 0x2D2E) ? 1 : -1];

int EnemyManagerCoreView::KillAllNonBossEnemies(
    int transitionValue, int startingValue)
{
    EnemyManager *manager = static_cast<EnemyManager *>(this);
    int totalValue = startingValue;
    int popupValue = 2000;
    Enemy *enemy = manager->enemies;

    for (int i = 0; i < EnemyNativePoolCapacity::ActiveSlots; ++i, ++enemy)
    {
        if (enemy->primaryFlagBits.active00 == 0 ||
            enemy->primaryFlagBits.boss01 != 0 ||
            enemy->secondaryFlagBits.movement.noDeath03 != 0)
        {
            continue;
        }

        enemy->life = 0;

        if (enemy->primaryFlagBits.specialInteraction07 != 0)
        {
            reinterpret_cast<Float3 &>(enemy->worldPosition) =
                reinterpret_cast<const Float3 &>(enemy->position) +
                reinterpret_cast<const Float3 &>(enemy->positionOffset);

            g_AsciiManager.CreateScorePopup(
                manager->sideIndex,
                reinterpret_cast<Float3 *>(&enemy->worldPosition),
                popupValue,
                popupValue >= transitionValue ? -256 : -1);

            totalValue += popupValue;
            popupValue += 30;
            if (popupValue > transitionValue)
                popupValue = transitionValue;

            if (enemy->trailFlags != 0)
            {
                int sampleIndex = 0;
                if (sampleIndex < enemy->trailHistoryLength)
                {
                    EnemyTrailSample *sample =
                        enemy->trailSamples;
                    do
                    {
                        g_AsciiManager.CreateScorePopup(
                            manager->sideIndex,
                            reinterpret_cast<Float3 *>(&sample->position00),
                            popupValue,
                            popupValue >= transitionValue ? -256 : -1);

                        totalValue += popupValue;
                        popupValue += 30;
                        if (popupValue > transitionValue)
                            popupValue = transitionValue;

                        sampleIndex += 6;
                        sample += 6;
                    }
                    while (sampleIndex < enemy->trailHistoryLength);
                }
            }
        }

        if (enemy->deathCallbackSubId >= 0)
        {
            manager->primaryEclManager.InitializeSubroutine(
                    &enemy->mainContext,
                    enemy->deathCallbackSubId);
            enemy->deathCallbackSubId = -1;
        }
    }

    return totalValue;
}

// --- Merged from src/EnemyManagerDraw.cpp ---

// The real wrapped-angle helper is visible here because TH09 retains ECX
// across its call while constructing the trail strip. Its body remains single.
#include "EnemyDrawMath.inl"



// Target-facing rendering views for the TH09 EnemyManager draw seam.  These
// names describe observed roles; they do not claim original identifiers.

// TH09's exact ANM loader and SetSprite leaf own these original UV
// coordinates and physical sprite dimensions, not a second draw-only object.
typedef char EnemyDrawNativeLoadedSpriteAt0x44[
    (sizeof(AnmLoadedSprite) == 0x44 &&
     offsetof(AnmLoadedSprite, uvStartX) == 0x20 &&
     offsetof(AnmLoadedSprite, uvStartY) == 0x24 &&
     offsetof(AnmLoadedSprite, uvEndX) == 0x28 &&
     offsetof(AnmLoadedSprite, uvEndY) == 0x2C &&
     offsetof(AnmLoadedSprite, heightPx) == 0x30 &&
     offsetof(AnmLoadedSprite, widthPx) == 0x34) ? 1 : -1];

// The draw VMs are the very same 0x2A4-byte ANM records used by the
// script executor, Player, Enemy calc and exact ANM rasterizer. Keep the
// lexical type alias only where it helps describe the surrounding Enemy
// projection; it owns no separate byte layout or method declaration.
typedef AnmVm EnemyDrawVmView;
typedef char EnemyDrawVmSizeIs2A4[(sizeof(EnemyDrawVmView) == 0x2A4) ? 1 : -1];
typedef char EnemyDrawVmNativeBaseState[
    (offsetof(AnmVmBase, scale) == 0x18 &&
     offsetof(AnmVmBase, uvScrollPos) == 0x30 &&
     offsetof(AnmVmBase, color1) == 0x1F0 &&
     offsetof(AnmVmBase, flagsWord) == 0x1F8) ? 1 : -1];
typedef char EnemyDrawVmTypeAt1FC[(offsetof(AnmVmBase, type) == 0x1FC) ? 1 : -1];
typedef char EnemyDrawVmPosAt208[(offsetof(AnmVmBase, pos) == 0x208) ? 1 : -1];
typedef char EnemyDrawVmSpriteAt224[(offsetof(AnmVmBase, loadedSprite) == 0x224) ? 1 : -1];
typedef char EnemyDrawVmPos2At288[(offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];

// The native array constructs 194 vertices; drawing consumes only the
// first 192 (two for each of 96 samples), all with 0x1C-byte records.
typedef EnemyTrailVertex EnemyDrawVertex;
typedef char EnemyDrawVertexSizeIs1C[(sizeof(EnemyTrailVertex) == 0x1C) ? 1 : -1];
typedef char EnemyDrawNativeVertexLayoutAt3E68[
    (offsetof(Enemy, trailVertices) == 0x3E68 &&
     sizeof(((Enemy *)0)->trailVertices) == 194 * 0x1C &&
     offsetof(EnemyTrailVertex, position00) == 0x00 &&
     offsetof(EnemyTrailVertex, rhw) == 0x0C &&
     offsetof(EnemyTrailVertex, diffuse) == 0x10 &&
     offsetof(EnemyTrailVertex, u) == 0x14 &&
     offsetof(EnemyTrailVertex, v) == 0x18) ? 1 : -1];

typedef char EnemyDrawTrailSampleSizeIs1C[
    (sizeof(EnemyTrailSample) == 0x1C) ? 1 : -1];

// Source alias only: draw groups contain genuine 0x5430-byte Enemy
// objects already owned by the exact ECL, Enemy calc and post-ECL callbacks.
typedef Enemy EnemyDrawView;
typedef char EnemyDrawViewSizeIs5430[(sizeof(EnemyDrawView) == 0x5430) ? 1 : -1];
typedef char EnemyDrawSecondaryAt2AC[(offsetof(EnemyDrawView, secondaryVms) == 0x2AC) ? 1 : -1];
typedef char EnemyDrawWorldAt2DD4[(offsetof(EnemyDrawView, worldPosition) == 0x2DD4) ? 1 : -1];
typedef char EnemyDrawFlagsAt337C[(offsetof(EnemyDrawView, primaryFlags) == 0x337C) ? 1 : -1];
typedef char EnemyDrawTrailAt33E8[(offsetof(Enemy, trailSamples) == 0x33E8) ? 1 : -1];
typedef char EnemyDrawVerticesAt3E68[(offsetof(Enemy, trailVertices) == 0x3E68) ? 1 : -1];
typedef char EnemyDrawTrailFlagsAt53A0[(offsetof(Enemy, trailFlags) == 0x53A0) ? 1 : -1];

// All ANM rendering methods in this 1,758-byte owner use the exact
// native AnmManager receiver and its true Draw2D/DrawVertices ABI.
// EnemyDrawVmView is now a name-only alias of AnmVm; native callee calls
// retain explicit pointer views at the original sites without changing code.
// Enemy rendering uses the same native GameManager instance and exact
// popup coordinate helpers as the bullet and Effect renderers.
typedef char EnemyDrawNativeGameManagerCoordinates[
    (offsetof(GameManager, coordinateOffsetX) == 0x350 &&
     offsetof(GameManager, coordinateOffsetY) == 0x354) ? 1 : -1];

// Both native draw-chain callbacks call the independently exact 71-byte
// Supervisor::ConfigureScreenViewport, not a standalone Enemy-only method.
// Independent target helpers.  Source ownership/names remain review.
extern long double __stdcall AnmProjectionAbs(float value);
extern float __stdcall EnemyDrawCos(float angle);
extern float __stdcall EnemyDrawSin(float angle);
extern float __stdcall EnemyDrawInterpolateWrappedAngle(
    float angle1, float angle2, float factor);

enum EnemyTrailRenderFlags
{
    ENEMY_TRAIL_TAPER = 0x02,
    ENEMY_TRAIL_FADE = 0x04,
    ENEMY_TRAIL_RENDER_AS_STRIP = 0x08,
    ENEMY_TRAIL_HIDE_HEAD = 0x10
};

// The native 0x1C-byte trail samples belong to the real Enemy array.
// Live loop indices select each record directly; the separate stride
// arithmetic retains its original DWORD wrapping where required.


// Trail vertex alpha is the genuine fourth byte of its packed color;
// VM color uses the existing native AnmVmScriptColor::a field.


// Draw heads, secondary VMs and trail vertices are actual EnemyManager
// arrays with their original native record widths.
static int EnemyManagerDrawImpl(
    EnemyManager *enemyManager, int drawGroup, int chainPriority)
{
    for (int group = drawGroup; group < chainPriority;
         ++group)
    {
        EnemyDrawView *enemy = enemyManager->drawGroupHeads[group];
        while (enemy != NULL)
        {
            EnemyDrawVmView *vm = &enemy->secondaryVms[0];
            for (int k = 0; k < 1; ++k,
                 ++vm)
            {
                if (vm->scriptIndex >= 0)
                {
                    if (vm->type != 0)
                        vm->SetZRotation(enemy->movementAngle);

                    if (enemy->secondaryFlagBits.movement.extraAnmFixedOffset05 == 0)
                        vm->pos = reinterpret_cast<const Float3 &>(enemy->worldPosition) + vm->pos2;
                    else
                        vm->pos = reinterpret_cast<const Float3 &>(enemy->worldPosition) + enemy->primaryAnmVm.pos2;

                    vm->pos.z = 0.3f;
                    vm->pos.x = g_GameManager.TransformPopupX(vm->pos.x);
                    vm->pos.y = g_GameManager.TransformPopupY(vm->pos.y);
                    g_AnmManager->Draw2D(vm);
                }
            }

            if (enemy->primaryFlagBits.anmRotation22 != 0)
                enemy->primaryAnmVm.SetZRotation(enemy->movementAngle);

            enemy->primaryAnmVm.pos = reinterpret_cast<const Float3 &>(enemy->worldPosition) + enemy->primaryAnmVm.pos2;
            enemy->primaryAnmVm.pos.x = g_GameManager.TransformPopupX(enemy->primaryAnmVm.pos.x);
            enemy->primaryAnmVm.pos.y = g_GameManager.TransformPopupY(enemy->primaryAnmVm.pos.y);
            enemy->primaryAnmVm.pos.z = 0.25f;

            if (enemy->trailFlags != 0)
            {
                int k;
                // The two scale components are one snapshot of the actual Float2 field.
                Float2 savedScale = enemy->primaryAnmVm.scale;
                AnmVmScriptColor savedColor;
                savedColor.d3dColor = enemy->primaryAnmVm.color1;

                if ((enemy->trailFlags & ENEMY_TRAIL_RENDER_AS_STRIP) == 0)
                {
                    for (k = enemy->trailHistoryLength - 1; k > 0;
                         k = static_cast<int>(
                             static_cast<unsigned int>(k) -
                             static_cast<unsigned int>(enemy->trailSampleStride)))
                    {
                        if (enemy->trailSamples[k].position00.x < -990.0f)
                            continue;

                        if (enemy->primaryFlagBits.anmRotation22 != 0)
                            enemy->primaryAnmVm.SetZRotation(
                                enemy->trailSamples[k].angle);

                        if ((enemy->trailFlags & ENEMY_TRAIL_TAPER) != 0)
                            enemy->primaryAnmVm.scale.x =
                                savedScale.x -
                                static_cast<float>(k) * savedScale.x /
                                    static_cast<float>(enemy->trailHistoryLength);

                        if ((enemy->trailFlags & ENEMY_TRAIL_FADE) != 0)
                            enemy->primaryAnmVm.color1Script.a =
                                savedColor.a -
                                savedColor.a * k /
                                    enemy->trailHistoryLength;

                        enemy->primaryAnmVm.pos =
                            enemy->trailSamples[k].position00 + enemy->primaryAnmVm.pos2;
                        enemy->primaryAnmVm.pos.z = 0.3f;
                        enemy->primaryAnmVm.pos.x =
                            g_GameManager.TransformPopupX(enemy->primaryAnmVm.pos.x);
                        enemy->primaryAnmVm.pos.y =
                            g_GameManager.TransformPopupY(enemy->primaryAnmVm.pos.y);
                        g_AnmManager->Draw2D(&enemy->primaryAnmVm);
                    }
                }
                else
                {
                    int vertexCount = 0;
                    for (k = 0; k < enemy->trailHistoryLength;
                         k = static_cast<int>(
                             static_cast<unsigned int>(k) +
                             static_cast<unsigned int>(enemy->trailSampleStride)))
                    {
                        if (enemy->trailSamples[k].position00.x < -990.0f)
                            break;
                        vertexCount += EnemyNativeTrailRenderCapacity::VerticesPerSample;
                    }

                    if (vertexCount > EnemyNativeTrailRenderCapacity::VerticesPerSample)
                    {
                        AnmLoadedSprite *sprite = enemy->primaryAnmVm.loadedSprite;
                        float uvSpan = sprite->uvEndX - sprite->uvStartX;
                        float uvStep = uvSpan / (static_cast<int>(static_cast<unsigned int>(vertexCount) + 1u) /
                            EnemyNativeTrailRenderCapacity::VerticesPerSample - 1);
                        float uv = sprite->uvEndX + enemy->primaryAnmVm.uvScrollPos.x;
                        EnemyDrawVertex *vertices = enemy->trailVertices;
                        float previousAngle;

                        for (k = 0; k < enemy->trailHistoryLength;
                             k = static_cast<int>(
                                 static_cast<unsigned int>(k) +
                                 static_cast<unsigned int>(enemy->trailSampleStride)),
                             uv -= uvStep)
                        {
                            if (enemy->trailSamples[k].position00.x < -990.0f)
                                break;

                            float angle;
                            if (k == 0)
                            {
                                angle = enemy->trailSamples[0].angle;
                            }
                            else
                            {
                                angle = EnemyDrawInterpolateWrappedAngle(
                                    enemy->trailSamples[k - 1].angle,
                                    enemy->trailSamples[k].angle, 0.5f);
                            }

                            unsigned char taperFlag =
                                enemy->trailFlags & ENEMY_TRAIL_TAPER;
                            if (taperFlag != 0 && k > 0)
                            {
                                // Both indices survive the first absolute-value call in TH09.
                                int sampleStride = enemy->trailSampleStride;
                                int nextSample = static_cast<int>(
                                    static_cast<unsigned int>(k) +
                                    static_cast<unsigned int>(sampleStride));
                                if (nextSample < enemy->trailHistoryLength)
                                {
                                    // Preserve strict short-circuit sampling, including NaNs.
                                    if (static_cast<float>(AnmProjectionAbs(previousAngle - angle)) <
                                            0.00001f)
                                    {
                                        // Preserve the Float3/angle helper's float return,
                                        // then the distinct long-double difference lifetime.
                                        const float interpolated =
                                            EnemyDrawInterpolateWrappedAngle(
                                                enemy->trailSamples[nextSample - 1].angle,
                                                enemy->trailSamples[static_cast<unsigned int>(sampleStride)].angle,
                                                0.5f);
                                        long double delta = angle - interpolated;
                                        if (static_cast<float>(AnmProjectionAbs(
                                                static_cast<float>(delta))) < 0.00001f)
                                        {
                                            vertexCount -= EnemyNativeTrailRenderCapacity::VerticesPerSample;
                                            continue;
                                        }
                                    }
                                }
                            }

                            previousAngle = angle;
                            float sinAngle = EnemyDrawSin(angle);
                            float cosAngle = EnemyDrawCos(angle);
                            float halfCenter = 0.0f;
                            float halfWidth =
                                savedScale.y *
                                enemy->primaryAnmVm.loadedSprite->heightPx * 0.5f;
                            if (taperFlag != 0)
                            {
                                float taper = 1.0f -
                                    static_cast<float>(k) /
                                        static_cast<float>(enemy->trailHistoryLength);
                                halfCenter *= taper;
                                halfWidth *= taper;
                            }

                            vertices[1].diffuse = enemy->primaryAnmVm.color1;
                            vertices[0].diffuse = vertices[1].diffuse;
                            if ((enemy->trailFlags & ENEMY_TRAIL_FADE) != 0)
                            {
                                reinterpret_cast<unsigned char *>(&(vertices[1].diffuse))[3] =
                                    savedColor.a -
                                    savedColor.a * k /
                                        enemy->trailHistoryLength;
                                reinterpret_cast<unsigned char *>(&(vertices[0].diffuse))[3] =
                                    reinterpret_cast<unsigned char *>(&(vertices[1].diffuse))[3];
                            }

                            vertices[0].position00 = enemy->trailSamples[k].position00;
                            vertices[0].position00.x +=
                                cosAngle * halfCenter - sinAngle * halfWidth + 32.0f;
                            vertices[0].position00.y +=
                                sinAngle * halfCenter + cosAngle * halfWidth + 16.0f;
                            vertices[0].u = uv;
                            vertices[0].v =
                                enemy->primaryAnmVm.loadedSprite->uvStartY +
                                enemy->primaryAnmVm.uvScrollPos.y;
                            ++vertices;

                            vertices[0].position00 = enemy->trailSamples[k].position00;
                            vertices[0].position00.x +=
                                cosAngle * halfCenter + sinAngle * halfWidth + 32.0f;
                            vertices[0].position00.y +=
                                sinAngle * halfCenter - cosAngle * halfWidth + 16.0f;
                            vertices[0].u = uv;
                            vertices[0].v =
                                enemy->primaryAnmVm.loadedSprite->uvEndY +
                                enemy->primaryAnmVm.uvScrollPos.y;
                            ++vertices;
                        }

                        if (vertexCount > EnemyNativeTrailRenderCapacity::VerticesPerSample)
                            g_AnmManager->DrawVertices(
                                &enemy->primaryAnmVm,
                                reinterpret_cast<VertexTex1DiffuseXyzrhw *>(
                                    enemy->trailVertices),
                                vertexCount);
                    }
                }

                enemy->primaryAnmVm.scale.x = savedScale.x;
                enemy->primaryAnmVm.scale.y = savedScale.y;
                enemy->primaryAnmVm.color1 = savedColor.d3dColor;
            }

            if ((enemy->trailFlags & ENEMY_TRAIL_HIDE_HEAD) == 0 &&
                enemy->primaryFlagBits.hidePrimary05 == 0)
            {
                g_AnmManager->Draw2D(&enemy->primaryAnmVm);
            }

            for (int k = 1; k < EnemyNativeTrailRenderCapacity::SecondaryVmCount;
                 ++k,
                 ++vm)
            {
                if (vm->scriptIndex >= 0)
                {
                    if (vm->type != 0)
                        vm->SetZRotation(-enemy->movementAngle);

                    if (enemy->secondaryFlagBits.movement.extraAnmFixedOffset05 == 0)
                        vm->pos = reinterpret_cast<const Float3 &>(enemy->worldPosition) + vm->pos2;
                    else
                        vm->pos = reinterpret_cast<const Float3 &>(enemy->worldPosition) + enemy->primaryAnmVm.pos2;

                    vm->pos.z = 0.3f;
                    vm->pos.x = g_GameManager.TransformPopupX(vm->pos.x);
                    vm->pos.y = g_GameManager.TransformPopupY(vm->pos.y);
                    g_AnmManager->Draw2D(vm);
                }
            }

            enemy = enemy->nextInDrawGroup;
        }
    }

    return 1;
}

int __fastcall EnemyManager::OnDrawHighPrio(EnemyManager *enemyManager)
{
    g_Supervisor.ConfigureScreenViewport(enemyManager->sideIndex);
    return EnemyManagerDrawImpl(enemyManager, 0, EnemyNativeTrailRenderCapacity::DrawGroupCount / 2);
}

int __fastcall EnemyManager::OnDrawLowPrio(EnemyManager *enemyManager)
{
    g_Supervisor.ConfigureScreenViewport(enemyManager->sideIndex);
    return EnemyManagerDrawImpl(enemyManager, EnemyNativeTrailRenderCapacity::DrawGroupCount / 2, EnemyNativeTrailRenderCapacity::DrawGroupCount);
}

// --- Merged from src/EnemyManagerLookup.cpp ---

Enemy *EnemyManager::FindActiveEnemyBySideCategory(int sideCategory)
{
    Enemy *enemy = enemies;
    for (int i = 0; i < EnemyNativePoolCapacity::ActiveSlots; ++i, ++enemy)
    {
        int enemySideCategory = enemy->secondaryFlagBits.category.sideCategory10_11;
        if (enemySideCategory == sideCategory &&
            enemy->primaryFlagBits.active00 != 0)
        {
            return enemy;
        }
    }
    return NULL;
}

// --- Merged from src/EnemyManagerRelease.cpp ---

extern Chain g_Chain;

static int EnemyManagerReleaseCore(EnemyManager *manager)
{
    Enemy *enemy = &manager->enemies[0];
    int remaining = EnemyNativePoolCapacity::ActiveSlots;
    do
    {
        EnemyCoreReleaseChildEclBlocks(enemy);
        ++enemy;
        --remaining;
    } while (remaining != 0);

    g_AnmManager->ReleaseAnm(9);
    reinterpret_cast<EnemyEclManagerReleaseView *>(
        &manager->primaryEclManager)->ReleaseRawFile();
    reinterpret_cast<EnemyEclManagerReleaseView *>(
        &manager->opposingEclManager)->ReleaseRawFile();
    return 0;
}

void __fastcall ReleaseSubsystem4(void *object)
{
    EnemyManager *manager = static_cast<EnemyManager *>(object);
    if (manager != 0)
    {
        EnemyManagerReleaseCore(manager);
        g_Chain.Cut(manager->calcChain);
        g_Chain.Cut(manager->drawHighChain);
        g_Chain.Cut(manager->drawLowChain);
        operator delete(manager);
    }
}

extern RngRuntimeView g_ReplayRng;
extern unsigned char g_EnemySubroutineSchedule[256];

void EnemyManager::ResetForGameplayCleanup()
{
    Enemy *enemy = &enemies[0];
    int remaining = EnemyNativePoolCapacity::ActiveSlots;
    do
    {
        EnemyCoreReleaseChildEclBlocks(enemy);
        enemy->primaryFlagBits.active00 = 0;
        ++enemy;
        --remaining;
    } while (remaining != 0);

    if (sideIndex == 0)
    {
        for (int index = 0; index < 256; index++)
        {
            g_EnemySubroutineSchedule[index] = static_cast<unsigned char>(
                g_ReplayRng.GetRandomU32InRange(
                    primaryEclManager.GetSubroutineCount()));
            g_EnemySubroutineSchedule[index] |= static_cast<unsigned char>(
                g_ReplayRng.GetRandomU32InRange(2) << 7);
        }
    }

    scheduleIndex = 0;
    scheduledSubroutine =
        primaryEclManager.GetSubroutine(g_EnemySubroutineSchedule[0] & 0x7F);
    scheduleRuntime.timer0C = 200;
    scheduleRuntime.timer00 = 0;
}

// --- Merged from src/EnemyManagerSpawnEnemy.cpp ---

Enemy *EnemyManager::SpawnEnemy(
    short eclSubroutineId,
    EnemyFloat3 *position,
    int life,
    signed char defeatTokenType,
    int score,
    int *initialVariables,
    int useOpposingEclManager)
{
    EnemyManager *manager = this;
    Enemy *enemy = &manager->enemies[0];
    int enemyIndex;

    // This original 128-slot scan walks the real contiguous Enemy pool.
    // Both the signed index and native pointer advance by one record;
    // the loop bound prevents a signed-index overflow.
    for (enemyIndex = 0;
         enemyIndex < EnemyNativePoolCapacity::ActiveSlots;
         ++enemyIndex,
         ++enemy)
    {
        if (enemy->primaryFlagBits.active00 != 0)
            continue;

        *enemy = manager->spawnTemplate;
        enemy->sequenceIndex = enemyIndex;

        if (life >= 0)
            enemy->life = life;

        enemy->position = *position;

        if (useOpposingEclManager == 0)
        {
            manager->primaryEclManager.InitializeSubroutine(
                &enemy->mainContext,
                eclSubroutineId);
            memcpy(
                &enemy->mainContext.intVariables1C[0],
                initialVariables,
                0x78);
            if (manager->primaryEclManager.RunEcl(
                    enemy) == -1)
            {
                enemy->primaryFlagBits.active00 = 0;
                enemyIndex = EnemyNativePoolCapacity::FailureSentinelIndex;
                break;
            }
        }
        else
        {
            manager->opposingEclManager.InitializeSubroutine(
                &enemy->mainContext,
                eclSubroutineId);
            memcpy(
                &enemy->mainContext.intVariables1C[0],
                initialVariables,
                0x78);
            if (manager->opposingEclManager.RunEcl(
                    enemy) == -1)
            {
                enemy->primaryFlagBits.active00 = 0;
                enemyIndex = EnemyNativePoolCapacity::FailureSentinelIndex;
                break;
            }
        }

        enemy->displayColor = enemy->primaryAnmVm.color1;
        enemy->defeatTokenType = defeatTokenType;

        if (life >= 0)
            enemy->life = life;
        if (score >= 0)
            enemy->score = score;

        enemy->maxLife = enemy->life;
        enemy->phaseStartingLife = enemy->life;
        break;
    }

    manager->spawnFailure = enemyIndex == EnemyNativePoolCapacity::FailureSentinelIndex;
    return enemy;
}

// --- Merged from src/EnemyManagerSpawnOpposingEcl.cpp ---

Enemy *EnemyManager::SpawnEnemyUsingOpposingEcl(
    int eclSubroutineId,
    EnemyFloat3 *position,
    int life,
    int defeatTokenType,
    int score,
    int *initialVariables)
{
    return this->SpawnEnemy(
        static_cast<short>(eclSubroutineId),
        position,
        life,
        static_cast<signed char>(defeatTokenType),
        score,
        initialVariables,
        1);
}

// --- Merged from src/EnemyManagerSpawnRecord.cpp ---

void *EnemyManagerCardAttackSpawnView::SpawnEnemyRecord(
    int subroutine,
    CardAttackSpawnPosition *position,
    int life,
    char defeatTokenType,
    int score,
    int mirrorMovementX,
    int useOpposingEclManager)
{
    EnemyManager *manager = static_cast<EnemyManager *>(this);
    int enemyIndex;
    Enemy *enemy;

    enemy = &manager->enemies[0];
    // This original 128-slot scan walks the real contiguous Enemy pool.
    // Both the signed index and native pointer advance by one record;
    // the loop bound prevents a signed-index overflow.
    for (enemyIndex = 0;
         enemyIndex < EnemyNativePoolCapacity::ActiveSlots;
         ++enemyIndex,
         ++enemy)
    {
        if (enemy->primaryFlagBits.active00 != 0)
            continue;

        *enemy = manager->spawnTemplate;
        enemy->sequenceIndex = enemyIndex;
        enemy->primaryFlagBits.mirrorMovementX15 = mirrorMovementX;

        if (life >= 0)
            enemy->life = life;

        enemy->position = *reinterpret_cast<EnemyFloat3 *>(position);
        if (mirrorMovementX)
            enemy->position.x = -enemy->position.x;

        if (useOpposingEclManager == 0)
        {
            manager->primaryEclManager.InitializeSubroutine(
                &enemy->mainContext,
                subroutine);
            if (manager->primaryEclManager.RunEcl(
                    enemy) == -1)
            {
                enemy->primaryFlagBits.active00 = 0;
                enemyIndex = EnemyNativePoolCapacity::FailureSentinelIndex;
                break;
            }
        }
        else
        {
            manager->opposingEclManager.InitializeSubroutine(
                &enemy->mainContext,
                subroutine);
            if (manager->opposingEclManager.RunEcl(
                    enemy) == -1)
            {
                enemy->primaryFlagBits.active00 = 0;
                enemyIndex = EnemyNativePoolCapacity::FailureSentinelIndex;
                break;
            }
        }

        enemy->displayColor = enemy->primaryAnmVm.color1;
        enemy->defeatTokenType = defeatTokenType;
        if (score >= 0)
            enemy->score = score;
        enemy->maxLife = enemy->life;
        enemy->phaseStartingLife = enemy->life;
        break;
    }

    manager->spawnFailure = enemyIndex == EnemyNativePoolCapacity::FailureSentinelIndex;
    return enemy;
}

// --- Merged from src/EnemyManagerUpdate.cpp ---

// Target-facing death/reward dispatcher called by EnemyManager::OnUpdate.

extern RngRuntimeView g_ReplayRng;

void Enemy::HandleDeathRewards(int hitKind)
{
    // Circle scale and the later defeat increment use the same scalar workspace.
    float rewardScalar;

    if (hitKind != 0)
        reinterpret_cast<PlayerOwnerState *>(
            &this->manager->sideState->rewardPlayer->rewardAttack)
            ->PrepareReset();

    if ((this->secondaryFlags & 0x2000) != 0)
    {
        EnemyFloat3 *worldPosition = &this->worldPosition;
        g_SoundPlayer.PlaySoundPositionedByIdx(SOUND_BOSS_DEATH, worldPosition->x);
        reinterpret_cast<PlayerOwnerState *>(
            &this->manager->sideState->rewardPlayer->rewardAttack)
            ->ApplyRewardWithStateAdvance(
                reinterpret_cast<PlayerPosition *>(worldPosition), 400, 0, 300, 1000);
        reinterpret_cast<Player *>(
            this->manager->sideState->rewardPlayer)
            ->SpawnRewardTailState(
                static_cast<int>(this->defeatTokenType),
                reinterpret_cast<PlayerPosition *>(&this->position));
        return;
    }

    if ((this->secondaryFlags & 0x0C00) != 0)
    {
        g_SoundPlayer.PlaySoundPositionedByIdx(SOUND_BOSS_DEATH, this->worldPosition.x);
        reinterpret_cast<Player *>(
            this->manager->sideState->rewardPlayer)
            ->SpawnRewardTailState(
                g_ReplayRng.GetRandomU16InRange(4),
                reinterpret_cast<PlayerPosition *>(&this->position));
    }

    EnemyFloat3 *worldPosition = &this->worldPosition;
    g_SoundPlayer.PlaySoundPositionedByIdx(
        this->sequenceIndex % 2 + 2, worldPosition->x);

    // Script-controlled signed deathEffectVariant chooses three original
    // effect/region IDs. Retail adds +20/+8 with native i386 DWORD wrap,
    // including possible negative configuration/script values.
    if ((this->secondaryFlags & 0x01C0) != 0 && hitKind != 0 &&
        (this->secondaryFlags & 0x1000) == 0)
    {
        this->manager->sideState->effectManager->SpawnEffect(
            TH09_EFFECT_ENEMY_DEATH_BURST,
            reinterpret_cast<EffectFloat3 *>(worldPosition),
            1,
            static_cast<unsigned int>(-1));
    }
    else
    {
        this->manager->sideState->effectManager->SpawnEffect(
            static_cast<int>(
                static_cast<unsigned int>(this->deathEffectVariant0) + 20u),
            reinterpret_cast<EffectFloat3 *>(worldPosition),
            1,
            static_cast<unsigned int>(-1));

        if ((this->secondaryFlags & 0x01C0) == 0)
        {
            if (this->deathEffectVariant0 == 0)
                rewardScalar = 5.0f;
            else if (this->deathEffectVariant0 == 1)
                rewardScalar = 5.5f;
            else if (this->deathEffectVariant0 == 2)
                rewardScalar = 6.0f;
            else
                rewardScalar = 6.25f;
            this->manager->sideState->playerLifecycle->CreateCircleType2(
                reinterpret_cast<const PlayerRegionPointView *>(worldPosition),
                32.0f,
                rewardScalar,
                3,
                static_cast<int>(
                    static_cast<unsigned int>(this->deathEffectVariant0) + 8u),
                4);
        }
        else
        {
            if (this->deathEffectVariant0 == 0)
                rewardScalar = 5.0f;
            else if (this->deathEffectVariant0 == 1)
                rewardScalar = 5.5f;
            else if (this->deathEffectVariant0 == 2)
                rewardScalar = 6.0f;
            else
                rewardScalar = 6.25f;
            this->manager->sideState->playerLifecycle->CreateCircleType2(
                reinterpret_cast<const PlayerRegionPointView *>(worldPosition),
                32.0f,
                rewardScalar,
                2,
                static_cast<int>(
                    static_cast<unsigned int>(this->deathEffectVariant0) + 8u),
                4);
        }
    }

    unsigned int rewardTier = (this->secondaryFlags >> 6) & 7;
    int count;
    if (rewardTier == 0)
        count = 4;
    else if (rewardTier == 1)
        count = 10;
    else if (rewardTier == 2)
        count = 20;
    else if (rewardTier == 3)
        count = 30;
    else
        count = 50;

    EnemyRewardPlayerView *player = this->manager->sideState->rewardPlayer;
    // The native reward math uses modulo-32 arithmetic for negative levels
    // too; preserve those bits without C++ signed-overflow behavior.
    int interval = player->rewardAttack.rewardLevel > 10
        ? 60 : static_cast<int>(
            static_cast<unsigned int>(player->rewardAttack.rewardLevel) * 3u + 30u);
    int spread;
    if (((this->secondaryFlags >> 6) & 7u) != 0)
        spread = 0;
    else if (player->rewardAttack.rewardLevel > 24)
        spread = 28;
    else
        // Retail adds four to the signed reward level as an i386 DWORD.
        // This branch also accepts negative levels, so preserve wraparound.
        spread = static_cast<int>(
            static_cast<unsigned int>(player->rewardAttack.rewardLevel) + 4u);

    int value;
    if (((this->secondaryFlags >> 6) & 7u) == 0)
        value = player->rewardAttack.rewardLevel > 100
            ? 3000 : static_cast<int>(
                  static_cast<unsigned int>(player->rewardAttack.rewardLevel) * 30u + 10u);
    else
        value = player->rewardAttack.rewardLevel > 50
            ? 11000 : static_cast<int>(
                  (static_cast<unsigned int>(player->rewardAttack.rewardLevel) + 5u) * 200u);
    if (hitKind != 0)
        value = static_cast<int>(static_cast<unsigned int>(value) * 2u);

    reinterpret_cast<PlayerOwnerState *>(&player->rewardAttack)
        ->ApplyRewardWithStateAdvance(
            reinterpret_cast<PlayerPosition *>(worldPosition),
            interval, spread, count, value);
    // The reward wrapper advances state38. Reacquire both the Player and level.
    player = this->manager->sideState->rewardPlayer;
    int rewardLevel = player->rewardAttack.rewardLevel;

    rewardScalar = rewardLevel > 128
        ? 2.0f
        : static_cast<float>(rewardLevel) * 0.0078125f + 1.0f;
    reinterpret_cast<Player *>(player)->AddRespawnResource(rewardScalar);

    rewardTier = (this->secondaryFlags >> 6) & 7;
    if (rewardTier == 0 || rewardTier >= 3 || hitKind >= 2)
        return;
    // Retain this owner across popup-coordinate conversion, as the target does.
    EnemyManager *manager = this->manager;
    if (manager->opposingSideState->enemyManager
            ->rewardEnemyCount >= 25)
        return;

    EnemyFloat3 effectPosition;
    effectPosition.x = g_GameManager.TransformPopupX(this->position.x);
    effectPosition.y = g_GameManager.TransformPopupY(this->position.y);
    effectPosition.z = 0.0f;

    // Select the other side with the original i386 DWORD subtraction.
    g_Supervisor.SelectSide(static_cast<int>(
        1u - static_cast<unsigned int>(manager->sideIndex)));

    EnemyFloat3 velocity;
    velocity.x = g_ReplayRng.GetRandomF32SignedInRange(
        g_GameManager.playfieldWidth * 0.5f - 8.0f);
    velocity.y = g_ReplayRng.GetRandomF32InRange(128.0f);
    velocity.z = 0.0f;

    Effect *effect = g_GameManager.sharedEffectManager->SpawnEffectWithVelocity(
        static_cast<int>(static_cast<unsigned int>(
            this->manager->sideIndex) + 3u),
        reinterpret_cast<EffectFloat3 *>(&effectPosition),
        reinterpret_cast<EffectFloat3 *>(&velocity),
        1,
        static_cast<unsigned int>(-1));

    g_Supervisor.SelectSide(this->manager->sideIndex);

    unsigned int effectTier = (this->secondaryFlags >> 6) & 7;
    effect->reward.tier =
        static_cast<unsigned short>(effectTier > 2 ? 2 : effectTier);
    effectTier = ((this->secondaryFlags >> 6) & 7) + 1;
    effect->reward.tierLimit =
        static_cast<unsigned short>(effectTier > 3 ? 3 : effectTier);
    effect->reward.angularStep =
        g_ReplayRng.GetRandomF32InRange(0.5f) * 0.016666668f;
    effect->reward.side =
        static_cast<unsigned short>(this->manager->sideIndex);
}
