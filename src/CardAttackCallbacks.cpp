#include "CardAttack.hpp"
#include "ZunMemory.hpp"
#include "EnemyManagerCardAttackSpawn.hpp"
#include "AnmManager.hpp"
#include "SoundPlayer.hpp"
#include "EnemyManager.hpp"
#include "FrontSide.hpp"
#include "Background.hpp"
#include "GameManagerValueCC.hpp"
#include <stddef.h>
#include <string.h>

// --- Merged from src/CardAttackBeginCallbacks.cpp ---

// The original +0x10 per-side Enemy manager is the same native 0x38-byte
// GameManager side slot shared by setup, ECL, and exact Enemy spawn owners.
typedef char CardAttackBeginNativeEnemySideOwner[
    (offsetof(GameManagerSide, enemyManager) == 0x10 &&
     sizeof(GameManagerSide) == 0x38 &&
     offsetof(GameManager, sides) == 0) ? 1 : -1];

extern ZunMemory g_ZunMemory;

// The attack source uses the actual GameManager 0x38-byte side records.
static __forceinline GameManagerSide &NativeCardAttackSide(int index)
{
    return *reinterpret_cast<GameManagerSide *>(
        reinterpret_cast<unsigned char *>(&g_GameManager.sides[0]) +
        static_cast<unsigned int>(index) * sizeof(g_GameManager.sides[0]));
}

int CardAttackBeginPl00Type0(CardAttack *cardAttack)
{
    CardAttackSpawnPosition position;
    cardAttack->extra1360 =
        g_ZunMemory.Alloc(0x2B8, ".\\pl\\pl00.cpp");
    static_cast<EnemyManagerCardAttackSpawnView *>(
        NativeCardAttackSide(cardAttack->sideIndex00).enemyManager)
        ->SpawnFromCardAttack(0, &position, 30, -2, 1000, 0);
    return 0;
}

int CardAttackBeginPl00Type1(CardAttack *cardAttack)
{
    CardAttackSpawnPosition position;
    cardAttack->extra1360 =
        g_ZunMemory.Alloc(0x2B8, ".\\pl\\pl00.cpp");
    static_cast<EnemyManagerCardAttackSpawnView *>(
        NativeCardAttackSide(cardAttack->sideIndex00).enemyManager)
        ->SpawnFromCardAttack(1, &position, 30, -2, 10000, 0);
    return 0;
}

int CardAttackBeginPl00Type2(CardAttack *cardAttack)
{
    CardAttackSpawnPosition position;
    cardAttack->extra1364 =
        g_ZunMemory.Alloc(0x2B8, ".\\pl\\pl00.cpp");
    static_cast<EnemyManagerCardAttackSpawnView *>(
        NativeCardAttackSide(cardAttack->sideIndex00).enemyManager)
        ->SpawnFromCardAttack(2, &position, 1400, -2, 1000, 0);
    return 0;
}

int CardAttackBeginPl01Type0(CardAttack *cardAttack)
{
    CardAttackSpawnPosition position;
    cardAttack->extra1360 =
        g_ZunMemory.Alloc(0x2B8, ".\\pl\\pl01.cpp");
    static_cast<EnemyManagerCardAttackSpawnView *>(
        NativeCardAttackSide(cardAttack->sideIndex00).enemyManager)
        ->SpawnFromCardAttack(0, &position, 30, -2, 1000, 0);
    return 0;
}

int CardAttackBeginPl01Type1(CardAttack *cardAttack)
{
    CardAttackSpawnPosition position;
    cardAttack->extra1360 =
        g_ZunMemory.Alloc(0x2B8, ".\\pl\\pl01.cpp");
    static_cast<EnemyManagerCardAttackSpawnView *>(
        NativeCardAttackSide(cardAttack->sideIndex00).enemyManager)
        ->SpawnFromCardAttack(1, &position, 30, -2, 10000, 0);
    return 0;
}

int CardAttackBeginPl01Type2(CardAttack *cardAttack)
{
    CardAttackSpawnPosition position;
    cardAttack->extra1364 =
        g_ZunMemory.Alloc(0x2B8, ".\\pl\\pl01.cpp");
    static_cast<EnemyManagerCardAttackSpawnView *>(
        NativeCardAttackSide(cardAttack->sideIndex00).enemyManager)
        ->SpawnFromCardAttack(2, &position, 1400, -2, 1000, 0);
    return 0;
}

