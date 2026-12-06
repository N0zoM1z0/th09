#include "SoundPlayer.hpp"
#include "GameDifficulty.hpp"
#include "PlayerLifecycleView.hpp"
#include "PlayerPatternConfig.hpp"

enum PlayerRewardTailType
{
    PLAYER_REWARD_TAIL_RESPAWN_RESOURCE = 0,
    PLAYER_REWARD_TAIL_OPPONENT_BURST = 1,
    PLAYER_REWARD_TAIL_COMBO_400 = 2,
    PLAYER_REWARD_TAIL_BONUS_70000 = 3,
};
#include "AnmManager.hpp"
#include "FileSystem.hpp"
#include "ZunMemory.hpp"
#include "ZunTimer.hpp"
#include "EffectManager.hpp"
#include "RngRuntimeLeaves.hpp"
#include "PlayerEnemyTrackingStateView.hpp"
#include "FrontFactoryConstructView.hpp"
#include "GameManagerRuntimeView.hpp"
#include "Supervisor.hpp"
#include "ReplayInputState.hpp"
#include "FrontSide.hpp"
#include "EnemyManager.hpp"
#include "CardAttack.hpp"

#include <stddef.h>

struct PlayerRewardAnmView
{
    void ExecuteAnmIdx(PlayerAnmVmView *vm, int scriptIndex);
};

struct PlayerRewardAnmBankView
{
    unsigned char unknown000000[0x25E1BC];
    PlayerRewardAnmView *rewardAnm25E1BC;
};

struct PlayerRewardSideStateView
{
    unsigned char unknown00[0x08];
    PlayerRewardAnmBankView *anmBank08;
};

// The fastcall owner-state update operates on the genuine 0x44-byte
// PlayerOwnerStateView embedded at Player +0x30410. Its +0x10 signed
// score threshold and +0x14/+0x20 native timers are the reward's fields.
// The expired timer calls the real side AddScore at 0x0040F860.
typedef char PlayerRuntimeNativeOwnerStateAt30410[
    (offsetof(PlayerLifecycleView, ownerState) == 0x30410 &&
     sizeof(PlayerOwnerStateView) == 0x44 &&
     offsetof(PlayerOwnerStateView, maxValue) == 0x10 &&
     offsetof(PlayerOwnerStateView, timer14) == 0x14 &&
     offsetof(PlayerOwnerStateView, timer20) == 0x20 &&
     offsetof(PlayerOwnerStateView, activeFrameCounter) == 0x3C) ? 1 : -1];

// These runtime callbacks traverse the same true Player/ANM allocations
// as the Player movement, selector, constructor and title-render owners.
typedef char PlayerRuntimeNativeMovementVmAndTail[
    (offsetof(PlayerLifecycleView, movement) == 0x1CCC &&
     offsetof(PlayerLifecycleView, header) == 0x24 &&
     offsetof(PlayerLifecycleView, tailStates) == 0x30454 &&
     sizeof(PlayerTailStateCtorView) == 0x2C4 &&
     offsetof(AnmVmBase, scale) == 0x18 &&
     offsetof(AnmVmBase, color1) == 0x1F0 &&
     offsetof(PlayerMovementFields, velocity) == 0x00 &&
     offsetof(PlayerMovementFields, speedMultiplier0) == 0x10 &&
     offsetof(PlayerMovementFields, speedMultiplier3) == 0x1C) ? 1 : -1];

// Stage D's nearest-target and reset windows are native to the existing
// Player allocation. Preserve their original Float3 constructor calls;
// do not introduce a new constructed tracking subobject here.
// The opponent metric getter receives the real Player's embedded header
// window at absolute +0x80 (header +0x5C). Its nominal owner remains open.
typedef char PlayerRuntimeNativeOpponentHeaderMetricAt80[
    (offsetof(PlayerLifecycleView, header) == 0x24 &&
     offsetof(PlayerHeaderStateView, timer00) == 0 &&
     offsetof(PlayerHeaderStateView, timer5C) == 0x5C &&
     sizeof(((PlayerHeaderStateView *)0)->timer5C) == 0x0C &&
     offsetof(PlayerLifecycleView, header) +
         offsetof(PlayerHeaderStateView, timer5C) == 0x80) ? 1 : -1];

typedef char PlayerRuntimeNativeTrackingResetAt30364[
    (offsetof(PlayerLifecycleView, tracking) == 0x30364 &&
     sizeof(((PlayerLifecycleView *)0)->tracking) == 0x20 &&
     offsetof(PlayerEnemyTrackingNativeView, trackedX) == 0 &&
     offsetof(PlayerEnemyTrackingNativeView, unknown0C) == 0x0C &&
     offsetof(PlayerLifecycleView, tracking) +
         offsetof(PlayerEnemyTrackingNativeView, trailingWord) == 0x30380)
    ? 1 : -1];

// The ANM singleton uses the same native interface as the loader.
extern AnmManager *g_AnmManager;
PlayerShtFileView *g_PlayerShtFilesBySide[2];
extern const char *g_PlayerResourcePaths[][6];
int g_PlayerTable303F0[16] = {
    10, 10, 19, 10, 10, 10, 9, 12, 15, 15, 13, 12, 12, 14, 9, 9,
};
int g_PlayerTable303F4[16] = {
    29, 29, 38, 31, 29, 29, 29, 10, 13, 13, 11, 10, 10, 12, 29, 29,
};
int g_PlayerTable303F8[16] = {
    15, 15, 24, 15, 15, 15, 14, 17, 20, 20, 18, 17, 17, 19, 14, 14,
};
int g_PlayerTable303FC[16] = {
    42, 42, 45, 45, 38, 41, 41, 43, 40, 42, 40, 40, 41, 44, 34, 41,
};
int g_PlayerTable30400[16] = {
    23, 23, 32, 23, 23, 23, 22, 25, 28, 28, 26, 25, 25, 27, 22, 22,
};

