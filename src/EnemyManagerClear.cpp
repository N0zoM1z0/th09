#include "AsciiManager.hpp"
#include "EnemyNativePoolCapacity.hpp"
#include "EclRunRemote.inl"
#include "EclRunState.inl"

#include <stddef.h>

extern AsciiManager g_AsciiManager;

// The ABI owner is still provisional, but both manager and its 129 Enemy
// records use the independently established native allocations.  A mismatch
// between ECL and native field coordinates must fail this source build.
typedef char EnemyClearNativeLayout[
    (sizeof(EnemyManagerView) == sizeof(EnemyManagerCoreView) &&
     sizeof(EnemyView) == 0x5430 &&
     offsetof(EnemyManagerView, enemies) ==
         offsetof(EnemyManagerCoreView, enemies) &&
     offsetof(EnemyManagerView, sideIndex) ==
         offsetof(EnemyManagerCoreView, sideIndex) &&
     sizeof(((EnemyManagerView *)0)->enemies) ==
         sizeof(((EnemyManagerCoreView *)0)->enemies) &&
     offsetof(EnemyView, trailSamples) == 0x33E8 &&
     offsetof(EnemyView, deathCallbackSubId) == 0x2D2E) ? 1 : -1];

int EnemyManagerCoreView::KillAllNonBossEnemies(
    int transitionValue, int startingValue)
{
    EnemyManagerView *manager = static_cast<EnemyManagerView *>(this);
    int totalValue = startingValue;
    int popupValue = 2000;
    EnemyView *enemy = manager->enemies;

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
                    EnemyTrailSampleView *sample =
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
