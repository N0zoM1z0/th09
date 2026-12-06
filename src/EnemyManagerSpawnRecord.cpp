#include "EnemyManagerCardAttackSpawn.hpp"
#include "EnemyManager.hpp"
#include "EnemyNativePoolCapacity.hpp"

void *EnemyManagerCardAttackSpawnView::SpawnEnemyRecord(
    int subroutine,
    CardAttackSpawnPosition *position,
    int life,
    char defeatTokenType,
    int score,
    int mirrorMovementX,
    int useOpposingEclManager)
{
    EnemyManagerView *manager = static_cast<EnemyManagerView *>(this);
    int enemyIndex;
    EnemyView *enemy;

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