struct PlayerPositionRangeCallbackView;
struct PlayerPositionCallbackType1View;
struct PlayerPositionCallbackType2View;
struct PlayerPositionCallbackType4View;
struct PlayerPositionCallbackType9View;
struct PlayerPositionCallbackType11View;
struct PlayerPositionPredicateView;
struct PlayerEnemyCallback30408EnemyView;
struct PlayerShotSpawnPlayerView;
struct PlayerShotSpawnShotView;
struct PlayerShotSpawnDescriptorView;
struct PlayerShotSpawn3PlayerView;
struct PlayerShotSpawn3ShotView;
struct PlayerShotSpawn3DescriptorView;
struct PlayerShotSpawn6PlayerView;
struct PlayerShotSpawn6ShotView;
struct PlayerShotSpawn6DescriptorView;
struct PlayerShotUpdate2PlayerView;
struct PlayerShotUpdate2ShotView;
struct PlayerShotUpdate4PlayerView;
struct PlayerShotUpdate4ShotView;
struct PlayerShotUpdate5PlayerView;
struct PlayerShotUpdate5ShotView;
struct PlayerShotUpdate67PlayerView;
struct PlayerShotUpdate67ShotView;
struct PlayerShotDraw1PlayerView;
struct PlayerShotDraw1ShotView;
struct PlayerShotDraw2PlayerView;
struct PlayerShotDraw2ShotView;
struct PlayerShotCallbackPlayerView;
struct PlayerShotCallbackPositionView;

