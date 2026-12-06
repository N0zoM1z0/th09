#include "PlayerShotInitializeView.hpp"
#include "EffectManager.hpp"
struct PlayerShotSpawnPlayerView;
struct PlayerShotSpawnShotView;
struct PlayerShotSpawnDescriptorView;

int __fastcall PlayerShotSpawnCallbackType2(
    PlayerShotSpawnPlayerView *player,
    PlayerShotSpawnShotView *shot,
    int value,
    PlayerShotSpawnDescriptorView *entry)
{
    PlayerShtDescriptor *nativeEntry =
        reinterpret_cast<PlayerShtDescriptor *>(entry);
    if (value == nativeEntry->fireInterval)
    {
        PlayerShot *nativeShot =
            reinterpret_cast<PlayerShot *>(shot);
        reinterpret_cast<Player *>(player)->InitializeShot(
            nativeShot, nativeEntry);
        nativeShot->velocity.x = 0.0f;
        nativeShot->velocity.y = 0.0f;
        nativeShot->angle = nativeEntry->angle;
        return 1;
    }

    return 0;
}

int __fastcall PlayerShotSpawnCallbackType4(
    PlayerShotSpawnPlayerView *player,
    PlayerShotSpawnShotView *,
    int value,
    PlayerShotSpawnDescriptorView *entry)
{
    Player *nativePlayer =
        reinterpret_cast<Player *>(player);
    if (value == reinterpret_cast<PlayerShtDescriptor *>(entry)->fireInterval)
    {
        nativePlayer->sideState->effectManager->SpawnEffectInFixedSlot(
            TH09_EFFECT_PLAYER_SHOT_SPAWN,
            reinterpret_cast<const EffectFloat3 *>(&nativePlayer->position),
            5,
            static_cast<unsigned int>(-1));
    }
    return 0;
}

int __fastcall PlayerShotSpawnCallbackType5(
    PlayerShotSpawnPlayerView *player,
    PlayerShotSpawnShotView *shot,
    int value,
    PlayerShotSpawnDescriptorView *entry)
{
    Player *nativePlayer =
        reinterpret_cast<Player *>(player);
    EffectFixedSlotManagerView *effectManager =
        reinterpret_cast<EffectFixedSlotManagerView *>(
            nativePlayer->sideState->effectManager);
    Effect *effect = reinterpret_cast<Effect *>(
        effectManager->GetFixedSlotEffect(5));

    if (effect->active == 0 &&
        value == reinterpret_cast<PlayerShtDescriptor *>(entry)->fireInterval)
    {
        nativePlayer->InitializeShot(
            reinterpret_cast<PlayerShot *>(shot),
            reinterpret_cast<PlayerShtDescriptor *>(entry));
        return 1;
    }

    return 0;
}
