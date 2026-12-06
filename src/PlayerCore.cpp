#include "PlayerForwardAngleView.hpp"
#include "PlayerAngleView.hpp"
#include "PlayerLifecycleView.hpp"
#include <stddef.h>
#include "PlayerDamageView.hpp"
#include "PlayerCollisionRegionCreate.hpp"
#include "SoundPlayer.hpp"
#include "EffectManager.hpp"
#include "AnmManager.hpp"
#include "RuntimePolarMath.hpp"
#include "AsciiManager.hpp"
#include "RngRuntimeLeaves.hpp"
#include "FrontFactoryConstructView.hpp"
#include "FrontNativePanelState.hpp"
#include "GameManagerRuntimeView.hpp"
#include "FrontSide.hpp"
#include "CardAttack.hpp"
#include "EnemyManager.hpp"
#include "GameManagerValueCC.hpp"
#include "PlayerRegisterChain.hpp"
#include "StageResourcePolicy.hpp"
#include "ZunMemory.hpp"
#include "ZunTimer.hpp"
#include <new>
#include <stdlib.h>
#include <string.h>
#include "EffectIds.hpp"

// --- Merged from src/PlayerAngleForward.cpp ---

typedef float f32;

namespace Th09EclRunControl
{
f32 __stdcall VectorAngle(f32 y, f32 x);
}

f32 PlayerForwardAngleView::AngleFromPlayerToPoint(PlayerForwardAngleFloat3View *position)
{
    f32 yDelta;
    f32 xDelta;
    f32 *playerPosition;

    playerPosition = this->position.operator f32 *();
    xDelta = position->x - playerPosition[0];
    yDelta = position->y - playerPosition[1];

    if (yDelta == 0.0f && xDelta == 0.0f)
        return 3.1415927f / 2.0f;

    return Th09EclRunControl::VectorAngle(yDelta, xDelta);
}

// --- Merged from src/PlayerAngleToPoint.cpp ---

typedef float f32;

namespace Th09EclRunControl
{
f32 __stdcall VectorAngle(f32 y, f32 x);
}

f32 PlayerAngleView::AngleToPoint(PlayerAngleFloat3View *position)
{
    f32 yDelta;
    f32 xDelta;
    f32 *playerPosition;

    playerPosition = this->position.operator f32 *();
    xDelta = playerPosition[0] - position->x;
    yDelta = playerPosition[1] - position->y;

    if (yDelta == 0.0f && xDelta == 0.0f)
        return 3.1415927f / 2.0f;

    return Th09EclRunControl::VectorAngle(yDelta, xDelta);
}

// --- Merged from src/PlayerAnmVmRuntime.cpp ---

// The independently exact 20-byte player rotation method receives the
// same native AnmVm prefix as the original ANM interpreter. No second
// rotation/flags byte overlay is needed for this source method identity.
typedef char PlayerNativeAnmRotationAndFlags[
    (offsetof(AnmVm, rotation) + offsetof(Float3, z) == 0x08 &&
     offsetof(AnmVm, flagsWord) == 0x1F8 &&
     sizeof(PlayerAnmVm) == sizeof(AnmVm)) ? 1 : -1];

void PlayerAnmVm::SetZRotation(float angle)
{
    rotation.z = angle;
    flagsWord |= 4;
}

// --- Merged from src/PlayerCheckState2.cpp ---

int PlayerCheckState2()
{
    return 0;
}

// --- Merged from src/PlayerDamage.cpp ---

static void PlayerBuildAabb(
    PlayerDamageFloat3 *topLeft,
    PlayerDamageFloat3 *bottomRight,
    const PlayerDamageFloat3 *center,
    const PlayerDamageFloat3 *size)
{
    topLeft->x = center->x - size->x * 0.5f;
    topLeft->y = center->y - size->y * 0.5f;
    bottomRight->x = center->x + size->x * 0.5f;
    bottomRight->y = center->y + size->y * 0.5f;
}

