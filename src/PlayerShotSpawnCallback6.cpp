#include "PlayerShotInitializeView.hpp"
#include "EffectManager.hpp"

struct PlayerShotSpawn6DescriptorView;
struct PlayerShotSpawn6ShotView;
struct PlayerShotSpawn6PlayerView;

int __fastcall PlayerShotSpawnCallbackType6(
    PlayerShotSpawn6PlayerView *player,
    PlayerShotSpawn6ShotView *shot,
    int value,
    PlayerShotSpawn6DescriptorView *entry)
{
    PlayerShtDescriptor *nativeEntry =
        reinterpret_cast<PlayerShtDescriptor *>(entry);
    if (value == nativeEntry->fireInterval)
    {
        PlayerShot *nativeShot =
            reinterpret_cast<PlayerShot *>(shot);
        reinterpret_cast<Player *>(player)->InitializeShot(
            nativeShot, nativeEntry);
        EffectFixedSlotManagerView *effectManager =
            reinterpret_cast<EffectFixedSlotManagerView *>(
                reinterpret_cast<Player *>(player)
                    ->sideState->effectManager);
        reinterpret_cast<EffectFloat3 &>(nativeShot->position) =
            reinterpret_cast<Effect *>(
                effectManager->GetFixedSlotEffect(5))->position;
        nativeShot->angle = -1.5707964f;
        nativeShot->velocity.x = 0.0f;
        nativeShot->velocity.y = -nativeEntry->speed;
        return 1;
    }
    return 0;
}
