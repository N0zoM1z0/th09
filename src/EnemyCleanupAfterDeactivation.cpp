#include "EnemyManager.hpp"
#include "EnemyChildEclBlocks.hpp"
#include "PlayerEnemyTrackingNative.hpp"

#include <stddef.h>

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