// --- Merged from src/CardAttackEndCallbacks.cpp ---

extern ZunMemory g_ZunMemory;

int CardAttackEndFree1360(CardAttack *cardAttack)
{
    if (cardAttack->extra1360 != 0)
        g_ZunMemory.Free(cardAttack->extra1360);
    cardAttack->extra1360 = 0;
    return 0;
}

int CardAttackEndFree1364(CardAttack *cardAttack)
{
    if (cardAttack->extra1364 != 0)
        g_ZunMemory.Free(cardAttack->extra1364);
    cardAttack->extra1364 = 0;
    return 0;
}

// --- Merged from src/CardAttackStart.cpp ---

// The Player header starts at +0x24. Its native state7C/state80 and
// state8C/state90/state94 are exactly the HUD/attack values at
// +0xA0/+0xA4 and +0xB0/+0xB4/+0xB8, respectively.
typedef char CardAttackStartNativePlayerHeader[
    (offsetof(Player, header) == 0x24 &&
     offsetof(PlayerHeaderState, state7C) + 0x24 == 0xA0 &&
     offsetof(PlayerHeaderState, state80) + 0x24 == 0xA4 &&
     offsetof(PlayerHeaderState, state8C) + 0x24 == 0xB0 &&
     offsetof(PlayerHeaderState, state90) + 0x24 == 0xB4 &&
     offsetof(PlayerHeaderState, state94) + 0x24 == 0xB8 &&
     offsetof(Player, tableValue303F0) == 0x303F0) ? 1 : -1];

// The side's +0x00 Background owns both +0x1C/+0x20 transition words.
typedef char CardAttackStartNativeBackgroundTransition[
    (offsetof(Background, transitionMode) == 0x1C &&
     offsetof(Background, transitionFrames) == 0x20) ? 1 : -1];

// StartAttack reads the same full FrontSide HUD that exact OnDraw and
// OnUpdate own, including the 0x558-byte auxiliary VM region at +0xA678.
typedef char CardAttackStartNativeFrontAux[
    (offsetof(FrontSide, aux) == 0xA678 &&
     sizeof(FrontSideAux) == 0x558 &&
     offsetof(FrontSideAux, sideAnm) == 0 &&
     offsetof(FrontSideAux, vms) == 0x0C) ? 1 : -1];

// The exact StartAttack uses the GameManager side record itself; only the
// Player pointer needs the view that exposes the +0xA0/+0x303F0 counters.
typedef char CardAttackStartNativeSideRecord[
    (sizeof(CardAttackStartSideView) == 0x38 &&
     offsetof(CardAttackStartSideView, background) == 0 &&
     offsetof(CardAttackStartSideView, playerLifecycle) == 0x04 &&
     offsetof(CardAttackStartSideView, enemyManager) == 0x10 &&
     offsetof(CardAttackStartSideView, frontSide) == 0x18) ? 1 : -1];

// The original 0x20-byte value helper starts at the native GameManager
// rankElapsedFrames, whose +0x1C member is precisely canonical GameManager.exGaugeBonus.
// Its original method name/ABI are retained without a second GameManager.
typedef char CardAttackStartNativeManagerFields[
    (offsetof(GameManager, rankElapsedFrames) == 0xB0 &&
     offsetof(GameManager, exGaugeBonus) == 0xCC &&
     offsetof(GameManager, flags) == 0x134 &&
     sizeof(GameManager) == 0x390 &&
     offsetof(GameManagerValueCCView, value1C) == 0x1C) ? 1 : -1];

typedef int (*CardAttackBeginCallback)(CardAttack *cardAttack);

struct CardAttackCallbackRow
{
    CardAttackBeginCallback begin;
    CardAttackUpdateCallback update;
    CardAttackDrawCallback draw;
    CardAttackEndCallback end;
};