int Player::CalcDamageToEnemy(
    PlayerDamageFloat3 *position,
    PlayerDamageFloat3 *hitbox,
    int *primaryAccumulator,
    int *bombHit,
    int *secondaryAccumulator)
{
    PlayerDamageFloat3 enemyTopLeft;
    PlayerDamageFloat3 enemyBottomRight;
    PlayerDamageFloat3 shotTopLeft;
    PlayerDamageFloat3 shotBottomRight;
    float savedRotation;
    int damage = 0;
    PlayerShot *shot;

    if (!timer303C8.HasTicked())
        return 0;

    PlayerBuildAabb(&enemyTopLeft, &enemyBottomRight, position, hitbox);

    shot = &shots[0];
    if (bombHit != NULL)
        *bombHit = 0;
    // The original shot pool is an array of 128 genuine 0x484-byte
    // PlayerShot objects, advanced with a typed pointer.
    for (int i = 0; i < 128;
         ++i, ++shot)
    {
        if (shot->state == 0)
            continue;
        if (shot->state != 1)
            continue;

        PlayerBuildAabb(
            &shotTopLeft, &shotBottomRight,
            reinterpret_cast<const PlayerDamageFloat3 *>(&shot->position),
            reinterpret_cast<const PlayerDamageFloat3 *>(&shot->hitbox));

        if (shotTopLeft.y > enemyBottomRight.y ||
            shotTopLeft.x > enemyBottomRight.x ||
            shotBottomRight.y < enemyTopLeft.y ||
            shotBottomRight.x < enemyTopLeft.x)
            continue;

        if (shot->shotType == 2 && shot->timer % 2 != 0)
            continue;

        if (shot->collisionCallback != NULL &&
            reinterpret_cast<PlayerDamageShotCollisionCallback>(shot->collisionCallback)(
                this, shot, position))
            continue;

        damage = static_cast<int>(
            static_cast<unsigned int>(damage) +
            static_cast<unsigned int>(shot->damage));

        if (shot->shotType != 2 && shot->shotType != 3)
        {
            if (shot->state == 1)
            {
                savedRotation =
                    shot->vm.rotation.z;
                header.anmFile->SetAndExecuteScriptIdx(
                    &shot->vm, static_cast<int>(
                        static_cast<unsigned int>(shot->animationIndex) + 6u));
                shot->vm.rotation.z =
                    savedRotation;
                reinterpret_cast<PlayerDamageFloat3 *>(
                    shot->position.operator float *())->z = 0.1f;
            }

            shot->state = 2;
            shot->velocity.x *= 0.125f;
            shot->velocity.y *= 0.125f;

            if (shot->shotType == 4)
            {
                PlayerPosition *effectPosition = &shots[0].position;
                sideState->effectManager->SpawnEffectInFixedSlot(
                    TH09_EFFECT_PLAYER_DAMAGE_RING, reinterpret_cast<const EffectFloat3 *>(effectPosition), 6,
                    static_cast<unsigned int>(-1));
                this->CreateCircleType0(
                        reinterpret_cast<const PlayerRegionPointView *>(effectPosition), 0.0f, 1.6f, 6, 70, 0);
                g_SoundPlayer.PlaySoundByIdx(
                    SOUND_LASER_0, sideIndex != 0 ? 500 : -500);
            }
        }
    }

    *primaryAccumulator = damage;

    // Keep the live collision-region slot authoritative across checks,
        // without an integer-address slot-advance macro.
    PlayerCollisionRegionCreateRegionView **slot = activeB100;
    while (*slot != NULL)
    {

        if ((*slot)->type38 != 0 &&
            (*slot)->type38 != 2 &&
            (*slot)->type38 != 4)
            goto nextRegion;
        if ((*slot)->collisionDelay40 > 0)
            goto nextRegion;
        if ((*slot)->lifetime24 % (*slot)->interval34 != 0)
            goto nextRegion;

        if ((*slot)->radius08 == 0.0f)
        {
            if ((*slot)->angle20 == 0.0f)
            {
                if ((*slot)->centerX00 - (*slot)->halfWidth10 >
                        enemyBottomRight.x ||
                    (*slot)->centerX00 + (*slot)->halfWidth10 <
                        enemyTopLeft.x ||
                    (*slot)->centerY04 - (*slot)->halfHeight14 >
                        enemyBottomRight.y ||
                    (*slot)->BottomY() <
                        enemyTopLeft.y)
                    goto nextRegion;
            }
            else
            {
                // The completed shot bounds provide the two XY rotation workspaces.
                shotTopLeft.x = position->x - (*slot)->centerX00;
                shotTopLeft.y = position->y - (*slot)->centerY04;
                RotatePlayerCollisionVector(
                    reinterpret_cast<PlayerPosition *>(&shotBottomRight),
                    reinterpret_cast<PlayerPosition *>(&shotTopLeft),
                    -(*slot)->angle20);

                float halfWidth = hitbox->x * 0.5f;
                if (-(*slot)->halfWidth10 > halfWidth + shotBottomRight.x ||
                    (*slot)->halfWidth10 < shotBottomRight.x - halfWidth)
                    goto nextRegion;

                float halfHeight = hitbox->y * 0.5f;
                if (-(*slot)->halfHeight14 > halfHeight + shotBottomRight.y ||
                    (*slot)->halfHeight14 < shotBottomRight.y - halfHeight)
                    goto nextRegion;
            }
        }
        else
        {
            float radius = (*slot)->radius08;
            float yDelta = (*slot)->centerY04 - position->y;
            float xDelta = (*slot)->centerX00 - position->x;
            if (radius * radius <
                xDelta * xDelta + yDelta * yDelta)
                goto nextRegion;
        }

        damage = static_cast<int>(
            static_cast<unsigned int>(damage) +
            static_cast<unsigned int>((*slot)->value28));
        (*slot)->hitCount2C = static_cast<int>(
            static_cast<unsigned int>((*slot)->hitCount2C) +
            static_cast<unsigned int>((*slot)->value28));
        if ((*slot)->hitCap30 > 0 &&
            (*slot)->hitCap30 <= (*slot)->hitCount2C)
        {
            (*slot)->value28 = 0;
            damage = static_cast<int>(
                static_cast<unsigned int>(damage) +
                (static_cast<unsigned int>((*slot)->hitCap30) -
                 static_cast<unsigned int>((*slot)->hitCount2C)));
        }

        if ((*slot)->type38 == 4)
            *secondaryAccumulator = static_cast<int>(
                static_cast<unsigned int>(*secondaryAccumulator) +
                static_cast<unsigned int>((*slot)->value28));

nextRegion:
        ++slot;
    }

    return damage;
}

