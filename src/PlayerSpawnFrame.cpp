#include "PlayerSpawnFrameView.hpp"
#include "PlayerShotInitializeView.hpp"

int __fastcall PlayerSpawnFrameView::SpawnShotWhenFrameMatches(
    PlayerShotInitShotView *shot,
    int value,
    PlayerShotInitDescriptorView *entry)
{
    PlayerShot *nativeShot =
        reinterpret_cast<PlayerShot *>(shot);
    PlayerShtDescriptor *nativeEntry =
        reinterpret_cast<PlayerShtDescriptor *>(entry);
    if (value == nativeEntry->fireInterval)
    {
        reinterpret_cast<Player *>(this)->InitializeShot(
            nativeShot, nativeEntry);
        return 1;
    }
    return 0;
}