extern int __fastcall CardAttackBeginPl00Type0(CardAttack *cardAttack);
extern int __fastcall CardAttackBeginPl00Type1(CardAttack *cardAttack);
extern int __fastcall CardAttackBeginPl00Type2(CardAttack *cardAttack);
extern int __fastcall CardAttackBeginPl01Type0(CardAttack *cardAttack);
extern int __fastcall CardAttackBeginPl01Type1(CardAttack *cardAttack);
extern int __fastcall CardAttackBeginPl01Type2(CardAttack *cardAttack);
extern int __fastcall CardAttackUpdateAfter192(CardAttack *cardAttack);
extern int __fastcall CardAttackUpdateNoCategory3(CardAttack *cardAttack);
extern int __fastcall CardAttackEndFree1360(CardAttack *cardAttack);
extern int __fastcall CardAttackEndFree1364(CardAttack *cardAttack);
extern int __fastcall PlayerCheckState2();

CardAttackCallbackRow g_CardAttackCallbackRows[9] = {
    { CardAttackBeginPl00Type0, CardAttackUpdateAfter192,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1360) },
    { CardAttackBeginPl00Type1, CardAttackUpdateAfter192,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1360) },
    { CardAttackBeginPl00Type2, CardAttackUpdateNoCategory3,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1364) },
    { CardAttackBeginPl01Type0, CardAttackUpdateAfter192,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1360) },
    { CardAttackBeginPl01Type1, CardAttackUpdateAfter192,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1360) },
    { CardAttackBeginPl01Type2, CardAttackUpdateNoCategory3,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1364) },
    { CardAttackBeginPl01Type0, CardAttackUpdateAfter192,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1360) },
    { CardAttackBeginPl01Type1, CardAttackUpdateAfter192,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1360) },
    { CardAttackBeginPl01Type2, CardAttackUpdateNoCategory3,
      reinterpret_cast<CardAttackDrawCallback>(PlayerCheckState2),
      reinterpret_cast<CardAttackEndCallback>(CardAttackEndFree1364) },
};
// Attack dispatch reads the real 0x10-byte callback row directly from
// the original global begin/update/draw/end callback table.

typedef char CardAttackCallbackNativeRowSizeIs10[
    sizeof(CardAttackCallbackRow) == 0x10 ? 1 : -1];