extern int __fastcall PlayerOwnerRewardCallbackType0(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType1(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType2(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType3(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType4(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType5(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType6(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType7(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType8(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType9(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType10(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType11(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType12(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType13(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType14(PlayerOwnerStateView *base, PlayerPositionView *position);
extern int __fastcall PlayerOwnerRewardCallbackType15(PlayerOwnerStateView *base, PlayerPositionView *position);

extern int __fastcall PlayerPositionCallbackWithinRange(PlayerPositionRangeCallbackView *player, const PlayerPositionView *other);
extern int __fastcall PlayerPositionCallback30404Type1(PlayerPositionCallbackType1View *player, const PlayerPositionView *other);
extern int __fastcall PlayerPositionCallback30404Type2(PlayerPositionCallbackType2View *player, const PlayerPositionView *other);
extern int __fastcall PlayerPositionCallback30404Type4(PlayerPositionCallbackType4View *player, const Float3 *other);
extern int __fastcall PlayerPositionCallback30404Type6(PlayerPositionPredicateView *player, const PlayerPositionView *other);
extern int __fastcall PlayerPositionCallback30404Type7(PlayerPositionPredicateView *player, const PlayerPositionView *other);
extern int __fastcall PlayerPositionCallback30404Type8(PlayerPositionCallbackType4View *player, const Float3 *other);
extern int __fastcall PlayerPositionCallback30404Type9(PlayerPositionCallbackType9View *player, const PlayerPositionView *other);
extern int __fastcall PlayerPositionCallback30404Type11(PlayerPositionCallbackType11View *player, const Float3 *other);
extern int __fastcall PlayerPositionCallback30404Type14(PlayerPositionPredicateView *player, const PlayerPositionView *other);
extern int __fastcall PlayerPositionCallback30404Type15(PlayerPositionPredicateView *player, const PlayerPositionView *other);

extern int __fastcall PlayerEnemyCallback30408Default(PlayerLifecycleView *player, PlayerEnemyCallback30408EnemyView *enemy);
extern int __fastcall PlayerEnemyCallback30408Type2(PlayerLifecycleView *player, PlayerEnemyCallback30408EnemyView *enemy);
extern int __fastcall PlayerEnemyCallback30408Type4(PlayerLifecycleView *player, PlayerEnemyCallback30408EnemyView *enemy);

extern int __fastcall PlayerShotSpawnCallbackType1(PlayerLifecycleView *player, PlayerShotCtorView *shot, int value, PlayerShtDescriptorView *entry);
extern int __fastcall PlayerShotSpawnCallbackType2(PlayerShotSpawnPlayerView *player, PlayerShotSpawnShotView *shot, int value, PlayerShotSpawnDescriptorView *entry);
extern int __fastcall PlayerShotSpawnCallbackType3(PlayerShotSpawn3PlayerView *player, PlayerShotSpawn3ShotView *shot, int value, PlayerShotSpawn3DescriptorView *entry);
extern int __fastcall PlayerShotSpawnCallbackType4(PlayerShotSpawnPlayerView *player, PlayerShotSpawnShotView *shot, int value, PlayerShotSpawnDescriptorView *entry);
extern int __fastcall PlayerShotSpawnCallbackType5(PlayerShotSpawnPlayerView *player, PlayerShotSpawnShotView *shot, int value, PlayerShotSpawnDescriptorView *entry);
extern int __fastcall PlayerShotSpawnCallbackType6(PlayerShotSpawn6PlayerView *player, PlayerShotSpawn6ShotView *shot, int value, PlayerShotSpawn6DescriptorView *entry);
extern int __fastcall PlayerShotSpawnCallbackType7(PlayerLifecycleView *player, PlayerShotCtorView *shot, int value, PlayerShtDescriptorView *entry);

extern int __fastcall PlayerShotUpdateCallbackType1(PlayerLifecycleView *player, PlayerShotCtorView *shot);
extern int __fastcall PlayerShotUpdateCallbackType2(PlayerShotUpdate2PlayerView *player, PlayerShotUpdate2ShotView *shot);
extern int __fastcall PlayerShotUpdateCallbackType3(PlayerLifecycleView *player, PlayerShotCtorView *shot);
extern int __fastcall PlayerShotUpdateCallbackType4(PlayerShotUpdate4PlayerView *player, PlayerShotUpdate4ShotView *shot);
extern int __fastcall PlayerShotUpdateCallbackType5(PlayerShotUpdate5PlayerView *player, PlayerShotUpdate5ShotView *shot);
extern int __fastcall PlayerShotUpdateCallbackType6(PlayerShotUpdate67PlayerView *player, PlayerShotUpdate67ShotView *shot);
extern int __fastcall PlayerShotUpdateCallbackType7(PlayerShotUpdate67PlayerView *player, PlayerShotUpdate67ShotView *shot);

extern int __fastcall PlayerShotDrawCallbackType1(PlayerShotDraw1PlayerView *player, PlayerShotDraw1ShotView *shot);
extern int __fastcall PlayerShotDrawCallbackType2(PlayerShotDraw2PlayerView *player, PlayerShotDraw2ShotView *shot);

extern int __fastcall PlayerShotCollisionCallbackType1(PlayerShotCallbackPlayerView *player, void *unused, PlayerShotCallbackPositionView *position);
extern int __fastcall PlayerShotCollisionCallbackType2(PlayerShotCallbackPlayerView *player, void *unused, PlayerShotCallbackPositionView *position);

void *g_PlayerCallback30404[16] = {
    reinterpret_cast<void *>(&PlayerPositionCallbackWithinRange),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type1),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type2),
    reinterpret_cast<void *>(&PlayerPositionCallbackWithinRange),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type4),
    reinterpret_cast<void *>(&PlayerPositionCallbackWithinRange),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type6),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type7),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type8),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type9),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type2),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type11),
    reinterpret_cast<void *>(&PlayerPositionCallbackWithinRange),
    reinterpret_cast<void *>(&PlayerPositionCallbackWithinRange),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type14),
    reinterpret_cast<void *>(&PlayerPositionCallback30404Type15),
};
void *g_PlayerCallback30408[16] = {
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Type2),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Type4),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
    reinterpret_cast<void *>(&PlayerEnemyCallback30408Default),
};
void *g_PlayerCallback30450[16] = {
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType0),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType1),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType2),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType3),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType4),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType5),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType6),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType7),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType8),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType9),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType10),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType11),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType12),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType13),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType14),
    reinterpret_cast<void *>(&PlayerOwnerRewardCallbackType15),
};
void *g_PlayerShotSpawnCallbacks[9] = {
    NULL,
    reinterpret_cast<void *>(&PlayerShotSpawnCallbackType1),
    reinterpret_cast<void *>(&PlayerShotSpawnCallbackType2),
    reinterpret_cast<void *>(&PlayerShotSpawnCallbackType3),
    reinterpret_cast<void *>(&PlayerShotSpawnCallbackType4),
    reinterpret_cast<void *>(&PlayerShotSpawnCallbackType5),
    reinterpret_cast<void *>(&PlayerShotSpawnCallbackType6),
    reinterpret_cast<void *>(&PlayerShotSpawnCallbackType7),
    NULL,
};
void *g_PlayerShotUpdateCallbacks[8] = {
    NULL,
    reinterpret_cast<void *>(&PlayerShotUpdateCallbackType1),
    reinterpret_cast<void *>(&PlayerShotUpdateCallbackType2),
    reinterpret_cast<void *>(&PlayerShotUpdateCallbackType3),
    reinterpret_cast<void *>(&PlayerShotUpdateCallbackType4),
    reinterpret_cast<void *>(&PlayerShotUpdateCallbackType5),
    reinterpret_cast<void *>(&PlayerShotUpdateCallbackType6),
    reinterpret_cast<void *>(&PlayerShotUpdateCallbackType7),
};
void *g_PlayerShotDrawCallbacks[4] = {
    NULL,
    reinterpret_cast<void *>(&PlayerShotDrawCallbackType1),
    reinterpret_cast<void *>(&PlayerShotDrawCallbackType2),
    NULL,
};
void *g_PlayerShotCollisionCallbacks[5] = {
    NULL,
    reinterpret_cast<void *>(&PlayerShotCollisionCallbackType1),
    reinterpret_cast<void *>(&PlayerShotCollisionCallbackType2),
    NULL,
    NULL,
};
extern ZunMemory g_ZunMemory;

extern float __fastcall PlayerSin(float value);

// SHT power-level records and the callback tables belong to the original
// file-backed Player allocation. Resolve each on-disk byte offset only
// after loading that source file; preserve each callback pointer read.

static int LoadPlayerShtFile(PlayerShtFileView **header, const char *path)
{
    int i;
    PlayerShtDescriptorView *descriptor;

    *header = reinterpret_cast<PlayerShtFileView *>(FileSystem::OpenFile(path, NULL, 0));
    if (*header == NULL)
        return -1;

    PlayerShtFileView *shtFile = *header;
    float sine = PlayerSin(0.7853981852531433f);
    shtFile->normalDiagonalSpeed = static_cast<float>(sine * shtFile->normalAxisSpeed);
    (*header)->focusedDiagonalSpeed =
        static_cast<float>(sine * (*header)->focusedAxisSpeed);

    for (i = 0; i < (*header)->shotPowerLevelCount; ++i)
    {
        // SHT power-level entries contain file-relative descriptor offsets.
        // Rebase the native word into the actual file-backed byte allocation.
        PlayerShtPowerLevelView &power = (*header)->shotPowerLevels[i];
        power.descriptors = reinterpret_cast<PlayerShtDescriptorView *>(
            reinterpret_cast<unsigned char *>(*header) +
            reinterpret_cast<unsigned int>(power.descriptors));
        descriptor = (*header)->shotPowerLevels[i].descriptors;
        while (descriptor->fireInterval >= 0)
        {
            descriptor->spawnCallback =
                g_PlayerShotSpawnCallbacks[reinterpret_cast<unsigned int>(descriptor->spawnCallback)];
            descriptor->updateCallback =
                g_PlayerShotUpdateCallbacks[reinterpret_cast<unsigned int>(descriptor->updateCallback)];
            descriptor->drawCallback =
                g_PlayerShotDrawCallbacks[reinterpret_cast<unsigned int>(descriptor->drawCallback)];
            descriptor->collisionCallback =
                g_PlayerShotCollisionCallbacks[reinterpret_cast<unsigned int>(descriptor->collisionCallback)];
            ++descriptor;
        }
    }
    return 0;
}

