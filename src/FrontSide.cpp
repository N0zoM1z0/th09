#include "FrontSide.hpp"
#include "GameManagerRuntimeView.hpp"
#include "Supervisor.hpp"
#include "AnmManager.hpp"
#include "ZunMemory.hpp"
#include <new>
#include <stdlib.h>
#include <string.h>
#include "Float3.hpp"
#include <d3d8.h>
#include <stddef.h>
#include "AsciiManager.hpp"
#include "FrontFactoryConstructView.hpp"
#include "FrontNativePanelVertices.hpp"
#include "ZunTimer.hpp"
#include "FrontMessageRuntimeView.hpp"

// --- Merged from src/FrontSide.cpp ---

// Target-bound TH09 FrontSide HUD owner; OnUpdate's complete 2381-byte
// replay includes every field/call relocation under pinned VC7.1 O2/Ob1.
#define TH09_GAME_MANAGER_TYPES_ONLY
#undef TH09_GAME_MANAGER_TYPES_ONLY



// Each HUD VM is the shared 0x2A4-byte ANM object, rather than a
// second opaque 0x2A4-byte layout with duplicate scalar and color names.
typedef char FrontSideNativeVmMemberPositions[
    (sizeof(AnmVm) == 0x2A4 &&
     offsetof(AnmVm, scale) == 0x18 &&
     offsetof(AnmVm, color1Script) == 0x1F0 &&
     offsetof(AnmVm, flagsWord) == 0x1F8 &&
     offsetof(AnmVm, pos) == 0x208 &&
     offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];

// The HUD reads its live counters and timers from the genuine Player.
// There is no independently allocated, padding-filled HUD Player view.
typedef char FrontSideNativePlayerFields[
    (offsetof(Player, header) +
        offsetof(PlayerHeaderState, state80) == 0xA4 &&
     offsetof(Player, header) +
        offsetof(PlayerHeaderState, state84) == 0xA8 &&
     offsetof(Player, scalar30384) == 0x30384 &&
     offsetof(Player, scalar30388) == 0x30388 &&
     offsetof(Player, ownerState) +
        offsetof(PlayerOwnerState, state) == 0x30414 &&
     offsetof(Player, ownerState) +
        offsetof(PlayerOwnerState, maxValue) == 0x30420 &&
     offsetof(Player, ownerState) +
        offsetof(PlayerOwnerState, timer14) == 0x30424 &&
     offsetof(Player, ownerState) +
        offsetof(PlayerOwnerState, timer20) == 0x30430) ? 1 : -1];

typedef GameManagerSide FrontSideSideStateView;

typedef char FrontSideSideStateSizeIs38[
    (sizeof(FrontSideSideStateView) == 0x38) ? 1 : -1];
// Both HUD counters and the score word are genuine members of the shared
// GameManager per-side 0xA0 record; do not retain a smaller second view.
typedef char FrontSideNativeRuntimeLayout[
    (offsetof(FrontSideSideStateView, runtime) == 0x1C &&
     sizeof(GameSideRuntime) == 0xA0 &&
     offsetof(GameSideRuntime, value04) == 0x04 &&
     offsetof(GameSideRuntime, counter14) == 0x14) ? 1 : -1];

// The HUD and the rest of gameplay share the one 0x390-byte GameManager.
typedef char FrontSideNativeGameManagerFields[
    (sizeof(GameManager) == 0x390 &&
     offsetof(GameManager, sides) == 0 &&
     offsetof(GameManager, stageNumber) == 0xFC &&
     offsetof(GameManager, side0WinCount) == 0x108 &&
     offsetof(GameManager, side1WinCount) == 0x10C &&
     offsetof(GameManager, gameMode) == 0x118) ? 1 : -1];

// The periodic HUD indicators use the genuine 12-byte ZunTimer object;
// its integer getter and modulo operator have independent original owners.
typedef char FrontSideNativeTimerRoles[
    (sizeof(ZunTimer) == 0x0C &&
     offsetof(FrontSide, updateTimer) == 0xABDC &&
     (offsetof(Player, ownerState) + offsetof(PlayerOwnerState, timer20)) == 0x30430) ? 1 : -1];

extern Chain g_Chain;
extern GameManager g_GameManager;

const char *g_FrontSideAuxPaths[3] = {
    "pl06_fc_s.anm",
    "pl06b_fc_s.anm",
    NULL,
};

// The HUD's VM groups, the GameManager side records, and the auxiliary
// resource paths are already declared with their native array layouts.

static int ReleaseOptionalAnm(FrontSide *frontSide)
{
    if (frontSide->aux.optionalAnm != NULL)
        g_AnmManager->ReleaseAnm(7);
    return 0;
}

int FrontSide::AddedCallback(FrontSide *frontSide)
{
    frontSide->frontAnm = g_AnmManager->GetAnm(10);
    if (frontSide->frontAnm == NULL)
        return -1;

    int sideIndex = frontSide->sideIndex;
    frontSide->aux.sideAnm =
        g_AnmManager->GetAnm(static_cast<int>(
            static_cast<unsigned int>(sideIndex) + 5u));

    FrontSideSideStateView *side = frontSide->sideState;
    if (sideIndex == 0 &&
        g_GameManager.stageNumber == 8 && side->characterId == 6)
    {
        frontSide->aux.optionalAnm =
            g_AnmManager->PreloadAnm(
                7, (g_FrontSideAuxPaths[g_GameManager.sides[0].auxPathIndex]));
        if (frontSide->aux.optionalAnm == NULL)
            return -1;
    }

    for (unsigned int i = 0; i < 11; ++i)
    {
        frontSide->frontAnm->ExecuteAnmIdx(&(frontSide->statusVms[i]), i + 7);
        // The visible HUD position pair is owned by that same genuine VM.
        (frontSide->statusVms[i]).pos2 =
            (frontSide->statusVms[i]).pos;
    }
    for (unsigned int i = 0; i < 5; ++i)
        frontSide->frontAnm->ExecuteAnmIdx(&(frontSide->stockVms[i]), i + 35);
    for (unsigned int i = 0; i < 7; ++i)
        frontSide->frontAnm->ExecuteAnmIdx(&(frontSide->gaugeVms[i]), i + 52);
    for (unsigned int i = 0; i < 10; ++i)
        frontSide->frontAnm->ExecuteAnmIdx(&(frontSide->scoreVms[i]), i + 20);
    frontSide->frontAnm->ExecuteAnmIdx(&frontSide->vm3CBC, 59);

    if (!g_GameManager.IsGameMode2())
    {
        for (unsigned int i = 0; i < 7; ++i)
            frontSide->frontAnm->ExecuteAnmIdx(&(frontSide->rankVms[i]), i + 40);
    }
    for (unsigned int i = 0; i < 5; ++i)
        frontSide->frontAnm->ExecuteAnmIdx(&(frontSide->counterVms[i]), i + 47);

    frontSide->updateTimer = 0;
    memset(&frontSide->vm59C8, 0, sizeof(frontSide->vm59C8));
    return 0;
}

int FrontSide::Reset()
{
    memset(this, 0, sizeof(FrontSide));
    return 0;
}

FrontSide *FrontSide::Create(int sideIndex)
{
    FrontSide *frontSide = static_cast<FrontSide *>(
        g_ZunMemory.AddToRegistry(new FrontSide, sizeof(FrontSide), "FrontSideInf"));
    frontSide->Reset();

    frontSide->sideState = &(g_GameManager.sides[sideIndex]);
    frontSide->sideIndex = sideIndex;
    frontSide->otherSideState = &(g_GameManager.sides[static_cast<int>(1u - static_cast<unsigned int>(sideIndex))]);

    frontSide->calcChain =
        g_Chain.CreateElem(reinterpret_cast<ChainCallback>(FrontSide::OnUpdate));
    frontSide->calcChain->arg = frontSide;
    frontSide->calcChain->addedCallback =
        reinterpret_cast<ChainLifetimeCallback>(FrontSide::AddedCallback);
    if (g_Chain.AddToCalcChain(frontSide->calcChain, static_cast<int>(static_cast<unsigned int>(sideIndex) + 23u)) != 0)
        return NULL;

    frontSide->drawChain =
        g_Chain.CreateElem(reinterpret_cast<ChainCallback>(FrontSide::OnDraw));
    frontSide->drawChain->arg = frontSide;
    g_Chain.AddToDrawChain(frontSide->drawChain, static_cast<int>(static_cast<unsigned int>(sideIndex) + 26u));
    return frontSide;
}

void FrontSide::Destroy(FrontSide *frontSide)
{
    if (frontSide == NULL)
        return;

    ReleaseOptionalAnm(frontSide);
    g_Chain.Cut(frontSide->drawChain);
    g_Chain.Cut(frontSide->calcChain);
    operator delete(frontSide);
}

void FrontSide::LoadScript67()
{
    this->frontAnm->ExecuteAnmIdx(&this->vm59C8, 67);
}

void FrontSide::ResetTransitionState()
{
    this->updateTimer = 0;
    if (this->aux.unknown554 != 0)
    {
        this->aux.unknown554 = 2;
        this->transitionTimer = 30;
    }
}

void FrontSide::ActivateMeterVms()
{
    this->frontAnm->ExecuteAnmIdx(&this->meterVms[0], 68);
    this->frontAnm->ExecuteAnmIdx(&this->meterVms[1], 69);
    this->frontAnm->ExecuteAnmIdx(&this->meterVms[2], 70);
    this->frontAnm->ExecuteAnmIdx(&this->meterVms[3], 71);
    this->transitionState = 1;
}

void FrontSide::DeactivateMeterVms()
{
    this->meterVms[0].SetInterrupt(1);
    this->meterVms[1].SetInterrupt(1);
    this->meterVms[2].SetInterrupt(1);
    this->meterVms[3].SetInterrupt(1);
    this->transitionState = 0;
}

int FrontSide::UpdateMeterHundreds(int level)
{
    this->frontAnm->ExecuteAnmIdx(&this->markerVms[0], 72);
    this->frontAnm->ExecuteAnmIdx(&this->markerVms[1], 73);
    this->frontAnm->ExecuteAnmIdx(&this->markerVms[2], 74);
    return this->frontAnm->SetSprite(&this->markerVms[2], static_cast<int>(static_cast<unsigned int>(level) + 53u));
}

void FrontSide::ClearState(int value)
{
    this->frontAnm->ExecuteAnmIdx(&this->stateVms[0], 75);
    this->frontAnm->ExecuteAnmIdx(&this->stateVms[1], static_cast<int>(static_cast<unsigned int>(value) + 76u));
}

void FrontSide::ResetPatternTiming()
{
    this->frontAnm->ExecuteAnmIdx(&this->vm7430, 78);
}

int FrontSide::SetPatternTiming(int frames)
{
    this->frontAnm->ExecuteAnmIdx(&this->timingVms[0], 79);
    this->frontAnm->ExecuteAnmIdx(&this->timingVms[1], 80);
    this->frontAnm->ExecuteAnmIdx(&this->timingVms[2], 81);
    this->frontAnm->ExecuteAnmIdx(&this->timingVms[3], 82);
    this->frontAnm->ExecuteAnmIdx(&this->timingVms[4], 83);
    this->frontAnm->ExecuteAnmIdx(&this->timingVms[5], 84);
    return this->SetTimingDigits(frames);
}

int FrontSide::SetTimingDigits(int frames)
{
    if (frames < 0)
    {
        memset(&this->timingVms[0], 0, sizeof(AnmVm));
        memset(&this->timingVms[1], 0, sizeof(AnmVm));
        memset(&this->timingVms[2], 0, sizeof(AnmVm));
        memset(&this->timingVms[3], 0, sizeof(AnmVm));
        memset(&this->timingVms[4], 0, sizeof(AnmVm));
        memset(&this->timingVms[5], 0, sizeof(AnmVm));
        return 0;
    }

    int minutes = frames / 60;
    int seconds = frames % 60;
    int savedMinutes = minutes;
    int hundreds = minutes / 100;
    if (hundreds == 0)
    {
        memset(&this->timingVms[0], 0, sizeof(AnmVm));
        minutes = savedMinutes;
    }
    else
    {
        this->frontAnm->SetSprite(&this->timingVms[0], hundreds + 53);
    }

    this->frontAnm->SetSprite(&this->timingVms[1], minutes / 10 % 10 + 53);
    this->frontAnm->SetSprite(&this->timingVms[2], minutes % 10 + 53);
    int scaledSeconds = 100 * seconds;
    this->frontAnm->SetSprite(&this->timingVms[4], scaledSeconds / 60 / 10 + 53);
    return this->frontAnm->SetSprite(&this->timingVms[5], scaledSeconds / 60 % 10 + 53);
}

int FrontSide::OnUpdate(FrontSide *frontSide)
{
    g_Supervisor.SelectSide(frontSide->sideIndex);

    for (int i = 0; i < 11; ++i)
        g_AnmManager->ExecuteScript(&(frontSide->statusVms[i]));

    int value = frontSide->sideState->playerLifecycle->ownerState.state;
    if (value > 999)
        value = 999;

    if (value >= 100)
    {
        frontSide->frontAnm->SetSprite(&frontSide->statusVms[2], value / 100 + 8);
        (&frontSide->statusVms[2])->drawEnabled = 1;
    }
    else
    {
        (&frontSide->statusVms[2])->drawEnabled = 0;
    }

    if (value >= 10)
    {
        frontSide->frontAnm->SetSprite(&frontSide->statusVms[3], value / 10 % 10 + 8);
        (&frontSide->statusVms[3])->drawEnabled = 1;
    }
    else
    {
        (&frontSide->statusVms[3])->drawEnabled = 0;
    }
    frontSide->frontAnm->SetSprite(&frontSide->statusVms[4], value % 10 + 8);

    Player *pulsePlayer = frontSide->sideState->playerLifecycle;
    if (pulsePlayer->ownerState.timer20 > 0 && pulsePlayer->ownerState.timer20 < 20)
    {
        if (static_cast<int>(pulsePlayer->ownerState.timer20) & 1)
        {
            for (int i = 4; i != 0; --i)
            {
                AnmVmScriptColor &color = (frontSide->statusVms[5 - i]).color1Script;
                color.r = 0xFF;
                color.g = 0x00;
                color.b = 0x00;
            }
        }
        else
        {
            for (int i = 4; i != 0; --i)
            {
                AnmVmScriptColor &color = (frontSide->statusVms[5 - i]).color1Script;
                color.r = 0xFF;
                color.g = 0xFF;
                color.b = 0xFF;
            }
        }
    }
    else
    {
        for (int i = 4; i != 0; --i)
        {
            AnmVmScriptColor &color = (frontSide->statusVms[5 - i]).color1Script;
            color.r = 0xD0;
            color.g = 0x80;
            color.b = 0x80;
        }
    }

    int score = frontSide->sideState->playerLifecycle->ownerState.maxValue;
    int remaining = score % 100000;
    frontSide->frontAnm->SetSprite(&frontSide->statusVms[5], score / 100000 + 8);
    frontSide->frontAnm->SetSprite(&frontSide->statusVms[6], remaining / 10000 + 8);
    remaining %= 10000;
    frontSide->frontAnm->SetSprite(&frontSide->statusVms[7], remaining / 1000 + 8);
    remaining %= 1000;
    frontSide->frontAnm->SetSprite(&frontSide->statusVms[8], remaining / 100 + 8);
    remaining %= 100;
    frontSide->frontAnm->SetSprite(&frontSide->statusVms[9], remaining / 10 + 8);
    frontSide->frontAnm->SetSprite(&frontSide->statusVms[10], remaining % 10 + 8);

    int wideValue = frontSide->sideState->runtime->value04;
    if (wideValue >= 100000000)
    {
        frontSide->frontAnm->SetSprite(&frontSide->scoreVms[0], wideValue / 100000000 + 8);
        wideValue %= 100000000;
        (&frontSide->scoreVms[0])->drawEnabled = 1;
    }
    else
    {
        (&frontSide->scoreVms[0])->drawEnabled = 0;
    }
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[1], wideValue / 10000000 + 8);
    wideValue %= 10000000;
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[2], wideValue / 1000000 + 8);
    wideValue %= 1000000;
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[3], wideValue / 100000 + 8);
    wideValue %= 100000;
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[4], wideValue / 10000 + 8);
    wideValue %= 10000;
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[5], wideValue / 1000 + 8);
    wideValue %= 1000;
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[6], wideValue / 100 + 8);
    wideValue %= 100;
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[7], wideValue / 10 + 8);
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[8], wideValue % 10 + 8);
    frontSide->frontAnm->SetSprite(&frontSide->scoreVms[9], static_cast<int>(static_cast<unsigned int>(frontSide->sideState->runtime->counter14) + 8u));
    g_AnmManager->ExecuteScriptArray(frontSide->scoreVms, 10);

    int stock = frontSide->sideState->playerLifecycle->header.state84;
    for (int i = 0; i < 5; ++i)
    {
        g_AnmManager->ExecuteScript(&(frontSide->stockVms[i]));
        int shown = stock >= 2 ? 2 : stock;
        frontSide->frontAnm->SetSprite(&(frontSide->stockVms[i]), shown + 35);
        // The real signed HUD stock value is decremented as an i386
        // DWORD before the original negative/zero clamp. Preserve the
        // wrap result for even the native INT_MIN edge case.
        stock = static_cast<int>(static_cast<unsigned int>(stock) - 2u);
        if (stock < 0)
            stock = 0;
    }

    for (int i = 0; i < 7; ++i)
        g_AnmManager->ExecuteScript(&(frontSide->gaugeVms[i]));
    FrontSideSideStateView *side = frontSide->sideState;
    (&frontSide->gaugeVms[0])->scale.x = side->playerLifecycle->scalar30388 * 0.0025f;
    (&frontSide->gaugeVms[1])->scale.x = side->playerLifecycle->scalar30384 * 0.0025f;

    AnmVmScriptColor &meter0Color = (&frontSide->gaugeVms[1])->color1Script;
    if (side->playerLifecycle->scalar30384 >= 400.0f)
        meter0Color.d3dColor = (frontSide->updateTimer % 2) ? 0xFFFFFFFFU : 0xFFFF0000U;
    else if (side->playerLifecycle->scalar30384 >= 300.0f)
        meter0Color.d3dColor = (frontSide->updateTimer % 2) ? 0xFFF0F000U : 0xFFF0F0C0U;
    else if (side->playerLifecycle->scalar30384 >= 200.0f)
        meter0Color.d3dColor = (frontSide->updateTimer % 2) ? 0xFFF0F000U : 0xFFC0C0C0U;
    else if (side->playerLifecycle->scalar30384 >= 100.0f)
        meter0Color.d3dColor = (frontSide->updateTimer % 2) ? 0xFFF0F080U : 0xFFC0C0C0U;
    else
        meter0Color.d3dColor = 0xFFC0C0C0U;

    AnmVmScriptColor &meter1Color = (&frontSide->gaugeVms[0])->color1Script;
    if (side->playerLifecycle->scalar30388 >= 400.0f)
        meter1Color.d3dColor = 0xFFC08080U;
    else if (side->playerLifecycle->scalar30388 >= 300.0f)
        meter1Color.d3dColor = 0xFFB08080U;
    else if (side->playerLifecycle->scalar30388 >= 200.0f)
        meter1Color.d3dColor = 0xFFA08080U;
    else
        meter1Color.d3dColor = 0xFF808080U;

    int gaugeValue = side->playerLifecycle->header.state7C;
    int gaugeRemainder = gaugeValue % 10;
    frontSide->frontAnm->SetSprite(&frontSide->gaugeVms[3], gaugeValue / 10 + 8);
    frontSide->frontAnm->SetSprite(&frontSide->gaugeVms[4], gaugeRemainder + 8);
    gaugeValue = frontSide->sideState->playerLifecycle->header.state80;
    gaugeRemainder = gaugeValue % 10;
    frontSide->frontAnm->SetSprite(&frontSide->gaugeVms[5], gaugeValue / 10 + 8);
    frontSide->frontAnm->SetSprite(&frontSide->gaugeVms[6], gaugeRemainder + 8);

    g_AnmManager->ExecuteScript(&frontSide->aux.vms[0]);
    g_AnmManager->ExecuteScript(&frontSide->aux.vms[1]);
    (&frontSide->vm3CBC)->scale.x = static_cast<float>(frontSide->sideState->playerLifecycle->ownerState.timer14) * (1.0f / 105.0f);
    g_AnmManager->ExecuteScript(&frontSide->vm3CBC);
    g_AnmManager->ExecuteScript(&frontSide->vm59C8);
    g_AnmManager->ExecuteScript(&frontSide->meterVms[0]);
    frontSide->frontAnm->SetSprite(
        &frontSide->meterVms[1], static_cast<int>(frontSide->sideState->playerLifecycle->scalar30384) / 100 + 53);
    g_AnmManager->ExecuteScript(&frontSide->meterVms[1]);
    frontSide->frontAnm->SetSprite(
        &frontSide->meterVms[2], static_cast<int>(frontSide->sideState->playerLifecycle->scalar30388) / 100 + 53);
    g_AnmManager->ExecuteScript(&frontSide->meterVms[2]);
    g_AnmManager->ExecuteScript(&frontSide->meterVms[3]);
    g_AnmManager->ExecuteScriptArray(frontSide->markerVms, 3);
    g_AnmManager->ExecuteScriptArray(frontSide->stateVms, 2);
    g_AnmManager->ExecuteScriptArray(frontSide->timingVms, 6);
    g_AnmManager->ExecuteScript(&frontSide->vm7430);

    // Both marker counts are the consecutive native GameManager DWORDs at
    // +0x108/+0x10C. The live HUD side selects the count without copying
    // or adding a new bounds gate.
    if (!g_GameManager.IsGameMode2())
    {
        int rankIndex = 0;
        for (; rankIndex < static_cast<int>((g_GameManager.sides[frontSide->sideIndex]).runtime->value00); ++rankIndex)
            (&(frontSide->rankVms[rankIndex]))->drawEnabled = 1;
        for (; static_cast<unsigned int>(rankIndex) < 7; ++rankIndex)
            (&(frontSide->rankVms[rankIndex]))->drawEnabled = 0;
        g_AnmManager->ExecuteScriptArray(frontSide->rankVms, 7);
    }

    const int *markerCounts = &g_GameManager.side0WinCount;
    int markerCount = markerCounts[frontSide->sideIndex];
    if (markerCount > 5)
        markerCount = 5;
    int markerIndex = 0;
    for (; markerIndex < markerCount; ++markerIndex)
        (&(frontSide->counterVms[markerIndex]))->drawEnabled = 1;
    for (; static_cast<unsigned int>(markerIndex) < 5; ++markerIndex)
        (&(frontSide->counterVms[markerIndex]))->drawEnabled = 0;
    g_AnmManager->ExecuteScriptArray(frontSide->counterVms, 5);

    if (frontSide->aux.unknown554 == 1)
    {
        frontSide->transitionTimer++;
    }
    else if (frontSide->aux.unknown554 == 2)
    {
        frontSide->transitionTimer--;
        if (frontSide->transitionTimer <= 0)
            frontSide->aux.unknown554 = 0;
    }
    frontSide->updateTimer++;
    return 1;
}

