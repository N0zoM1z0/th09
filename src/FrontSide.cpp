// Target-bound TH09 FrontSide HUD owner; OnUpdate's complete 2381-byte
// replay includes every field/call relocation under pinned VC7.1 O2/Ob1.
#include "FrontSide.hpp"
#define TH09_GAME_MANAGER_TYPES_ONLY
#include "GameManagerRuntimeView.hpp"
#undef TH09_GAME_MANAGER_TYPES_ONLY
#include "Supervisor.hpp"

#include "AnmManager.hpp"
#include "ZunMemory.hpp"

#include <new>
#include <stdlib.h>
#include <string.h>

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
    (offsetof(PlayerLifecycleView, header) +
        offsetof(PlayerHeaderStateView, state80) == 0xA4 &&
     offsetof(PlayerLifecycleView, header) +
        offsetof(PlayerHeaderStateView, state84) == 0xA8 &&
     offsetof(PlayerLifecycleView, scalar30384) == 0x30384 &&
     offsetof(PlayerLifecycleView, scalar30388) == 0x30388 &&
     offsetof(PlayerLifecycleView, ownerState) +
        offsetof(PlayerOwnerStateView, state) == 0x30414 &&
     offsetof(PlayerLifecycleView, ownerState) +
        offsetof(PlayerOwnerStateView, maxValue) == 0x30420 &&
     offsetof(PlayerLifecycleView, ownerState) +
        offsetof(PlayerOwnerStateView, timer14) == 0x30424 &&
     offsetof(PlayerLifecycleView, ownerState) +
        offsetof(PlayerOwnerStateView, timer20) == 0x30430) ? 1 : -1];

typedef AsciiGameManagerSideView FrontSideSideStateView;

typedef char FrontSideSideStateSizeIs38[
    (sizeof(FrontSideSideStateView) == 0x38) ? 1 : -1];
// Both HUD counters and the score word are genuine members of the shared
// GameManager per-side 0xA0 record; do not retain a smaller second view.
typedef char FrontSideNativeRuntimeLayout[
    (offsetof(FrontSideSideStateView, runtime) == 0x1C &&
     sizeof(AsciiGameSideRuntimeView) == 0xA0 &&
     offsetof(AsciiGameSideRuntimeView, value04) == 0x04 &&
     offsetof(AsciiGameSideRuntimeView, counter14) == 0x14) ? 1 : -1];

// The HUD and the rest of gameplay share the one 0x390-byte GameManager.
typedef char FrontSideNativeGameManagerFields[
    (sizeof(AsciiGameManagerView) == 0x390 &&
     offsetof(AsciiGameManagerView, sides) == 0 &&
     offsetof(AsciiGameManagerView, stageNumber) == 0xFC &&
     offsetof(AsciiGameManagerView, side0WinCount) == 0x108 &&
     offsetof(AsciiGameManagerView, side1WinCount) == 0x10C &&
     offsetof(AsciiGameManagerView, gameMode) == 0x118) ? 1 : -1];

// The periodic HUD indicators use the genuine 12-byte ZunTimer object;
// its integer getter and modulo operator have independent original owners.
typedef char FrontSideNativeTimerRoles[
    (sizeof(ZunTimer) == 0x0C &&
     offsetof(FrontSide, updateTimer) == 0xABDC &&
     (offsetof(PlayerLifecycleView, ownerState) + offsetof(PlayerOwnerStateView, timer20)) == 0x30430) ? 1 : -1];

extern Chain g_Chain;
extern AsciiGameManagerView g_GameManager;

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

    PlayerLifecycleView *pulsePlayer = frontSide->sideState->playerLifecycle;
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
