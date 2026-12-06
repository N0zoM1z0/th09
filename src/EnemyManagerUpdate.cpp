#include "EnemyManager.hpp"
#include "PlayerLifecycleView.hpp"
#include "AsciiGameManagerView.hpp"
#include "PlayerCollisionRegionCreate.hpp"
#include "RngRuntimeLeaves.hpp"
#include "SoundPlayer.hpp"
#include "Supervisor.hpp"

// Target-facing death/reward dispatcher called by EnemyManager::OnUpdate.

extern RngRuntimeView g_ReplayRng;

void EnemyView::HandleDeathRewards(int hitKind)
{
    // Circle scale and the later defeat increment use the same scalar workspace.
    float rewardScalar;

    if (hitKind != 0)
        reinterpret_cast<PlayerOwnerStateView *>(
            &this->manager->sideState->rewardPlayer->rewardAttack)
            ->PrepareReset();

    if ((this->secondaryFlags & 0x2000) != 0)
    {
        EnemyFloat3 *worldPosition = &this->worldPosition;
        g_SoundPlayer.PlaySoundPositionedByIdx(SOUND_BOSS_DEATH, worldPosition->x);
        reinterpret_cast<PlayerOwnerStateView *>(
            &this->manager->sideState->rewardPlayer->rewardAttack)
            ->ApplyRewardWithStateAdvance(
                reinterpret_cast<PlayerPositionView *>(worldPosition), 400, 0, 300, 1000);
        reinterpret_cast<PlayerLifecycleView *>(
            this->manager->sideState->rewardPlayer)
            ->SpawnRewardTailState(
                static_cast<int>(this->defeatTokenType),
                reinterpret_cast<PlayerPositionView *>(&this->position));
        return;
    }

    if ((this->secondaryFlags & 0x0C00) != 0)
    {
        g_SoundPlayer.PlaySoundPositionedByIdx(SOUND_BOSS_DEATH, this->worldPosition.x);
        reinterpret_cast<PlayerLifecycleView *>(
            this->manager->sideState->rewardPlayer)
            ->SpawnRewardTailState(
                g_ReplayRng.GetRandomU16InRange(4),
                reinterpret_cast<PlayerPositionView *>(&this->position));
    }

    EnemyFloat3 *worldPosition = &this->worldPosition;
    g_SoundPlayer.PlaySoundPositionedByIdx(
        this->sequenceIndex % 2 + 2, worldPosition->x);

    // Script-controlled signed deathEffectVariant chooses three original
    // effect/region IDs. Retail adds +20/+8 with native i386 DWORD wrap,
    // including possible negative configuration/script values.
    if ((this->secondaryFlags & 0x01C0) != 0 && hitKind != 0 &&
        (this->secondaryFlags & 0x1000) == 0)
    {
        this->manager->sideState->effectManager->SpawnEffect(
            TH09_EFFECT_ENEMY_DEATH_BURST,
            reinterpret_cast<EffectFloat3 *>(worldPosition),
            1,
            static_cast<unsigned int>(-1));
    }
    else
    {
        this->manager->sideState->effectManager->SpawnEffect(
            static_cast<int>(
                static_cast<unsigned int>(this->deathEffectVariant0) + 20u),
            reinterpret_cast<EffectFloat3 *>(worldPosition),
            1,
            static_cast<unsigned int>(-1));

        if ((this->secondaryFlags & 0x01C0) == 0)
        {
            if (this->deathEffectVariant0 == 0)
                rewardScalar = 5.0f;
            else if (this->deathEffectVariant0 == 1)
                rewardScalar = 5.5f;
            else if (this->deathEffectVariant0 == 2)
                rewardScalar = 6.0f;
            else
                rewardScalar = 6.25f;
            this->manager->sideState->playerLifecycle->CreateCircleType2(
                reinterpret_cast<const PlayerRegionPointView *>(worldPosition),
                32.0f,
                rewardScalar,
                3,
                static_cast<int>(
                    static_cast<unsigned int>(this->deathEffectVariant0) + 8u),
                4);
        }
        else
        {
            if (this->deathEffectVariant0 == 0)
                rewardScalar = 5.0f;
            else if (this->deathEffectVariant0 == 1)
                rewardScalar = 5.5f;
            else if (this->deathEffectVariant0 == 2)
                rewardScalar = 6.0f;
            else
                rewardScalar = 6.25f;
            this->manager->sideState->playerLifecycle->CreateCircleType2(
                reinterpret_cast<const PlayerRegionPointView *>(worldPosition),
                32.0f,
                rewardScalar,
                2,
                static_cast<int>(
                    static_cast<unsigned int>(this->deathEffectVariant0) + 8u),
                4);
        }
    }

    unsigned int rewardTier = (this->secondaryFlags >> 6) & 7;
    int count;
    if (rewardTier == 0)
        count = 4;
    else if (rewardTier == 1)
        count = 10;
    else if (rewardTier == 2)
        count = 20;
    else if (rewardTier == 3)
        count = 30;
    else
        count = 50;

    EnemyRewardPlayerView *player = this->manager->sideState->rewardPlayer;
    // The native reward math uses modulo-32 arithmetic for negative levels
    // too; preserve those bits without C++ signed-overflow behavior.
    int interval = player->rewardAttack.rewardLevel > 10
        ? 60 : static_cast<int>(
            static_cast<unsigned int>(player->rewardAttack.rewardLevel) * 3u + 30u);
    int spread;
    if (((this->secondaryFlags >> 6) & 7u) != 0)
        spread = 0;
    else if (player->rewardAttack.rewardLevel > 24)
        spread = 28;
    else
        // Retail adds four to the signed reward level as an i386 DWORD.
        // This branch also accepts negative levels, so preserve wraparound.
        spread = static_cast<int>(
            static_cast<unsigned int>(player->rewardAttack.rewardLevel) + 4u);

    int value;
    if (((this->secondaryFlags >> 6) & 7u) == 0)
        value = player->rewardAttack.rewardLevel > 100
            ? 3000 : static_cast<int>(
                  static_cast<unsigned int>(player->rewardAttack.rewardLevel) * 30u + 10u);
    else
        value = player->rewardAttack.rewardLevel > 50
            ? 11000 : static_cast<int>(
                  (static_cast<unsigned int>(player->rewardAttack.rewardLevel) + 5u) * 200u);
    if (hitKind != 0)
        value = static_cast<int>(static_cast<unsigned int>(value) * 2u);

    reinterpret_cast<PlayerOwnerStateView *>(&player->rewardAttack)
        ->ApplyRewardWithStateAdvance(
            reinterpret_cast<PlayerPositionView *>(worldPosition),
            interval, spread, count, value);
    // The reward wrapper advances state38. Reacquire both the Player and level.
    player = this->manager->sideState->rewardPlayer;
    int rewardLevel = player->rewardAttack.rewardLevel;

    rewardScalar = rewardLevel > 128
        ? 2.0f
        : static_cast<float>(rewardLevel) * 0.0078125f + 1.0f;
    reinterpret_cast<PlayerLifecycleView *>(player)->AddRespawnResource(rewardScalar);

    rewardTier = (this->secondaryFlags >> 6) & 7;
    if (rewardTier == 0 || rewardTier >= 3 || hitKind >= 2)
        return;
    // Retain this owner across popup-coordinate conversion, as the target does.
    EnemyManagerView *manager = this->manager;
    if (manager->opposingSideState->enemyManager
            ->rewardEnemyCount >= 25)
        return;

    EnemyFloat3 effectPosition;
    effectPosition.x = g_GameManager.TransformPopupX(this->position.x);
    effectPosition.y = g_GameManager.TransformPopupY(this->position.y);
    effectPosition.z = 0.0f;

    // Select the other side with the original i386 DWORD subtraction.
    g_Supervisor.SelectSide(static_cast<int>(
        1u - static_cast<unsigned int>(manager->sideIndex)));

    EnemyFloat3 velocity;
    velocity.x = g_ReplayRng.GetRandomF32SignedInRange(
        g_GameManager.playfieldWidth * 0.5f - 8.0f);
    velocity.y = g_ReplayRng.GetRandomF32InRange(128.0f);
    velocity.z = 0.0f;

    Effect *effect = g_GameManager.sharedEffectManager->SpawnEffectWithVelocity(
        static_cast<int>(static_cast<unsigned int>(
            this->manager->sideIndex) + 3u),
        reinterpret_cast<EffectFloat3 *>(&effectPosition),
        reinterpret_cast<EffectFloat3 *>(&velocity),
        1,
        static_cast<unsigned int>(-1));

    g_Supervisor.SelectSide(this->manager->sideIndex);

    unsigned int effectTier = (this->secondaryFlags >> 6) & 7;
    effect->reward.tier =
        static_cast<unsigned short>(effectTier > 2 ? 2 : effectTier);
    effectTier = ((this->secondaryFlags >> 6) & 7) + 1;
    effect->reward.tierLimit =
        static_cast<unsigned short>(effectTier > 3 ? 3 : effectTier);
    effect->reward.angularStep =
        g_ReplayRng.GetRandomF32InRange(0.5f) * 0.016666668f;
    effect->reward.side =
        static_cast<unsigned short>(this->manager->sideIndex);
}