// --- Merged from src/PlayerDeath.cpp ---

// The original side allocation at +0x0C/+0x10/+0x14/+0x18 is the
// constructed 0x38-byte GameManagerSide, not a second side.
extern RngRuntimeView g_ReplayRng;

void Player::EnterDeathState()
{
    if (g_GameManager.frontFactory->GetTransitionBlockFlag())
        return;

    g_SoundPlayer.PlaySoundPositionedByIdx(SOUND_PICHUN, position.x);

    int counterStep = g_GameManager.rankTier;
    if (selector != 0)
        counterStep += g_GameManager.valueBC;

    if (header.state84 <= 1)
    {
        if (sideState->characterId == 8 &&
            scalar30388 >= 200.0f)
        {
            if (scalar30388 >= 400.0f)
            {
                if (!opponentState->enemyManager->FindActiveEnemyBySideCategory(3))
                {
                    opponentState->cardAttack->StartAttack(2, 2, 0, primaryShtFile->modePath2);
                    scalar30384 = 0.0f;
                    scalar30388 = 0.0f;
                    ConfigureState3Effect15();
                    return;
                }

                opponentState->cardAttack->StartAttack(1, 1, 0, primaryShtFile->modePath1);
                scalar30384 = 100.0f;
                scalar30388 = 100.0f;
                ConfigureState3Effect14();
                return;
            }
            if (scalar30388 >= 300.0f)
            {
                opponentState->cardAttack->StartAttack(1, 1, 0, primaryShtFile->modePath1);
                scalar30384 = 0.0f;
                scalar30388 = 0.0f;
                ConfigureState3Effect14();
                return;
            }

            if (scalar30388 >= 200.0f)
            {
                opponentState->cardAttack->StartAttack(0, 0, 0, primaryShtFile->modePath0);
                scalar30384 = 0.0f;
                scalar30388 = 0.0f;
                ConfigureState3Effect13();
                return;
            }
            return;
        }

        header.state84 = 0;
        g_GameManager.frontFactory->SelectOpponentSide(1 - sideIndex);
        sideState->effectManager->SpawnEffectInFixedSlot(
            TH09_EFFECT_PLAYER_DEATH_RING, reinterpret_cast<const EffectFloat3 *>(&position),
            4, 0xFF4040FFu);
    }
    else
    {
        int remaining = header.state84 - counterStep;
        if (remaining > 1)
        {
            header.state84 = remaining;
        }
        else
        {
            g_SoundPlayer.PlaySoundByIdx(SOUND_LOW_LIFE_WARNING, sideIndex != 0 ? 500 : -500);
            sideState->frontSide->ClearState(0);
            header.state84 = 1;
        }
    }

    updateState = 4;
    timer303C8 = 0;

    float angle = g_ReplayRng.GetRandomF32SignedInRange(3.1415927f);
    movement.movementAngle = angle;
    SetPolar2D(reinterpret_cast<Float2 *>(reinterpret_cast<Float3 *>(&movement.velocity)), angle, 1.0f);

    FRONT_NATIVE_TIMER(g_GameManager.frontFactory, sideIndex) = 60;
    FRONT_NATIVE_COLOR(g_GameManager.frontFactory, sideIndex) = 0x80FF0000u;

    Effect *vmHandle = focusEffect;
    if (vmHandle != NULL)
    {
        vmHandle->vms->SetInterrupt(1);
        Effect *active = secondaryEffect;
        focusEffect = NULL;
        active->active = 0;
        secondaryEffect = NULL;
    }

    reinterpret_cast<GameManagerValueCCView *>(&g_GameManager.rankElapsedFrames)->
        SubtractSaturating(1500);
    if (g_GameManager.rankTier > 4)
        g_GameManager.rankTier -= 2;
    else if (g_GameManager.rankTier > 2)
        --g_GameManager.rankTier;

    ownerState.Reset();
    header.Reset();
}