int __fastcall PlayerLifecycleView::AddedCallback(PlayerLifecycleView *player)
{
    PlayerSideStateView *sideState;
    if (g_PlayerShtFilesBySide[player->sideIndex] != NULL)
    {
        if (player->sideState->characterId == player->sideState->previousCharacterId)
        {
            player->primaryShtFile = g_PlayerShtFilesBySide[player->sideIndex];
            goto resourceReady;
        }
    }
    if (g_PlayerShtFilesBySide[player->sideIndex] != NULL)
        g_ZunMemory.Free(g_PlayerShtFilesBySide[player->sideIndex]);

    if (LoadPlayerShtFile(&player->primaryShtFile,
                          g_PlayerResourcePaths[player->sideState->characterId][0]) != 0)
        return -1;
    g_PlayerShtFilesBySide[player->sideIndex] = player->primaryShtFile;

resourceReady:
    sideState = player->sideState;
    player->tableValue303F0 = g_PlayerTable303F0[sideState->characterId];
    player->tableValue303F4 = g_PlayerTable303F4[sideState->characterId];
    player->tableValue303F8 = g_PlayerTable303F8[sideState->characterId];
    player->tableValue303FC = g_PlayerTable303FC[sideState->characterId];
    player->tableValue30400 = g_PlayerTable30400[sideState->characterId];
    player->header.anmFile = g_AnmManager->GetAnm(player->sideIndex + 5);

    PlayerShtFileView *sht = player->primaryShtFile;
    player->hurtboxHalfSize.y = sht->hurtboxSize * 0.5f;
    player->hurtboxHalfSize.x = player->hurtboxHalfSize.y;
    player->hurtboxHalfSize.z = 5.0f;
    player->grazeHalfSize.y = sht->grazeBoxSize * 0.5f;
    player->grazeHalfSize.x = player->grazeHalfSize.y;
    player->grazeHalfSize.z = 5.0f;
    player->itemCollectionHalfSize.y = sht->itemCollectionBoxSize * 0.5f;
    player->itemCollectionHalfSize.x = player->itemCollectionHalfSize.y;
    player->itemCollectionHalfSize.z = 5.0f;

    player->scalar30388 = 100.0f;
    player->ownerState.owner = player;
    player->ownerState.callback = g_PlayerCallback30450[sideState->characterId];
    player->header.state7C = 1;
    player->header.state80 = 1;
    player->header.selfLink = player;
    player->collisionQuery.ownerPlayer = player;
    player->header.state88 = 2;
    player->header.state8C = 0;
    player->header.state90 = 0;
    player->header.state94 = 0;
    player->callback30404 = g_PlayerCallback30404[sideState->characterId];
    player->callback30408 = g_PlayerCallback30408[sideState->characterId];
    player->InitializeAddedState();
    return 0;
}


static void UpdatePlayerCollisionRegions(PlayerLifecycleView *player)
{
    PlayerCollisionRegionCreateRegionView **slot = player->activeB100;
    // Walk and compact the native Player-owned region slots directly. The
    // creation, damage, bullet-collision and update paths share this record.
    for (int index = 0; index < player->collisionRegionActiveCount; ++index)
    {
        if ((*slot)->collisionDelay40 > 0)
        {
            --(*slot)->collisionDelay40;
        }
        else
        {
            (*slot)->lifetime24 = static_cast<int>(
                static_cast<unsigned int>((*slot)->lifetime24) - 1u);
            (*slot)->radius08 += (*slot)->radiusGrowth0C;
            (*slot)->halfWidth10 += (*slot)->widthGrowth18;
            (*slot)->halfHeight14 += (*slot)->heightGrowth1C;
            if ((*slot)->lifetime24 <= 0)
            {
                (*slot)->Deactivate();
                player->releasedB908[player->collisionRegionReleasedCount++] = *slot;

                PlayerCollisionRegionCreateRegionView **current = slot;
                while ((*current = current[1]) != NULL)
                    ++current;
                --player->collisionRegionActiveCount;
                --index;
                continue;
            }
        }
        ++slot;
    }

    PlayerCollisionRegionCreateRegionView *embedded = &player->collisionRegionSentinel;
    if (embedded->active3C)
    {
        if (embedded->collisionDelay40 > 0)
        {
            --embedded->collisionDelay40;
            return;
        }

        embedded->lifetime24 = static_cast<int>(
            static_cast<unsigned int>(embedded->lifetime24) - 1u);
        embedded->radius08 += embedded->radiusGrowth0C;
        embedded->halfWidth10 += embedded->widthGrowth18;
        embedded->halfHeight14 += embedded->heightGrowth1C;
        if (embedded->lifetime24 <= 0)
        {
            embedded->Deactivate();
            return;
        }
        player->activeB100[static_cast<unsigned int>(
            player->collisionRegionActiveCount)] = embedded;
    }
    else
    {
        player->activeB100[static_cast<unsigned int>(
            player->collisionRegionActiveCount)] = NULL;
    }
}