void CardAttack::StartAttack(
    int callbackRow, int attackClass, int value, const char *text)
{
    int displayValue;
    if (attackClass < 2)
        displayValue = startOtherSideState08->playerLifecycle->header.state7C;
    else
        displayValue = startOtherSideState08->playerLifecycle->header.state80;

    reinterpret_cast<GameManagerValueCCView *>(
        &g_GameManager.rankElapsedFrames)->SubtractSaturating(500);

    if (attackClass == 2)
    {
        if (startSideState04->enemyManager->FindActiveEnemyBySideCategory(3) != 0)
            return;

        if (startOtherSideState08->enemyManager->FindActiveEnemyBySideCategory(3) != 0)
        {
            Enemy *enemy =
                startOtherSideState08->enemyManager->FindActiveEnemyBySideCategory(3);
            enemy->primaryFlagBits.forceDeath08 = 1;
            // Retail increments live signed Player header counters as native
            // 32-bit words, including their modulo-2^32 overflow behavior.
            ++*reinterpret_cast<unsigned int *>(
                &startOtherSideState08->playerLifecycle->header.state94);
        }
        ++*reinterpret_cast<unsigned int *>(
            &startOtherSideState08->playerLifecycle->header.state90);

        if (secondaryUpdate1334 != 0)
        {
            secondaryEnd133C(this);
            secondaryUpdate1334 = 0;
            secondaryDraw1338 = 0;
            secondaryEnd133C = 0;
        }

        secondaryRow1358 = callbackRow;
        secondaryValue1354 = value;
        secondaryPresentationCounterA8 = 1;
        secondaryClass135C = 2;
        strcpy(text18, text);

        g_CardAttackCallbackRows[secondaryRow1358].begin(
            this);
        secondaryUpdate1334 =
            g_CardAttackCallbackRows[secondaryRow1358].update;
        secondaryDraw1338 =
            g_CardAttackCallbackRows[secondaryRow1358].draw;
        secondaryEnd133C =
            g_CardAttackCallbackRows[secondaryRow1358].end;

        if (startOtherSideState08->playerLifecycle->header.state80 < 16)
            ++*reinterpret_cast<unsigned int *>(
            &startOtherSideState08->playerLifecycle->header.state80);
        if (startSideState04->playerLifecycle->header.state80 < 16)
            ++*reinterpret_cast<unsigned int *>(
            &startSideState04->playerLifecycle->header.state80);

        g_SoundPlayer.PlaySoundByIdx(SOUND_CAT_LOUD, 0);
    }
    else
    {
        if (primaryUpdate1328 != 0)
        {
            primaryEnd1330(this);
            primaryUpdate1328 = 0;
            primaryDraw132C = 0;
            primaryEnd1330 = 0;
        }

        primaryRow134C = callbackRow;
        primaryPresentationCounterA4 = 1;
        primaryValue1348 = value;
        primaryClass1350 = attackClass;
        strcpy(text18, text);
        ++*reinterpret_cast<unsigned int *>(
            &startOtherSideState08->playerLifecycle->header.state8C);

        g_CardAttackCallbackRows[primaryRow134C].begin(
            this);
        primaryUpdate1328 =
            g_CardAttackCallbackRows[primaryRow134C].update;
        primaryDraw132C =
            g_CardAttackCallbackRows[primaryRow134C].draw;
        primaryEnd1330 =
            g_CardAttackCallbackRows[primaryRow134C].end;

        if (startOtherSideState08->playerLifecycle->header.state7C < 16)
            ++*reinterpret_cast<unsigned int *>(
            &startOtherSideState08->playerLifecycle->header.state7C);

        g_SoundPlayer.PlaySoundByIdx(SOUND_CAT, 0);
    }

    presentationAnm14->SetAndExecuteScriptIdx(&secondaryVms5F4[0], 30);
    presentationAnm14->SetAndExecuteScriptIdx(&secondaryVms5F4[1], 31);
    presentationAnm14->SetAndExecuteScriptIdx(&secondaryVms5F4[2], 32);
    presentationAnm14->SetAndExecuteScriptIdx(&secondaryVms5F4[3], 33);
    presentationAnm14->SetAndExecuteScriptIdx(&secondaryVms5F4[4], 34);

    presentationAnm14->SetSprite(
        &secondaryVms5F4[3], displayValue / 10 + 25);
    presentationAnm14->SetSprite(
        &secondaryVms5F4[4], displayValue % 10 + 25);
    presentationAnm14->SetSprite(
        &secondaryVms5F4[2], attackClass + 21);

    g_GameManager.transitionBits |=
        1u << sideIndex00;
    timer98 = 0;

    startSideState04->background->transitionMode = 1;
    startSideState04->background->transitionFrames = 30;
    startOtherSideState08->background->transitionMode = 2;
    startOtherSideState08->background->transitionFrames = 30;

    if (sideIndex00 == 1)
    {
        startOtherSideState08->frontSide->aux.sideAnm->ExecuteAnmIdx(
            &startOtherSideState08->frontSide->aux.vms[0],
            startOtherSideState08->playerLifecycle->tableValue303F0);
        startOtherSideState08->frontSide->aux.sideAnm->ExecuteAnmIdx(
            &startOtherSideState08->frontSide->aux.vms[1],
            static_cast<int>(static_cast<unsigned int>(startOtherSideState08->playerLifecycle->tableValue303F0) + 1u));
    }
    else
    {
        startOtherSideState08->frontSide->aux.sideAnm->ExecuteAnmIdx(
            &startOtherSideState08->frontSide->aux.vms[0],
            static_cast<int>(static_cast<unsigned int>(startOtherSideState08->playerLifecycle->tableValue303F0) + 2u));
        startOtherSideState08->frontSide->aux.sideAnm->ExecuteAnmIdx(
            &startOtherSideState08->frontSide->aux.vms[1],
            static_cast<int>(static_cast<unsigned int>(startOtherSideState08->playerLifecycle->tableValue303F0) + 3u));
    }
}

// --- Merged from src/CardAttackUpdateAfter192.cpp ---

int CardAttackUpdateAfter192(CardAttack *cardAttack)
{
    return (cardAttack->timer98 > 192) != 0;
}

// --- Merged from src/CardAttackUpdateNoCategory3.cpp ---

extern GameManager g_GameManager;

int CardAttackUpdateNoCategory3(CardAttack *cardAttack)
{
    return g_GameManager.sides[cardAttack->sideIndex00]
                   .enemyManager
                   ->FindActiveEnemyBySideCategory(3) == NULL;
}
