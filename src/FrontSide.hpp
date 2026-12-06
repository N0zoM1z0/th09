#pragma once

#include "AnmVmLifecycle.hpp"
#include "Chain.hpp"
#include "PlayerLifecycleView.hpp"
#include "ZunTimer.hpp"

#include <stddef.h>

class AnmLoaded;

struct FrontSideAuxView
{
    AnmLoaded *sideAnm;
    AnmLoaded *optionalAnm;
    int unknown08;
    AnmVm vms[2];
    int unknown554;

    FrontSideAuxView();
};

typedef char FrontSideAuxVmsAt0C[
    (offsetof(FrontSideAuxView, vms) == 0x0C) ? 1 : -1];
typedef char FrontSideAuxUnknown554At554[
    (offsetof(FrontSideAuxView, unknown554) == 0x554) ? 1 : -1];
typedef char FrontSideAuxSizeIs558[
    (sizeof(FrontSideAuxView) == 0x558) ? 1 : -1];

// Target-facing reconstruction of the TH09 per-side gameplay HUD owner. The
// semantic name is anchored by the target registry tag "FrontSideInf". Member
// role names are reconstruction aliases and do not claim original identifiers.
struct FrontSide
{
    FrontSide();

    static FrontSide *Create(int sideIndex);
    static void Destroy(FrontSide *frontSide);
    static int AddedCallback(FrontSide *frontSide);
    int Reset();
    static int OnUpdate(FrontSide *frontSide);
    static int OnDraw(FrontSide *frontSide);

    void BeginAuxTransition();
    void LoadScript67();
    void ResetTransitionState();
    void ActivateMeterVms();
    void DeactivateMeterVms();
    int UpdateMeterHundreds(int level);
    void ClearState(int value);
    void ResetPatternTiming();
    int SetPatternTiming(int frames);
    int SetTimingDigits(int frames);

    // VC7.1 constructs these target-observed groups independently even though
    // they occupy one contiguous 0xA65C-byte AnmVm region.
    AnmVm statusVms[11];       // +0x0000
    AnmVm stockVms[5];        // +0x1D0C
    AnmVm gaugeVms[7];        // +0x2A40
    AnmVm vm3CBC;                  // +0x3CBC
    AnmVm scoreVms[10];       // +0x3F60
    AnmVm vm59C8;                  // +0x59C8
    AnmVm meterVms[4];        // +0x5C6C
    AnmVm markerVms[3];       // +0x66FC
    AnmVm stateVms[2];        // +0x6EE8
    AnmVm vm7430;                  // +0x7430
    AnmVm timingVms[6];       // +0x76D4
    AnmVm rankVms[7];         // +0x86AC
    AnmVm counterVms[5];      // +0x9928

    int transitionState;
    ChainElem *calcChain;
    ChainElem *drawChain;
    AnmLoaded *frontAnm;
    int sideIndex;
    PlayerSideStateView *sideState;
    PlayerSideStateView *otherSideState;
    FrontSideAuxView aux;
    ZunTimer transitionTimer;
    ZunTimer updateTimer;
};

typedef char FrontSideStatusVmsAt0000[
    (offsetof(FrontSide, statusVms) == 0x0000) ? 1 : -1];
typedef char FrontSideStockVmsAt1D0C[
    (offsetof(FrontSide, stockVms) == 0x1D0C) ? 1 : -1];
typedef char FrontSideGaugeVmsAt2A40[
    (offsetof(FrontSide, gaugeVms) == 0x2A40) ? 1 : -1];
typedef char FrontSideVm3CBCAt3CBC[
    (offsetof(FrontSide, vm3CBC) == 0x3CBC) ? 1 : -1];
typedef char FrontSideScoreVmsAt3F60[
    (offsetof(FrontSide, scoreVms) == 0x3F60) ? 1 : -1];
typedef char FrontSideVm59C8At59C8[
    (offsetof(FrontSide, vm59C8) == 0x59C8) ? 1 : -1];
typedef char FrontSideMeterVmsAt5C6C[
    (offsetof(FrontSide, meterVms) == 0x5C6C) ? 1 : -1];
typedef char FrontSideMarkerVmsAt66FC[
    (offsetof(FrontSide, markerVms) == 0x66FC) ? 1 : -1];
typedef char FrontSideStateVmsAt6EE8[
    (offsetof(FrontSide, stateVms) == 0x6EE8) ? 1 : -1];
typedef char FrontSideVm7430At7430[
    (offsetof(FrontSide, vm7430) == 0x7430) ? 1 : -1];
typedef char FrontSideTimingVmsAt76D4[
    (offsetof(FrontSide, timingVms) == 0x76D4) ? 1 : -1];
typedef char FrontSideRankVmsAt86AC[
    (offsetof(FrontSide, rankVms) == 0x86AC) ? 1 : -1];
typedef char FrontSideCounterVmsAt9928[
    (offsetof(FrontSide, counterVms) == 0x9928) ? 1 : -1];
typedef char FrontSideTransitionStateAtA65C[
    (offsetof(FrontSide, transitionState) == 0xA65C) ? 1 : -1];
typedef char FrontSideFrontAnmAtA668[
    (offsetof(FrontSide, frontAnm) == 0xA668) ? 1 : -1];
typedef char FrontSideSideIndexAtA66C[
    (offsetof(FrontSide, sideIndex) == 0xA66C) ? 1 : -1];
typedef char FrontSideAuxAtA678[
    (offsetof(FrontSide, aux) == 0xA678) ? 1 : -1];
typedef char FrontSideTransitionTimerAtABD0[
    (offsetof(FrontSide, transitionTimer) == 0xABD0) ? 1 : -1];
typedef char FrontSideUpdateTimerAtABDC[
    (offsetof(FrontSide, updateTimer) == 0xABDC) ? 1 : -1];
typedef char FrontSideSizeIsABE8[
    (sizeof(FrontSide) == 0xABE8) ? 1 : -1];