static void UpdatePlayerBombState(PlayerLifecycleView *player)
{
    if (g_GameManager.frontFactory->transitionVmCount1095C != 0)
        return;
    if (player->GetUpdateState() == 4)
        return;
    if (g_ReplayInputStates[player->sideIndex].IsHeld(2) == 0)
        return;

    if (player->scalar30388 >= 400.0f)
    {
        if (player->opponentState->enemyManager->FindActiveEnemyBySideCategory(3) == NULL)
        {
            player->opponentState->cardAttack->StartAttack(
                2, 2, 0, player->primaryShtFile->modePath2);
            player->scalar30384 = 0.0f;
            player->scalar30388 = 0.0f;
            player->ConfigureState3Effect15();
        }
        else
        {
            player->opponentState->cardAttack->StartAttack(
                1, 1, 0, player->primaryShtFile->modePath1);
            player->scalar30384 = 100.0f;
            player->scalar30388 = 100.0f;
            player->ConfigureState3Effect14();
        }
        return;
    }

    if (player->scalar30388 >= 300.0f)
    {
        player->opponentState->cardAttack->StartAttack(
            1, 1, 0, player->primaryShtFile->modePath1);
        player->scalar30384 = 0.0f;
        player->scalar30388 = 0.0f;
        player->ConfigureState3Effect14();
        return;
    }

    if (player->scalar30388 >= 200.0f)
    {
        player->opponentState->cardAttack->StartAttack(
            0, 0, 0, player->primaryShtFile->modePath0);
        player->scalar30384 = 0.0f;
        player->scalar30388 = 0.0f;
        player->ConfigureState3Effect13();
    }
}

// All Player update/draw/shot paths use the same original native
// Supervisor: +0x5B8 frame multiplier and original viewport/side methods.
// No second 0x5B8-byte Supervisor prefix is allocated.
typedef char PlayerRuntimeNativeSupervisorAt5B8[
    (sizeof(Supervisor) == 0x7B0 &&
     offsetof(Supervisor, framerateMultiplier) == 0x5B8) ? 1 : -1];

typedef char PlayerRuntimeNativeBulletSpriteDimensions[
    (sizeof(AnmLoadedSprite) == 0x44 &&
     offsetof(AnmLoadedSprite, heightPx) == 0x30 &&
     offsetof(AnmLoadedSprite, widthPx) == 0x34 &&
     offsetof(PlayerAnmVmView, loadedSprite) == 0x224) ? 1 : -1];

extern PlayerPatternConfig g_PlayerPatternConfigs[];

extern RngRuntimeView g_ReplayRng;


void PlayerLifecycleView::AddRespawnResource(float value)
{
    PlayerLifecycleView *player = this;
    int previousLevel = static_cast<int>(player->scalar30388) / 100;

    player->scalar30388 += value;
    PlayerSideStateView *sideState = player->sideState;
    if (sideState->characterId == 1)
        player->scalar30388 += value * 0.15f;

    if (player->scalar30388 >= 400.0f)
        player->scalar30388 = 400.0f;

    int currentLevel = static_cast<int>(player->scalar30388) / 100;
    if (previousLevel != currentLevel)
    {
        sideState->frontSide->UpdateMeterHundreds(currentLevel);
    }
}

static int PlayerCheckState4(PlayerLifecycleView *player);
extern int PlayerCheckState2();
static void PlayerTransitionSpecial(PlayerLifecycleView *player);
static void PlayerUpdateCommon(PlayerLifecycleView *player);
extern void PlayerUpdateStageA();
extern void PlayerUpdateStageB();
struct PlayerCollisionOwnerStateView
{
    unsigned char unknown000[0xDBE];
    short stateDBE;
};

static int PlayerUpdateStageC(PlayerLifecycleView *player);
static void PlayerUpdateStageD(PlayerLifecycleView *player);
extern void PlayerUpdateStageE();
extern void __fastcall PlayerUpdateSelectorState(void *state);
void __fastcall PlayerUpdateOwnerState(void *opaqueState)
{
    PlayerOwnerStateView *state = static_cast<PlayerOwnerStateView *>(opaqueState);

    if (state->timer20 > 0)
    {
        state->activeFrameCounter = 0;
        state->timer20--;
        if (state->timer20 <= 0)
        {
            state->timer20 = 0;
            state->state = 0;
            state->state38 = 0;
        }
    }

    if (state->timer14 > 0)
    {
        state->timer14--;
        if (state->timer14 <= 0)
        {
            state->playerOwner->sideState->AddScore(state->maxValue);
            state->maxValue = 0;
            state->value0C = 0;
            state->timer14 = 0;
        }
    }
}


static void PlayerTransitionSpecial(PlayerLifecycleView *player)
{
    player->transitionState.transitionCounter = 60;

    float value =
        1.0f -
        (float)player->timer303C8 *
            0.033333335f;

    player->mainVm.scale.y =
        value + value + 1.0f;
    player->mainVm.scale.x =
        1.0f - value;
    player->mainVm.SetBlendModeAdditive();

    player->movement.speedMultiplier1 = 1.0f;
    player->movement.speedMultiplier0 = 1.0f;

    int timerCurrent =
        static_cast<int>(player->timer303C8);
    player->mainVm.color1 =
        ((255 * timerCurrent / 30) << 24) | 0x00FFFFFF;

    player->transitionState.stateWord = 0;

    if (player->sideIndex == 0)
        player->position.x = value * -176.0f;
    else
        player->position.x = value * 176.0f;
    player->position.y = value * 64.0f + 384.0f;

    if (static_cast<int>(player->timer303C8) >= 30)
    {
        player->SetUpdateState(3);
        player->mainVm.scale.x = 1.0f;
        player->mainVm.scale.y = 1.0f;
        player->mainVm.color1 = 0xFFFFFFFF;
        player->mainVm.SetBlendModeNormal();
        player->position.x = 0.0f;
        player->position.y = 384.0f;
    }
}