// --- Merged from src/PlayerGetUpdateState.cpp ---

typedef char PlayerUpdateStateAtObjectStart[
    (offsetof(Player, updateState) == 0) ? 1 : -1];

// This logical interface shares a three-byte physical getter with unrelated
// TH09 aliases. Byte equality does not identify its original owner or origin.
int Player::GetUpdateState()
{
    return updateState;
}

// --- Merged from src/PlayerLifecycle.cpp ---

extern Chain g_Chain;
extern ZunMemory g_ZunMemory;

// Native Player-owned Timer: the original registration initializes it at +0x303C8.
typedef char PlayerRegisterNativeTimerAt303C8[
    (offsetof(Player, timer303C8) == 0x303C8) ? 1 : -1];

Player *__fastcall PlayerRegisterChain(int playerType, int sideIndex, int selector)
{
    Player *player = static_cast<Player *>(
        g_ZunMemory.AddToRegistry(new Player, sizeof(Player),
                                  const_cast<char *>("PlayerInf")));

    memset(player, 0, sizeof(Player));
    player->timer303C8 = 0;
    player->InitializeType(playerType);

    player->sideState = &g_GameManager.sides[sideIndex];
    player->sideIndex = sideIndex;
    player->opponentState = &g_GameManager.sides[1 - sideIndex];
    player->selector = selector;

    player->calcChain = g_Chain.CreateElem(
        reinterpret_cast<ChainCallback>(Player::OnUpdate));
    player->calcChain->arg = player;
    player->calcChain->addedCallback =
        reinterpret_cast<ChainLifetimeCallback>(Player::AddedCallback);
    if (g_Chain.AddToCalcChain(player->calcChain, sideIndex + 15) == 0) {
        player->drawChainHighPrio = g_Chain.CreateElem(
            reinterpret_cast<ChainCallback>(Player::OnDrawHighPrio));
        player->drawChainLowPrio = g_Chain.CreateElem(
            reinterpret_cast<ChainCallback>(Player::OnDrawLowPrio));
        player->drawChainHighPrio->arg = player;
        player->drawChainLowPrio->arg = player;
        g_Chain.AddToDrawChain(player->drawChainHighPrio, sideIndex + 12);
        g_Chain.AddToDrawChain(player->drawChainLowPrio, sideIndex + 14);
    }
    return player;
}