// --- Merged from src/FrontSideDraw.cpp ---

typedef unsigned char u8;
typedef unsigned int u32;

typedef char FrontSideDrawFloat3SizeIs0C[
    (sizeof(Float3) == 0x0C) ? 1 : -1];

// HUD cursors are the +0x208 position member of the real AnmVm.
typedef char FrontSideDrawNativePositionCursor[
    (sizeof(AnmVm) == 0x2A4 &&
     offsetof(AnmVm, pos) == 0x208 &&
     offsetof(AnmVm, pos2) == 0x288 &&
     offsetof(AnmVm, pos2) - offsetof(AnmVm, pos) == 0x80)
        ? 1 : -1];

// The HUD stores the genuine shared 0x38-byte side record at +A670,
// whose native Player points to the original position at +1B88.
typedef char FrontSideDrawNativeSideAndPlayer[
    (offsetof(FrontSide, sideState) == 0xA670 &&
     offsetof(GameManagerSide, playerLifecycle) == 0x04 &&
     offsetof(Player, position) == 0x1B88) ? 1 : -1];


typedef char FrontSideDrawSupervisorDeviceAt08[
    (offsetof(Supervisor, d3dDevice) == 0x08) ? 1 : -1];
typedef char FrontSideDrawSupervisorViewportsAt78[
    (offsetof(Supervisor, cameras) == 0x78) ? 1 : -1];