static void PlayerUpdateCommon(PlayerLifecycleView *player)
{
    int &transitionCounter =
        player->transitionState.transitionCounter;
    if (transitionCounter != 0)
        --transitionCounter;

    if (player->GetUpdateState() == 3)
    {
        if (player->stateEffect != NULL)
        {
            player->stateEffect->position =
                *reinterpret_cast<EffectFloat3 *>(&player->position);
        }

        player->timer303C8.operator--(0);
        if (static_cast<int>(player->timer303C8) <= 0)
        {
            if (player->stateEffect != NULL)
            {
                player->stateEffect->active = 0;
                player->stateEffect = NULL;
            }
            player->SetUpdateState(0);
            player->timer303C8 = 0;
            player->mainVm.color1 =
                0xFFFFFFFFu;
        }
        else
        {
            int current =
                static_cast<int>(player->timer303C8);
            player->mainVm.color1 =
                current % 8 < 2 ? 0xFFF02020u : 0xFFFFFFFFu;
        }
    }
    else
    {
        player->timer303C8.operator++(0);
    }

    if (player->stateTimer.operator>(0))
    {
        int current =
            static_cast<int>(player->timer303C8);
        if (current % 4 < 2)
            player->mainVm.color1 =
                0xFFF02020u;
        else
            player->mainVm.color1 =
                0xFFFFFFFFu;

        player->stateTimer.operator--(0);
        if (player->stateTimer.operator<=(0))
        {
            player->stateTimer = 0;
            player->mainVm.color1 =
                0xFFFFFFFFu;
        }
    }
}