extern PlayerShtFile *g_PlayerShtFilesBySide[2];

static int ReleasePlayerOwnedResources(Player *player)
{
    if (ShouldReleaseStageResources())
    {
        g_AnmManager->ReleaseAnm(player->sideIndex + 5);
        if (player->primaryShtFile != NULL)
        {
            g_ZunMemory.Free(player->primaryShtFile);
            player->primaryShtFile = NULL;
            g_PlayerShtFilesBySide[player->sideIndex] = NULL;
        }
    }
    return 0;
}

void __fastcall PlayerRelease(Player *player)
{
    if (player != NULL) {
        ReleasePlayerOwnedResources(player);
        g_Chain.Cut(player->drawChainHighPrio);
        player->drawChainHighPrio = NULL;
        g_Chain.Cut(player->drawChainLowPrio);
        player->drawChainLowPrio = NULL;
        g_Chain.Cut(player->calcChain);
        player->calcChain = NULL;
        operator delete(player);
    }
}

// --- Merged from src/PlayerLifecycleType.cpp ---

void Player::InitializeType(unsigned char playerType)
{
    this->playerType = playerType;
}

// --- Merged from src/PlayerOwnerStateReset.cpp ---

// The original 29-byte reset is a member of the actual Player+0x30410
// owner state, not an additional independently allocated 0x44-byte view.
typedef char PlayerOwnerPrepareResetNativeLayout[
    (sizeof(PlayerOwnerState) == 0x44 &&
     offsetof(PlayerOwnerState, timer20) == 0x20 &&
     offsetof(PlayerOwnerState, state) == 0x04 &&
     offsetof(PlayerOwnerState, state38) == 0x38) ? 1 : -1];

void PlayerOwnerState::PrepareReset()
{
    this->timer20 = 0;
    this->state = 0;
    this->state38 = 0;
}

// --- Merged from src/PlayerResourcePreload.cpp ---

struct PlayerPreloadSideTailView
{
    int characterId;
    int previousCharacterId;
    unsigned char unknown28[0x08];
    int mode30;
    unsigned char unknown34[0x24];
};

typedef char PlayerPreloadSideTailSizeIs38[
    (sizeof(PlayerPreloadSideTailView) == 0x38) ? 1 : -1];

