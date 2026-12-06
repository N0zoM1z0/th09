#include "EnemyManager.hpp"
#include "EnemyNativePoolCapacity.hpp"
#include "EnemyChildEclBlocks.hpp"

#include "AnmManager.hpp"
#include "Chain.hpp"
#include "RngRuntimeLeaves.hpp"

#include <new>
#include <stdlib.h>

extern Chain g_Chain;

static int EnemyManagerReleaseCore(EnemyManagerView *manager)
{
    EnemyView *enemy = &manager->enemies[0];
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
    EnemyManagerView *manager = static_cast<EnemyManagerView *>(object);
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

void EnemyManagerView::ResetForGameplayCleanup()
{
    EnemyView *enemy = &enemies[0];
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