static int PlayerCheckState4(PlayerLifecycleView *player)
{
    ZunTimer *timer =
        &player->timer303C8;

    if ((float)*timer < 60.0f)
    {
        *reinterpret_cast<Float3 *>(&player->position) +=
            *reinterpret_cast<Float3 *>(
                &player->movement.velocity) *
            (60.0f - (float)*timer) / 20.0f;

        // Keep the independently exact float-pointer conversion, then name
        // members of the actual Player XYZ rather than indexing a float x.
        Float3 *position = reinterpret_cast<Float3 *>(
            reinterpret_cast<Float3 *>(&player->position)->operator float *());
        if (position->x < g_GameManager.playfieldMinX)
            position->x = g_GameManager.playfieldMinX;
        else if (position->x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
            position->x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;

        if (position->y < g_GameManager.playfieldMinY)
            position->y = g_GameManager.playfieldMinY;
        else if (position->y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
            position->y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;

        int timerCurrent =
            static_cast<int>(*timer);
        player->mainVm.color1 =
            ((255 * timerCurrent / 10) << 24) | 0x00FFFFFF;
        return 0;
    }

    float respawnValue;
    if (player->header.state84 == 1)
        respawnValue = 400.0f;
    else
        respawnValue = 130.0f - player->header.state84 * 10.0f;

    player->AddRespawnResource(respawnValue);
    player->SetUpdateState(3);
    *timer = 60;
    player->CreateCircleType1(
        reinterpret_cast<const PlayerRegionPointView *>(&player->position),
        16.0f, 20.0f, 8, 0);
    player->CreateCircleType4(
        reinterpret_cast<const PlayerRegionPointView *>(&player->position),
        16.0f, 20.0f, 10, 8, 0);
    return 0;
}

static void PlayerUpdateStageD(PlayerLifecycleView *player)
{
    reinterpret_cast<Float3 &>(player->tracking.trackedX) =
        Float3(-999.0f, -999.0f, 0.0f);
    *reinterpret_cast<Float3 *>(player->tracking.unknown0C) =
        Float3(-999.0f, -999.0f, 0.0f);

    player->tracking.trailingWord = 0;
    player->movement.speedMultiplier3 = 1.0f;
    player->movement.speedMultiplier2 = 1.0f;
}

static int PlayerUpdateStageC(PlayerLifecycleView *player)
{
    if (!player->GetUpdateState())
    {
        if (!player->stateTimer.operator>(0))
        {
            PlayerCollisionQueryRecordView *record =
                player->collisionQuery.FindCollisionAtPlayer();
            if (record != NULL)
            {
                PlayerCollisionOwnerStateView *owner =
                    reinterpret_cast<PlayerCollisionOwnerStateView *>(record->unknown2C);
                if (owner != NULL)
                    owner->stateDBE = 5;

                player->EnterDeathState();
                return 1;
            }
        }
    }
    return 0;
}

int __fastcall PlayerLifecycleView::OnUpdate(PlayerLifecycleView *player)
{
    if ((g_GameManager.flags & 0x1800) != 0)
        return 1;

    PlayerSideStateView *sideState = player->sideState;
    if ((sideState->flags & 1) != 0 && sideState->characterId != 2)
        return 1;

    if ((sideState->flags & 1) == 0)
        player->UpdateBeforeState();

    if (player->GetUpdateState() == 5)
        return 1;

    g_Supervisor.SelectSide(player->sideIndex);

    if (player->GetUpdateState() == 4)
    {
        if (PlayerCheckState4(player))
            goto transitionSpecial;
        goto afterTransition;
    }
    if (player->GetUpdateState() == 2)
    {
        if (PlayerCheckState2())
            goto transitionSpecial;
        goto afterTransition;
    }
    if (player->GetUpdateState() != 1)
        goto afterTransition;

transitionSpecial:
    PlayerTransitionSpecial(player);
afterTransition:
    PlayerUpdateCommon(player);
    if (player->selector > 0)
        PlayerUpdateSelectorState(&player->header);

    UpdatePlayerCollisionRegions(player);
    if (!g_GameManager.frontFactory->IsBlocked())
        UpdatePlayerBombState(player);

    if (player->GetUpdateState() != 2 && player->GetUpdateState() != 4 &&
        player->GetUpdateState() != 1)
        player->UpdateMovementAndOptions();

    g_AnmManager->ExecuteScript(reinterpret_cast<AnmVm *>(&player->mainVm));
    player->UpdateShots();

    if (!g_GameManager.frontFactory->IsBlocked())
    {
        ++player->ownerState.activeFrameCounter;
        if (player->flagBits.frontSideClearPending != 0)
        {
            g_SoundPlayer.PlaySoundByIdx(SOUND_LOW_LIFE_WARNING, player->sideIndex != 0 ? 500 : -500);
            player->sideState->frontSide->ClearState(0);
            player->flagBits.frontSideClearPending = 0;

            if (g_GameManager.IsGameMode1() && player->sideIndex == 0)
            {
                PlayerSideStateView *opponentState = player->opponentState;
                PlayerLifecycleView *opponent = opponentState->playerLifecycle;
                ZunTimer *metric = &opponent->header.timer5C;
                int metricValue = static_cast<int>(*metric);
                int timingValue = g_PlayerPatternConfigs[opponentState->selectedParameter].openingShort08;
                timingValue *= 60;
                timingValue -= metricValue;
                PlayerSideStateView *currentSideState = player->sideState;
                currentSideState->frontSide->SetPatternTiming(timingValue);
            }
        }

        if (g_GameManager.frontFactory->transitionVmCount1095C == 0)
            player->UpdateChargeAttack();
    }

    if ((player->sideState->flags & 1) == 0 &&
        g_GameManager.frontFactory->transitionVmCount1095C == 0)
        PlayerUpdateStageC(player);

    PlayerUpdateStageD(player);
    if ((player->sideState->flags & 1) == 0)
        PlayerUpdateOwnerState(&player->ownerState);

    player->collisionQuery.count = 0;
    return 1;
}


PlayerLifecycleView::PlayerLifecycleView()
{
}

// The exact physical shot special-member body is generated in this same
// PlayerRuntime translation unit from native VM + 32 constructed vectors +
// native timer. Its explicit-vs-implicit original authorship is unresolved.
PlayerShotCtorView::PlayerShotCtorView()
{
}

void PlayerLifecycleView::UpdateBeforeState()
{
    PlayerTailStateCtorView *state = tailStates;
    Float3 collectionSize(
        primaryShtFile->itemCollectionBoxSize,
        primaryShtFile->itemCollectionBoxSize, 16.0f);
    targetOverride.x = -1000.0f;

    int i;
    for (i = 0; i < 4; ++i, ++state)
    {
        if (state->active == 0)
            continue;

        state->position += state->velocity;
        if (state->position.y >= 464.0f)
        {
            state->active = 0;
            continue;
        }

        float motionValue = state->velocity.y;
        if (motionValue < 3.0f)
        {
            motionValue = state->velocity.y + 0.03f;
            state->velocity.y = motionValue;
        }
        else
            state->velocity.y = 3.0f;

        if (CalcItemCollectionCollision(
                &state->position,
                reinterpret_cast<PlayerPositionView *>(&collectionSize)))
        {
            switch (state->type)
            {
            case PLAYER_REWARD_TAIL_RESPAWN_RESOURCE:
                AddRespawnResource(400.0f);
                break;
            case PLAYER_REWARD_TAIL_OPPONENT_BURST:
                for (i = 0;
                     i < g_GameManager.rankLevel +
                             2 * g_GameManager.difficulty + 10;
                     ++i)
                {
                    g_Supervisor.SelectSide(sideIndex);

                    EffectFloat3 position;
                    position.x =
                        g_GameManager.TransformPopupX(this->position.x) +
                        g_ReplayRng.GetRandomF32SignedInRange(64.0f);
                    position.y =
                        g_GameManager.TransformPopupY(this->position.y) +
                        g_ReplayRng.GetRandomF32SignedInRange(64.0f);
                    position.z = 0.0f;

                    g_Supervisor.SelectSide(1 - sideIndex);

                    EffectFloat3 velocity;
                    velocity.x = g_ReplayRng.GetRandomF32SignedInRange(
                        g_GameManager.playfieldWidth * 0.5f - 8.0f);
                    velocity.y = g_ReplayRng.GetRandomF32InRange(128.0f);
                    velocity.z = 0.0f;

                    Effect *effect =
                        g_GameManager.sharedEffectManager->SpawnEffectWithVelocity(
                            sideIndex + 1, &position, &velocity, 1,
                            static_cast<unsigned int>(-1));
                    effect->playerReward.valueA4 = 3;
                    effect->playerReward.valueA6 = 4;

                    switch (g_GameManager.difficulty)
                    {
                    case DIFFICULTY_EASY:
                        effect->playerReward.scale =
                            g_GameManager.rankLevel * 0.04f + 0.9f;
                        break;
                    case DIFFICULTY_NORMAL:
                        effect->playerReward.scale =
                            g_GameManager.rankLevel * 0.05f + 1.1f;
                        break;
                    case DIFFICULTY_HARD:
                        effect->playerReward.scale =
                            g_GameManager.rankLevel * 0.08f + 1.3f;
                        break;
                    case DIFFICULTY_LUNATIC:
                        effect->playerReward.scale =
                            g_GameManager.rankLevel * 0.1f + 1.7f;
                        break;
                    case DIFFICULTY_EXTRA:
                        effect->playerReward.scale =
                            g_GameManager.rankLevel * 0.08f + 1.5f;
                        break;
                    default:
                        break;
                    }

                    effect->playerReward.side = static_cast<short>(sideIndex);
                    effect->playerRewardDelay = static_cast<float>(i) * 2.0f;
                }
                g_Supervisor.SelectSide(sideIndex);
                break;
            case PLAYER_REWARD_TAIL_COMBO_400:
                ownerState.ApplyReward(
                    &position, 1, 0, 400, 0);
                break;
            case PLAYER_REWARD_TAIL_BONUS_70000:
                ownerState.ApplyReward(
                    &position, 0, 0, 0, 70000);
                break;
            default:
                break;
            }

            state->active = 0;
            g_SoundPlayer.PlaySoundByIdx(
                SOUND_POWERUP, sideIndex != 0 ? 500 : -500);
        }
        else
        {
            targetOverride.x = state->position.x;
            targetOverride.y =
                400.0f - (400.0f - state->position.y) * 0.5f;
        }
    }
}


void PlayerLifecycleView::SpawnRewardTailState(
    int type, PlayerPositionView *position)
{
    PlayerTailStateCtorView *state = tailStates;

    if (g_GameManager.frontFactory->transitionVmCount1095C != 0)
        return;

    for (int index = 0; index < 4; ++index, ++state)
    {
        if (state->active == 0)
        {
            state->type = type;
            state->position = *position;
            state->velocity.x = 0.0f;
            state->velocity.y = -1.5f;
            state->velocity.z = 0.0f;
            state->active = 1;

            reinterpret_cast<PlayerRewardSideStateView *>(sideState)
                ->anmBank08->rewardAnm25E1BC
                ->ExecuteAnmIdx(&state->vm, type + 70);
            return;
        }
    }
}


void PlayerLifecycleView::DrawTailStates()
{
    PlayerTailStateCtorView *state = &this->tailStates[0];
    for (int i = 0; i < 4; ++i, ++state)
    {
        if (state->active == NULL)
            continue;
        state->vm.pos.x =
            g_GameManager.TransformPopupX(state->position.x);
        state->vm.pos.y =
            g_GameManager.TransformPopupY(state->position.y);
        state->vm.pos.z = 0.15f;
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(&state->vm));
    }
}

int __fastcall PlayerLifecycleView::OnDrawHighPrio(PlayerLifecycleView *player)
{
    g_Supervisor.ConfigureScreenViewport(player->sideIndex);
    if (player->GetUpdateState() == 5)
        goto drawOptions;

    player->DrawActiveShots();
    if (player->header.state84 == 0)
    {
        if (g_GameManager.frontFactory->transitionVmCount1095C >= 2)
            return 1;
        if (g_GameManager.frontFactory->transitionFrame10960 > 30)
            return 1;
    }

    if (g_GameManager.menuState97C8Active == 0)
    {
        player->mainVm.pos.x = g_GameManager.TransformPopupX(player->position.x);
        player->mainVm.pos.y = g_GameManager.TransformPopupY(player->position.y);
        player->mainVm.pos.z = 0.1f;
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(&player->mainVm));
    }

drawOptions:
    player->DrawTailStates();
    return 1;
}

