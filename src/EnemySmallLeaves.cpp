#include "EnemyManager.hpp"

int EnemyEclManagerView::GetSubroutineCount()
{
    return rawFile->subroutineCount;
}

// The decoded ECL file owns a real, contiguous table of subroutine pointers.
// VC7.1 scales the signed native index by the pointer stride directly.
void *EnemyEclManagerView::GetSubroutine(int index)
{
    return rawFile->resolvedSubroutines[index];
}

void EnemyView::ResetBulletRankInfluence()
{
    bulletRankSpeedLow = -0.5f;
    bulletRankSpeedHigh = 0.5f;
    bulletRankCount1Low = 0;
    bulletRankCount1High = 0;
    bulletRankCount2Low = 0;
    bulletRankCount2High = 0;
}
