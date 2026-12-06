#include "EnemyEclRawFileView.hpp"
#include "ZunMemory.hpp"

extern ZunMemory g_ZunMemory;

void EnemyEclManagerReleaseView::ReleaseRawFile()
{
    if (rawFile != 0)
        g_ZunMemory.Free(rawFile);
    rawFile = 0;
}