int __fastcall PlayerLifecycleView::OnDrawLowPrio(PlayerLifecycleView *player)
{
    g_Supervisor.ConfigureGameplayViewport(player->sideIndex);
    player->DrawHitShots();
    return 1;
}

void PlayerLifecycleView::UpdateShots()
{
    if ((this->sideState->flags & 1) != 0)
        return;

    PlayerShotCtorView *shot = this->shots;
    for (int i = 0; i < 128; ++i, ++shot)
    {
        if (shot->state == 0)
            continue;

        if (shot->updateCallback != NULL && shot->updateCallback(this, shot) != 0)
        {
            shot->state = 0;
            continue;
        }

        // The exact conversion still executes; the returned native address
        // belongs to a complete Float3, not to a float[3] subobject.
        Float3 *position = reinterpret_cast<Float3 *>(
            shot->position.operator float *());
        float &positionY = position->y;
        position->x += g_Supervisor.framerateMultiplier * shot->velocity.x;
        positionY += g_Supervisor.framerateMultiplier * shot->velocity.y;

        if (shot->shotType != 2 &&
            !g_GameManager.IsWithinPlayfield(
                position->x, position->y, shot->vm.loadedSprite->widthPx,
                shot->vm.loadedSprite->heightPx))
            shot->state = 0;

        if (g_AnmManager->ExecuteScript(reinterpret_cast<AnmVm *>(&shot->vm)) != 0)
            shot->state = 0;
        shot->timer++;
    }
}

void PlayerLifecycleView::DrawActiveShots()
{
    PlayerShotCtorView *shot = this->shots;
    for (int i = 0; i < 128; ++i, ++shot)
    {
        if (shot->state != 1)
            continue;
        if (shot->vm.type != 0)
            shot->vm.SetZRotation(shot->angle);

        shot->vm.pos.x = g_GameManager.TransformPopupX(shot->position.x);
        shot->vm.pos.y = g_GameManager.TransformPopupY(shot->position.y);
        shot->vm.pos.z = 0.4f;
        if (shot->tintFlag != 0)
        {
            shot->vm.color1Script.r = 0xff;
            shot->vm.color1Script.g = 0x40;
            shot->vm.color1Script.b = 0x40;
        }

        if (shot->drawCallback != NULL)
            shot->drawCallback(this, shot);
        else
            g_AnmManager->Draw2D(reinterpret_cast<AnmVm *>(&shot->vm));
    }
}

void PlayerLifecycleView::DrawHitShots()
{
    PlayerShotCtorView *shot = this->shots;
    for (int i = 0; i < 128; ++i, ++shot)
    {
        if (shot->state != 2)
            continue;
        if (shot->vm.type != 0)
            shot->vm.SetZRotation(shot->angle);

        shot->vm.pos.x = g_GameManager.TransformPopupX(shot->position.x);
        shot->vm.pos.y = g_GameManager.TransformPopupY(shot->position.y);
        shot->vm.pos.z = 0.2f;
        if (shot->tintFlag != 0)
        {
            shot->vm.color1Script.r = 0xff;
            shot->vm.color1Script.g = 0x40;
            shot->vm.color1Script.b = 0x40;
        }
        g_AnmManager->DrawPlayerBullet(reinterpret_cast<AnmVm *>(&shot->vm));
    }
}
