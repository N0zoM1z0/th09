#include "EnemyManager.hpp"
#include "EnemyNativePoolCapacity.hpp"

EnemyView *EnemyManagerView::FindActiveEnemyBySideCategory(int sideCategory)
{
    EnemyView *enemy = enemies;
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
