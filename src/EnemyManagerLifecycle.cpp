#include "EnemyManager.hpp"

#include "Chain.hpp"
#include "ZunMemory.hpp"
#include "RngRuntimeLeaves.hpp"

#include <new>

extern Chain g_Chain;

EnemyManagerView *__fastcall EnemyManagerView::Create(int sideIndex)
{
    EnemyManagerView *enemyManager = static_cast<EnemyManagerView *>(
        g_ZunMemory.AddToRegistry(new EnemyManagerView, sizeof(EnemyManagerView),
                                  const_cast<char *>("EnemyCtrlInf")));

    enemyManager->Initialize();
    enemyManager->sideState = reinterpret_cast<EnemySideStateView *>(
        &g_GameManager.sides[sideIndex]);
    enemyManager->sideIndex = sideIndex;
    enemyManager->opposingSideState = reinterpret_cast<EnemySideStateView *>(
        &g_GameManager.sides[1 - sideIndex]);

    enemyManager->calcChain =
        g_Chain.CreateElem(reinterpret_cast<ChainCallback>(EnemyManagerView::OnUpdate));
    enemyManager->calcChain->arg = enemyManager;
    enemyManager->calcChain->addedCallback =
        reinterpret_cast<ChainLifetimeCallback>(EnemyManagerView::AddedCallback);
    if (g_Chain.AddToCalcChain(enemyManager->calcChain, sideIndex + 10) != 0)
        return NULL;

    enemyManager->drawHighChain =
        g_Chain.CreateElem(reinterpret_cast<ChainCallback>(EnemyManagerView::OnDrawHighPrio));
    enemyManager->drawHighChain->arg = enemyManager;
    g_Chain.AddToDrawChain(enemyManager->drawHighChain, sideIndex + 10);

    enemyManager->drawLowChain =
        g_Chain.CreateElem(reinterpret_cast<ChainCallback>(EnemyManagerView::OnDrawLowPrio));
    enemyManager->drawLowChain->arg = enemyManager;
    g_Chain.AddToDrawChain(enemyManager->drawLowChain, sideIndex + 17);

    return enemyManager;
}

#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "ZunTimer.hpp"

#include <string.h>

extern const char *g_PlayerResourcePaths[][6];
extern RngRuntimeView g_ReplayRng;
extern unsigned char g_EnemySubroutineSchedule[256];

Th09EclInterpolationSlotView::Th09EclInterpolationSlotView()
{
}

Th09EclContextView::Th09EclContextView()
{
}

EnemyBulletDescriptorView::EnemyBulletDescriptorView()
{
    memset(this, 0, sizeof(*this));
    transformSound = -1;
}

EnemyView::EnemyView()
{
}

EnemyEclTimelineStateView::EnemyEclTimelineStateView()
{
}

EnemyEclManagerView::EnemyEclManagerView()
{
}

EnemyScheduleRuntimeView::EnemyScheduleRuntimeView()
{
}

EnemyManagerView::EnemyManagerView()
{
    Initialize();
}