typedef char FrontSideDrawShakeAt160[
    (offsetof(Supervisor, cameras) +
     offsetof(SupervisorCtorArrayElement, screenShakeOffset) ==
     0x160) ? 1 : -1];

struct FrontSideDrawVertex
{
    FrontSideDrawVertex();
    Float3 pos;
    float rhw;
    u32 diffuse;
};
typedef char FrontSideDrawVertexSizeIs14[
    (sizeof(FrontSideDrawVertex) == 0x14) ? 1 : -1];

// Each HUD cursor is the genuine +0x208 AnmVm::pos subobject.
// Recover its owning native VM through the verified member offset;
// every pos2 access remains a member of that same original VM.


// HUD position cursors advance through the original 0x2A4-byte
// AnmVm allocation; the Supervisor viewport uses the genuine native
// 0xF0-byte camera array and unchanged unsigned side index.
int FrontSide::OnDraw(FrontSide *frontSide)
{
    int i;

    g_Supervisor.cameras[static_cast<unsigned int>(frontSide->sideIndex)].screenShakeOffset.x = 0.0f;
    g_Supervisor.cameras[static_cast<unsigned int>(frontSide->sideIndex)].screenShakeOffset.y = 0.0f;
    g_Supervisor.ConfigureScreenViewport(frontSide->sideIndex);

    AnmVm *statusVm = &frontSide->statusVms[0];
    for (i = 0; i < 11; ++i, statusVm = statusVm + 1)
    {
        statusVm->pos.x = g_GameManager.TransformPopupX(statusVm->pos2.x);
        statusVm->pos.y = g_GameManager.TransformPopupY(statusVm->pos2.y);
        statusVm->pos.z = 0.0f;
        g_AnmManager->Draw2D(statusVm);
    }

    Float3 *cursor = &frontSide->stockVms[0].pos;
    for (i = 0; i < 5; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        cursor->z = 0.0f;
        g_AnmManager->Draw2D(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    cursor = &frontSide->gaugeVms[0].pos;
    for (i = 0; i < 7; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        cursor->z = 0.0f;
        g_AnmManager->Draw2D(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    cursor = &frontSide->aux.vms[0].pos;
    for (i = 0; i < 2; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        cursor->z = 0.0f;
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    frontSide->vm3CBC.pos.x = g_GameManager.TransformPopupX(frontSide->vm3CBC.pos2.x);
    frontSide->vm3CBC.pos.y = g_GameManager.TransformPopupY(frontSide->vm3CBC.pos2.y);
    frontSide->vm3CBC.pos.z = 0.0f;
    g_AnmManager->DrawNoRotation(&frontSide->vm3CBC);

    cursor = &frontSide->scoreVms[0].pos;
    for (i = 0; i < 10; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        cursor->z = 0.0f;
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    frontSide->vm59C8.pos.x = g_GameManager.TransformPopupX(frontSide->vm59C8.pos2.x);
    frontSide->vm59C8.pos.y = g_GameManager.TransformPopupY(frontSide->vm59C8.pos2.y);
    g_AnmManager->DrawNoRotation(&frontSide->vm59C8);

    cursor = &frontSide->meterVms[0].pos;
    for (i = 0; i < 4; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(
            frontSide->sideState->playerLifecycle->position.x +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(
            frontSide->sideState->playerLifecycle->position.y +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    cursor = &frontSide->markerVms[0].pos;
    for (i = 0; i < 3; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(
            frontSide->sideState->playerLifecycle->position.x +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(
            frontSide->sideState->playerLifecycle->position.y +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        if (frontSide->transitionState != 0)
            cursor->y -= 24.0f;
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    cursor = &frontSide->timingVms[0].pos;
    for (i = 0; i < 6; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(
            frontSide->sideState->playerLifecycle->position.x +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(
            frontSide->sideState->playerLifecycle->position.y +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    cursor = &frontSide->stateVms[0].pos;
    for (i = 0; i < 2; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(
            frontSide->sideState->playerLifecycle->position.x +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(
            frontSide->sideState->playerLifecycle->position.y +
            reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    cursor = &frontSide->vm7430.pos;
    GameManagerSide *singleSide = frontSide->sideState;
    cursor->x = g_GameManager.TransformPopupX(
        singleSide->playerLifecycle->position.x +
        frontSide->vm7430.pos2.x);
    cursor->y = g_GameManager.TransformPopupY(
        singleSide->playerLifecycle->position.y +
        frontSide->vm7430.pos2.y);
    g_AnmManager->DrawNoRotation(&frontSide->vm7430);

    cursor = &frontSide->rankVms[0].pos;
    for (i = 0; i < 7; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        g_AnmManager->DrawNoRotation(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    cursor = &frontSide->counterVms[0].pos;
    for (i = 0; i < 5; ++i, cursor = reinterpret_cast<Float3 *>(reinterpret_cast<unsigned char *>(cursor) + sizeof(AnmVm)))
    {
        cursor->x = g_GameManager.TransformPopupX(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.x);
        cursor->y = g_GameManager.TransformPopupY(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos))->pos2.y);
        g_AnmManager->Draw2D(reinterpret_cast<AnmVm *>(reinterpret_cast<unsigned char *>(cursor) - offsetof(AnmVm, pos)));
    }

    if (frontSide->aux.unknown554 != 0)
    {
        FrontSideDrawVertex vertices[4];

        float transitionTime;
        if (static_cast<float>(frontSide->transitionTimer) >= 30.0f)
            transitionTime = 30.0f;
        else
            transitionTime = static_cast<float>(frontSide->transitionTimer);

        float direction = 1.0f;
        if (frontSide->aux.unknown554 != 1)
            direction = -1.0f;

        g_AnmManager->FlushVertexBuffer();

        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        g_Supervisor.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        g_Supervisor.d3dDevice->SetVertexShader(
            D3DFVF_XYZRHW | D3DFVF_DIFFUSE);

        transitionTime *= 14.933333f;
        float edgeX = direction * -144.0f;

        // Keep these two vertical strips in one built-in-comma full-expression.
        // Each Float3 is copied immediately, but its lifetime lasts through
        // the second draw. Casts to void ensure the comma operators are built-in.
        // This is a reconstruction boundary, not a claim about original macros.
        (void)(vertices[0].pos = Float3(
            g_GameManager.TransformPopupX(edgeX),
            g_GameManager.TransformPopupY(0.0f),
            0.0f)),
        (void)(direction *= 144.0f),
        (void)(vertices[1].pos = Float3(
            g_GameManager.TransformPopupX(direction),
            g_GameManager.TransformPopupY(0.0f),
            0.0f)),
        (void)(vertices[2].pos = Float3(
            g_GameManager.TransformPopupX(edgeX),
            g_GameManager.TransformPopupY(transitionTime),
            0.0f)),
        (void)(vertices[0].diffuse =
            vertices[1].diffuse =
            vertices[2].diffuse = 0xFF000000u),
        (void)(vertices[0].rhw =
            vertices[1].rhw =
            vertices[2].rhw = 1.0f),
        (void)(g_Supervisor.d3dDevice->DrawPrimitiveUP(
            D3DPT_TRIANGLESTRIP, 1, vertices, sizeof(FrontSideDrawVertex))),
        (void)(transitionTime =
            448.0f -
            static_cast<float>(frontSide->transitionTimer) * 14.933333f),
        (void)(vertices[0].pos = Float3(
            g_GameManager.TransformPopupX(edgeX),
            g_GameManager.TransformPopupY(448.0f),
            0.0f)),
        (void)(vertices[1].pos = Float3(
            g_GameManager.TransformPopupX(direction),
            g_GameManager.TransformPopupY(448.0f),
            0.0f)),
        (void)(vertices[2].pos = Float3(
            g_GameManager.TransformPopupX(direction),
            g_GameManager.TransformPopupY(transitionTime),
            0.0f)),
        (void)(vertices[0].diffuse =
            vertices[1].diffuse =
            vertices[2].diffuse = 0xFF000000u),
        (void)(vertices[0].rhw =
            vertices[1].rhw =
            vertices[2].rhw = 1.0f),
        (void)(g_Supervisor.d3dDevice->DrawPrimitiveUP(
            D3DPT_TRIANGLESTRIP, 1, vertices, sizeof(FrontSideDrawVertex)));

        transitionTime =
            static_cast<float>(frontSide->transitionTimer) * 9.6000004f -
            144.0f;

        if (frontSide->aux.unknown554 == 1)
        {
            // One full-expression keeps this triangle's three Float3
            // temporaries alive until all three immediate copies finish.
            (void)(vertices[0].pos = Float3(
                g_GameManager.TransformPopupX(-144.0f),
                g_GameManager.TransformPopupY(0.0f),
                0.0f)),
            (void)(vertices[1].pos = Float3(
                g_GameManager.TransformPopupX(-144.0f),
                g_GameManager.TransformPopupY(448.0f),
                0.0f)),
            (void)(vertices[2].pos = Float3(
                g_GameManager.TransformPopupX(transitionTime),
                g_GameManager.TransformPopupY(448.0f),
                0.0f));
        }
        else
        {
            // One full-expression keeps this triangle's three Float3
            // temporaries alive until all three immediate copies finish.
            (void)(vertices[0].pos = Float3(
                g_GameManager.TransformPopupX(-144.0f),
                g_GameManager.TransformPopupY(448.0f),
                0.0f)),
            (void)(vertices[1].pos = Float3(
                g_GameManager.TransformPopupX(-144.0f),
                g_GameManager.TransformPopupY(0.0f),
                0.0f)),
            (void)(vertices[2].pos = Float3(
                g_GameManager.TransformPopupX(transitionTime),
                g_GameManager.TransformPopupY(0.0f),
                0.0f));
        }

        vertices[0].diffuse =
            vertices[1].diffuse =
            vertices[2].diffuse = 0xFF000000u;
        vertices[0].rhw =
            vertices[1].rhw =
            vertices[2].rhw = 1.0f;

        g_Supervisor.d3dDevice->DrawPrimitiveUP(
            D3DPT_TRIANGLESTRIP, 1, vertices, sizeof(FrontSideDrawVertex));

        transitionTime =
            144.0f -
            static_cast<float>(frontSide->transitionTimer) * 9.6000004f;

        if (frontSide->aux.unknown554 == 1)
        {
            // One full-expression keeps this triangle's three Float3
            // temporaries alive until all three immediate copies finish.
            (void)(vertices[0].pos = Float3(
                g_GameManager.TransformPopupX(144.0f),
                g_GameManager.TransformPopupY(448.0f),
                0.0f)),
            (void)(vertices[1].pos = Float3(
                g_GameManager.TransformPopupX(144.0f),
                g_GameManager.TransformPopupY(0.0f),
                0.0f)),
            (void)(vertices[2].pos = Float3(
                g_GameManager.TransformPopupX(transitionTime),
                g_GameManager.TransformPopupY(0.0f),
                0.0f));
        }
        else
        {
            // One full-expression keeps this triangle's three Float3
            // temporaries alive until all three immediate copies finish.
            (void)(vertices[0].pos = Float3(
                g_GameManager.TransformPopupX(144.0f),
                g_GameManager.TransformPopupY(0.0f),
                0.0f)),
            (void)(vertices[1].pos = Float3(
                g_GameManager.TransformPopupX(144.0f),
                g_GameManager.TransformPopupY(448.0f),
                0.0f)),
            (void)(vertices[2].pos = Float3(
                g_GameManager.TransformPopupX(transitionTime),
                g_GameManager.TransformPopupY(448.0f),
                0.0f));
        }

        vertices[0].diffuse =
            vertices[1].diffuse =
            vertices[2].diffuse = 0xFF000000u;
        vertices[0].rhw =
            vertices[1].rhw =
            vertices[2].rhw = 1.0f;

        g_Supervisor.d3dDevice->DrawPrimitiveUP(
            D3DPT_TRIANGLESTRIP, 1, vertices, sizeof(FrontSideDrawVertex));

        g_AnmManager->ClearVertexShader();
        g_AnmManager->ClearColorOp();
        g_AnmManager->ClearBlendMode();
        g_AnmManager->ClearZWrite();

        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    }

    return 1;
}

// --- Merged from src/FrontAddedCallback.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/gui.cpp Gui::AddedCallback,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.


extern AsciiManager g_AsciiManager;
extern const char *g_PlayerResourcePaths[][6];

int FrontAddedCallback(void *frontArg)
{
    FrontFactoryConstructView *gui = static_cast<FrontFactoryConstructView *>(frontArg);
    int i;
    int j;
    AnmManager *se = g_AnmManager;
    AnmLoaded *anm = se->GetAnm(10);

    if (anm->rawData04 == NULL)
    {
        gui->frontAnm08 = se->PreloadAnm(10, "front.anm");
    }
    else
    {
        gui->frontAnm08 = anm;
    }
    if (gui->frontAnm08 == NULL)
    {
        return -1;
    }
    gui->frontAnm08->ExecuteAnmIdx(&gui->frontVms00C[0], 0);
    gui->frontAnm08->ExecuteAnmIdx(&gui->frontVms00C[1], 1);
    gui->frontAnm08->ExecuteAnmIdx(&gui->frontVms00C[2], 2);
    gui->frontAnm08->ExecuteAnmIdx(&gui->frontVms00C[3], 3);
    gui->frontAnm08->ExecuteAnmIdx(&gui->frontVms00C[4], 4);
    gui->frontAnm08->ExecuteAnmIdx(&gui->frontVms00C[5], 5);
    gui->frontAnm08->ExecuteAnmIdx(&gui->frontVms00C[6], 6);
    g_AsciiManager.asciiAnm->ExecuteAnmIdx(&gui->markerVms123F4[0], 0);
    g_AsciiManager.asciiAnm->ExecuteAnmIdx(&gui->markerVms123F4[1], 0);
    gui->markerVms123F4[0].color1Script.a = 0;
    gui->markerVms123F4[1].color1Script.a = 0;
    if (g_GameManager.IsGameMode0() || g_GameManager.IsGameMode1())
    {
        gui->frontAnm08->ExecuteAnmIdx(&gui->resultVms11EAC[0], 0x55);
        gui->frontAnm08->ExecuteAnmIdx(&gui->resultVms11EAC[1], 0x56);
        gui->frontAnm08->SetSprite(&gui->resultVms11EAC[1], g_GameManager.stageNumber + 0x49);
    }
    for (i = 0; i < 2; i++)
    {
        for (j = 0; j < 5; j++)
        {
            FRONT_NATIVE_VERTEX(gui, i, j).rhw = 1.0f;
            FRONT_NATIVE_VERTEX(gui, i, j).diffuse = 0x80ffffff;
        }
    }
    FRONT_NATIVE_VERTEX(gui, 0, 0).pos.x = 15.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 0).pos.y = 15.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 0).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 1).pos.x = 15.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 1).pos.y = 464.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 1).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 2).pos.x = 304.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 2).pos.y = 464.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 2).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 3).pos.x = 304.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 3).pos.y = 15.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 3).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 0, 4).pos = FRONT_NATIVE_VERTEX(gui, 0, 0).pos;
    FRONT_NATIVE_VERTEX(gui, 1, 0).pos.x = 335.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 0).pos.y = 15.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 0).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 1).pos.x = 335.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 1).pos.y = 464.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 1).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 2).pos.x = 624.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 2).pos.y = 464.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 2).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 3).pos.x = 624.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 3).pos.y = 15.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 3).pos.z = 0.0f;
    FRONT_NATIVE_VERTEX(gui, 1, 4).pos = FRONT_NATIVE_VERTEX(gui, 1, 0).pos;
    gui->messageRuntimeE944.Reset();
    if (g_GameManager.IsGameMode0() || g_GameManager.IsGameMode1())
    {
        if (gui->messageRuntimeE944.LoadForSideCount(const_cast<char *>(g_PlayerResourcePaths[g_GameManager.sides[0].characterId][3]), NULL,
                          g_GameManager.sides[1].characterId * 10) != 0)
        {
            return -1;
        }
    }
    else
    {
        if (gui->messageRuntimeE944.LoadForSideCount(const_cast<char *>(g_PlayerResourcePaths[g_GameManager.sides[0].characterId][4]),
                          const_cast<char *>(g_PlayerResourcePaths[g_GameManager.sides[1].characterId][4]), 0) != 0)
        {
            return -1;
        }
    }
    gui->InitializeMessageRuntime();
    return 0;
}

