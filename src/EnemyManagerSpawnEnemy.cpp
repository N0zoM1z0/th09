#include "EnemyManager.hpp"
#include "EnemyNativePoolCapacity.hpp"

#include <string.h>

EnemyView *EnemyManagerView::SpawnEnemy(
    short eclSubroutineId,
    EnemyFloat3 *position,
    int life,
    signed char defeatTokenType,
    int score,
    int *initialVariables,
    int useOpposingEclManager)
{
    EnemyManagerView *manager = this;
    EnemyView *enemy = &manager->enemies[0];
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