void EnemyManagerView::Initialize()
{
    int i;

    memset(this, 0, sizeof(*this));
    for (i = 0; i < 4; ++i)
        this->timelineEventSlots[i] = -1;

    EnemyView *enemy = &this->spawnTemplate;
    memset(enemy, 0, sizeof(*enemy));
    enemy->manager = this;
    for (i = 0; i < 2; ++i)
        enemy->secondaryVms[i].scriptIndex = -1;
    for (i = 0; i < 96; ++i)
        enemy->trailSamples[i].position00.x = -999.0f;

    enemy->primaryFlagBits.active00 = 1;
    enemy->bossTimer = 0;

    enemy->primaryFlagBits.hasBeenInBounds21 = 0;
    unsigned int movementFlags = enemy->primaryFlags;

    reinterpret_cast<Float3 &>(enemy->hitboxDimensions) = Float3(24.0f, 24.0f, 24.0f);
    reinterpret_cast<Float3 &>(enemy->velocity) = Float3(0.0f, 0.0f, 0.0f);
    enemy->angularVelocity = 0.0f;
    enemy->movementAngle = 0.0f;
    enemy->acceleration = 0.0f;
    enemy->speed = 0.0f;

    movementFlags &= ~0x0000C602u;
    enemy->primaryFlags = movementFlags;
    enemy->activeCallDepth = 0;
    enemy->life = 1;
    enemy->score = 100;
    enemy->deathEffectVariant0 = 0;
    enemy->deathEffectVariant1 = 0;
    enemy->deathEffectVariant2 = 0;
    enemy->shootIntervalFrames = 0;
    enemy->shootIntervalTimer = 0;
    reinterpret_cast<Float3 &>(enemy->shootOffset) = Float3(0.0f, 0.0f, 0.0f);

    unsigned int animationFlags =
        enemy->primaryFlags & ~0x000F0090u;
    enemy->moveLeftAnm = -1;
    enemy->moveRightAnm = -1;
    enemy->idleInitialAnm = -1;
    enemy->deathCallbackSubId = -1;
    enemy->attachedEffectState.count = 0;
    enemy->pendingSubroutineId = -1;
    animationFlags |= 0x0000004Cu;
    enemy->primaryFlags = animationFlags;
    for (i = 0; i < 4; ++i)
        enemy->lifeCallbackThresholds[i] = -1;
    enemy->timerCallbackThreshold = -1;
    enemy->selectedLaserSlot = 0;
    enemy->damageFlashTimer = 0;
    enemy->primaryFlagBits.anmRotation22 = 0;

    enemy->bulletRankSpeedLow = -0.15f;
    enemy->bulletRankSpeedHigh = 0.15f;
    enemy->bulletDescriptor.spawnSound = 7;
    enemy->bulletDescriptor.transformSound = 25;
    enemy->minimumPlayerDistanceSquared = 1024.0f;
}

int __fastcall EnemyManagerView::AddedCallback(EnemyManagerView *enemyManager)
{
    {
        AnmManager *manager = g_AnmManager;
        AnmLoaded *loaded = manager->GetAnm(9);

        if (loaded->rawData04 == NULL)
        {
            int currentStage = g_GameManager.valueF4;
            if (currentStage == 0 || currentStage == 3 || currentStage == 7)
            {
                enemyManager->enemyAnm =
                    manager->PreloadAnm(9, "enemy1.anm");
                if (enemyManager->enemyAnm == NULL)
                    return -1;
            }
            else if (currentStage == 12 || currentStage == 15)
            {
                enemyManager->enemyAnm =
                    manager->PreloadAnm(9, "enemy13.anm");
                if (enemyManager->enemyAnm == NULL)
                    return -1;
            }
            else
            {
                enemyManager->enemyAnm =
                    manager->PreloadAnm(9, "enemy.anm");
                if (enemyManager->enemyAnm == NULL)
                    return -1;
            }
        }
        else
        {
            enemyManager->enemyAnm = loaded;
        }
    }

    enemyManager->opposingEnemyAnm =
        g_AnmManager->GetAnm(6 - enemyManager->sideIndex);

    EnemyEclManagerView *primary = &enemyManager->primaryEclManager;
    memset(primary, 0, sizeof(*primary));
    if (primary->Load(const_cast<char *>("enemy.ecl")) != 0)
        return -1;

    if (enemyManager->opposingEclManager.Load(
            const_cast<char *>(g_PlayerResourcePaths[
                enemyManager->opposingSideState->characterId][2])) != 0)
        return -1;

    if (enemyManager->sideIndex == 0)
    {
        int index;
        for (index = 0; index < 256; index++)
        {
            g_EnemySubroutineSchedule[index] = static_cast<unsigned char>(
                g_ReplayRng.GetRandomU32InRange(
                    enemyManager->primaryEclManager.GetSubroutineCount()));
            g_EnemySubroutineSchedule[index] |= static_cast<unsigned char>(
                g_ReplayRng.GetRandomU32InRange(2) << 7);
        }
    }

    enemyManager->selfPointer = enemyManager;
    unsigned char scheduleEntry =
        g_EnemySubroutineSchedule[enemyManager->scheduleIndex++];
    enemyManager->scheduledSubroutine =
        enemyManager->primaryEclManager.GetSubroutine(scheduleEntry & 0x7F);
    enemyManager->scheduleRuntime.timer0C = 200;
    enemyManager->specialAttackThreshold =
        enemyManager->sideState->characterId == 5 ? 200 : 160;
    return 0;
}
