#include "EnemyManager.hpp"
#include "EnemyNativePoolCapacity.hpp"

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