// --- Merged from src/FrontMessageRuntimeDraw.cpp ---

struct FrontMessageDrawVertex
{
    FrontMessageDrawVertex();

    Float3 pos;
    float rhw;
    unsigned long diffuse;
};
typedef char FrontMessageDrawVertexSizeIs14[
    (sizeof(FrontMessageDrawVertex) == 0x14) ? 1 : -1];

// The actual Supervisor has its D3D8 device pointer at native +0x08.
// Use that full original-PE-proven object rather than a second prefix view.
typedef char FrontMessageSupervisorNativeD3D8Device[
    (offsetof(Supervisor, d3dDevice) == 0x08) ? 1 : -1];

int FrontMessageRuntimeView::Draw()
{
    if (currentIndex08 < 0)
        return -1;

    if (colorIndex1D64 < 2)
    {
        g_AnmManager->DrawNoRotation(&messageVms14[6]);
        g_AnmManager->DrawNoRotation(&messageVms14[7]);
        g_AnmManager->DrawNoRotation(&messageVms14[4]);
        g_AnmManager->DrawNoRotation(&messageVms14[5]);
        g_AnmManager->DrawNoRotation(&messageVms14[0]);
        g_AnmManager->DrawNoRotation(&messageVms14[1]);
    }
    else if (colorIndex1D64 == 2)
    {
        g_AnmManager->DrawNoRotation(&messageVms14[6]);
        g_AnmManager->DrawNoRotation(&messageVms14[7]);
        g_AnmManager->DrawNoRotation(&messageVms14[0]);
        g_AnmManager->DrawNoRotation(&messageVms14[1]);
        g_AnmManager->DrawNoRotation(&messageVms14[4]);
        g_AnmManager->DrawNoRotation(&messageVms14[5]);
    }
    else
    {
        g_AnmManager->DrawNoRotation(&messageVms14[4]);
        g_AnmManager->DrawNoRotation(&messageVms14[5]);
        g_AnmManager->DrawNoRotation(&messageVms14[0]);
        g_AnmManager->DrawNoRotation(&messageVms14[1]);
        g_AnmManager->DrawNoRotation(&messageVms14[6]);
        g_AnmManager->DrawNoRotation(&messageVms14[7]);
    }

    g_AnmManager->DrawNoRotationFlippedX(&messageVms14[2]);
    g_AnmManager->DrawNoRotationFlippedX(&messageVms14[3]);

    float height;
    if (secondaryTimer1D58 < 40)
        height = static_cast<float>(secondaryTimer1D58) * 1.5f;
    else
        height = 60.0f;

    if (height > 0.0f)
    {
        FrontMessageDrawVertex vertices[4];

    vertices[0].pos = Float3(64.0f, 364.0f, 0.0f);
    vertices[1].pos = Float3(576.0f, 364.0f, 0.0f);

    height += 364.0f;
    vertices[2].pos = Float3(64.0f, height, 0.0f);
    vertices[3].pos = Float3(576.0f, height, 0.0f);

    vertices[0].diffuse = vertices[1].diffuse = 0xD0000000UL;
    vertices[2].diffuse = vertices[3].diffuse = 0x90000000UL;

    vertices[0].rhw =
        vertices[1].rhw =
        vertices[2].rhw =
        vertices[3].rhw = 1.0f;

    g_AnmManager->FlushVertexBuffer();

    if (textBoxVisible1D6D != 0)
    {
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);

        g_Supervisor.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);

        g_Supervisor.d3dDevice->SetVertexShader(
            D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
        g_Supervisor.d3dDevice->DrawPrimitiveUP(
            D3DPT_TRIANGLESTRIP,
            2,
            vertices,
            sizeof(FrontMessageDrawVertex));

        g_AnmManager->ClearVertexShader();
        g_AnmManager->ClearColorOp();
        g_AnmManager->ClearBlendMode();
        g_AnmManager->ClearZWrite();

        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        g_Supervisor.d3dDevice->SetTextureStageState(
            0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        }
    }

    g_AnmManager->DrawNoRotation(&textVms1534[0]);
    g_AnmManager->DrawNoRotation(&textVms1534[1]);
    g_AnmManager->DrawNoRotation(&introVm1A7C);
    return 0;
}
