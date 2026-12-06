#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "GameConfiguration.hpp"
#include "GameManagerRuntimeView.hpp"
#include "PlayerLifecycleView.hpp"
#include "PlayStats.hpp"
#include "FrontFactoryConstructView.hpp"

#include <stddef.h>

// The result score uses the real native Player and side allocations.
typedef char FrontResultRealNativePlayerScores[
    (offsetof(PlayerLifecycleView, header24) + offsetof(PlayerHeaderStateView, state84) == 0xA8 &&
     offsetof(PlayerLifecycleView, header24) + offsetof(PlayerHeaderStateView, state8C) == 0xB0 &&
     offsetof(PlayerLifecycleView, header24) + offsetof(PlayerHeaderStateView, state90) == 0xB4 &&
     offsetof(PlayerLifecycleView, header24) + offsetof(PlayerHeaderStateView, state94) == 0xB8 &&
     offsetof(PlayerLifecycleView, ownerState30410) + offsetof(PlayerOwnerStateView, maxState08) == 0x30418 &&
     sizeof(AsciiGameManagerSideView) == 0x38 &&
     offsetof(AsciiGameManagerSideView, playerLifecycle) == 0x04 &&
     offsetof(AsciiGameManagerSideView, state) == 0x1C &&
     offsetof(AsciiGameSideRuntimeView, phase) == 0x10) ? 1 : -1];


// The result transition uses genuine 0x38-byte GameManager side slots.
// Preserve independent live reads and modulo-32 native index addresses.
static inline AsciiGameManagerSideView &NativeResultBonusSide(int index)
{
    return *reinterpret_cast<AsciiGameManagerSideView *>(
        reinterpret_cast<unsigned int>(&g_GameManager.sides[0]) +
        static_cast<unsigned int>(index) * sizeof(g_GameManager.sides[0]));
}

void FrontFactoryConstructView::InitializeResultBonus()
{
    this->frontAnm08->ExecuteAnmIdx(&this->resultVms10968[3], 63);
    this->frontAnm08->ExecuteAnmIdx(&this->resultVms10968[6], 66);

    int side = this->transitionSide10964;
    this->transitionFrame10960 = 0;
    this->transitionVmCount1095C = 2;

    this->resultValues11E88[0] =
        100000 * NativeResultBonusSide(side).playerLifecycle->header24.state84;

    {
        PlayerLifecycleView *player =
            NativeResultBonusSide(side).playerLifecycle;
        if (player->ownerState30410.maxState08 < 1000)
            this->resultValues11E88[1] =
                10000 *
                NativeResultBonusSide(side).playerLifecycle->ownerState30410.maxState08;
        else
            this->resultValues11E88[1] = 9999990;
    }

    if (NativeResultBonusSide(side).playerLifecycle->header24.state8C > 66)
        this->resultValues11E88[2] = 9999990;
    else
        this->resultValues11E88[2] =
            150000 * NativeResultBonusSide(side).playerLifecycle->header24.state8C;

    if (NativeResultBonusSide(side).playerLifecycle->header24.state90 > 33)
        this->resultValues11E88[3] = 9999990;
    else
        this->resultValues11E88[3] =
            300000 * NativeResultBonusSide(side).playerLifecycle->header24.state90;

    if (NativeResultBonusSide(side).playerLifecycle->header24.state94 > 33)
        this->resultValues11E88[4] = 9999990;
    else
        this->resultValues11E88[4] =
            300000 * NativeResultBonusSide(side).playerLifecycle->header24.state94;

    if (g_GameManager.stageNumber == 8)
    {
        if (NativeResultBonusSide(side).state->value00 >= 10.0f)
        {
            this->resultValues11E88[5] = 99999990;
        }
        else
        {
            this->resultValues11E88[5] =
                static_cast<int>(
                    NativeResultBonusSide(side).state->value00) *
                10000000;
        }
    }
    else
    {
        this->resultValues11E88[5] = 0;
    }

    int totalBonus = this->resultValues11E88[2];
    totalBonus += this->resultValues11E88[5];
    totalBonus += this->resultValues11E88[3];
    totalBonus += this->resultValues11E88[4];
    totalBonus += this->resultValues11E88[1];
    totalBonus += this->resultValues11E88[0];
    this->resultValues11E88[6] = totalBonus;

    if ((g_GameManager.IsGameMode0() || g_GameManager.IsGameMode1()) &&
        side == 0)
    {
        g_PlayStatsRecord.SetCharacterUnlocked0(
            g_GameManager.sides[1].characterId);

        if (g_GameManager.stageNumber == 8)
        {
            this->frontAnm08->ExecuteAnmIdx(&this->resultVms10968[4], 64);
            g_GameManager.sides[0].state->phase = 9999;
        }

        if (g_GameManager.configuration->valueAC > 0 &&
            g_GameManager.IsGameMode0())
        {
            this->frontAnm08->ExecuteAnmIdx(&this->resultVms10968[5], 65);
            this->resultValues11E88[6] = 0;
        }
    }

    NativeResultBonusSide(this->transitionSide10964).AddScore(this->resultValues11E88[6]);
}