const char *g_PlayerResourcePaths[16][6] = {
    { "pl00.sht", "pl00.anm", "pl00.ecl", "pl00.msg", "pl00_match.msg", "pl00b.anm" },
    { "pl01.sht", "pl01.anm", "pl01.ecl", "pl01.msg", "pl01_match.msg", "pl01b.anm" },
    { "pl02.sht", "pl02.anm", "pl02.ecl", "pl02.msg", "pl02_match.msg", "pl02b.anm" },
    { "pl03.sht", "pl03.anm", "pl03.ecl", "pl03.msg", "pl03_match.msg", "pl03b.anm" },
    { "pl04.sht", "pl04.anm", "pl04.ecl", "pl04.msg", "pl04_match.msg", "pl04b.anm" },
    { "pl05.sht", "pl05.anm", "pl05.ecl", "pl05.msg", "pl05_match.msg", "pl05b.anm" },
    { "pl06.sht", "pl06.anm", "pl06.ecl", "pl06.msg", "pl06_match.msg", "pl06b.anm" },
    { "pl07.sht", "pl07.anm", "pl07.ecl", "pl07.msg", "pl07_match.msg", "pl07b.anm" },
    { "pl08.sht", "pl08.anm", "pl08.ecl", "pl08.msg", "pl08_match.msg", "pl08b.anm" },
    { "pl09.sht", "pl09.anm", "pl09.ecl", "pl09.msg", "pl09_match.msg", "pl09b.anm" },
    { "pl10.sht", "pl10.anm", "pl10.ecl", "pl10.msg", "pl10_match.msg", "pl10b.anm" },
    { "pl11.sht", "pl11.anm", "pl11.ecl", "pl11.msg", "pl11_match.msg", "pl11b.anm" },
    { "pl12.sht", "pl12.anm", "pl12.ecl", "pl12.msg", "pl12_match.msg", "pl12b.anm" },
    { "pl13.sht", "pl13.anm", "pl13.ecl", "pl13.msg", "pl13_match.msg", "pl13b.anm" },
    { "pl14.sht", "pl14.anm", "pl14.ecl", "pl14.msg", "pl14_match.msg", "pl14b.anm" },
    { "pl15.sht", "pl15.anm", "pl15.ecl", "pl15.msg", "pl15_match.msg", "pl15b.anm" },
};

int PreloadPlayerAnmResources()
{
    AnmManager *anmManager = g_AnmManager;
    PlayerAnmManagerRawView *rawView =
        reinterpret_cast<PlayerAnmManagerRawView *>(anmManager);
    int slot = 5;
    PlayerPreloadSideTailView *side = reinterpret_cast<PlayerPreloadSideTailView *>(&g_GameManager.sides[0].characterId);

    // Two genuine 0x38-byte GameManager side records drive resource slots
    // five and six. Retail advances the live side pointer by its native
    // record stride and increments the signed ANM slot as an i386 DWORD.
    for (int i = 0; i < 2;
         ++i,
         side = reinterpret_cast<PlayerPreloadSideTailView *>(
             reinterpret_cast<unsigned int>(side) + sizeof(*side)),
         ++*reinterpret_cast<unsigned int *>(&slot))
    {
        if (rawView->GetAnmRawData(slot) != 0 &&
            side->characterId == side->previousCharacterId)
            continue;

        int pathIndex = side->mode30 != 0 ? 5 : 1;
        // The native source selector scales by six 32-bit path pointers;
        // retail does not impose a C++ bound on the shot-type word.
        if (anmManager->PreloadAnm(
                slot, (*reinterpret_cast<const char *const *>(
        reinterpret_cast<unsigned int>(&g_PlayerResourcePaths[0][0]) +
        static_cast<unsigned int>(side->characterId) * sizeof(g_PlayerResourcePaths[0]) +
        static_cast<unsigned int>(pathIndex) * sizeof(g_PlayerResourcePaths[0][0])))) == 0)
            return -1;

        anmManager = g_AnmManager;
        rawView = reinterpret_cast<PlayerAnmManagerRawView *>(anmManager);
    }

    return 0;
}

// --- Merged from src/PlayerResourceSubtract.cpp ---

void Player::SubtractResourceClamped(float amount)
{
    float value = scalar30388 - amount;
    if (value < 1.0f)
        scalar30388 = 1.0f;
    else
        scalar30388 = value;
}

// --- Merged from src/PlayerSetUpdateState.cpp ---

void Player::SetUpdateState(int state)
{
    updateState = state;
}

// --- Merged from src/PlayerSharedRewardLeaves.cpp ---

int FrontFactoryConstructView::GetTransitionBlockFlag()
{
    return transitionState11EA8;
}

void PlayerOwnerState::ApplyRewardWithStateAdvance(
    PlayerPosition *position,
    int value0, int value1, int value2, int value3)
{
    ++state38;
    ApplyReward(position, value0, value1, value2, value3);
}

// --- Merged from src/PlayerSharedRuntimeLeaves.cpp ---

// The original signed block flag at Front +0xE94C is the native
// message-runtime index at Front +0xE944 + message +0x08.
typedef char NativeFrontBlockedRuntimeIndexAtE94C[
    (offsetof(FrontFactoryConstructView, messageRuntimeE944) +
     offsetof(FrontMessageRuntimeView, currentIndex08) == 0xE94C) ? 1 : -1];

int FrontFactoryConstructView::IsBlocked()
{
    int value = messageRuntimeE944.currentIndex08;
    if (value >= 0 || value == -2)
        return 1;
    return 0;
}

// --- Merged from src/PlayerShortLeaves.cpp ---

void PlayerAnmVm::SetBlendModeAdditive()
{
    flagsWord = (flagsWord & ~0x20u) | 0x10u;
}

void PlayerAnmVm::SetBlendModeNormal()
{
    flagsWord &= ~0x30u;
}

// The Player preload leaf reads the original ANM loader's +4 file pointer;
// both owners use the same native layout.
typedef char PlayerAnmRawDataAt04[
    (offsetof(AnmLoaded, rawData04) == 0x04) ? 1 : -1];

void *PlayerAnmManagerRawView::GetAnmRawData(int anmIdx)
{
    return GetAnm(anmIdx)->rawData04;
}

void PlayerCollisionRegionCreateRegionView::Deactivate()
{
    active3C = 0;
}

// --- Merged from src/PlayerState3EffectSetup.cpp ---

// Player now includes the genuine collision-region producer
// declaration. Reuse its exact source-facing methods and 0xB0BC/+0xB100
// layout rather than redefining the same C++ classes in this source file.
typedef char PlayerState3NativeRegionProducer[
    (offsetof(Player, collisionRegionSentinel) ==
         offsetof(PlayerCollisionRegionCreateView, embeddedB0BC) &&
     offsetof(Player, activeB100) ==
         offsetof(PlayerCollisionRegionCreateView, activeB100)) ? 1 : -1];

Effect *Player::ConfigureState3Effect13()
{
    CreateCircleType1(
        reinterpret_cast<PlayerRegionPointView *>(&position),
        0.0f, 4.0f, 0x30, 0);
    CreateCircleType4(
        reinterpret_cast<PlayerRegionPointView *>(&position),
        0.0f, 4.0f, 2, 0x30, 0);
    SetUpdateState(3);
    timer303C8 = 0x30;
    return sideState->effectManager->SpawnEffect(
        TH09_EFFECT_PLAYER_STATE3_TIER1, reinterpret_cast<EffectFloat3 *>(&position), 1, 0xFFFFFFFF);
}

Effect *Player::ConfigureState3Effect14()
{
    CreateCircleType1(
        reinterpret_cast<PlayerRegionPointView *>(&position),
        0.0f, 4.0f, 0x40, 0);
    CreateCircleType4(
        reinterpret_cast<PlayerRegionPointView *>(&position),
        0.0f, 4.0f, 2, 0x40, 0);
    SetUpdateState(3);
    timer303C8 = 0x40;
    return sideState->effectManager->SpawnEffect(
        TH09_EFFECT_PLAYER_STATE3_TIER2, reinterpret_cast<EffectFloat3 *>(&position), 1, 0xFFFFFFFF);
}

Effect *Player::ConfigureState3Effect15()
{
    CreateCircleType1(
        reinterpret_cast<PlayerRegionPointView *>(&position),
        0.0f, 3.5f, 0x80, 0);
    CreateCircleType4(
        reinterpret_cast<PlayerRegionPointView *>(&position),
        0.0f, 3.5f, 2, 0x80, 0);
    SetUpdateState(3);
    timer303C8 = 0x80;
    return sideState->effectManager->SpawnEffect(
        TH09_EFFECT_PLAYER_STATE3_TIER3, reinterpret_cast<EffectFloat3 *>(&position), 1, 0xFFFFFFFF);
}
