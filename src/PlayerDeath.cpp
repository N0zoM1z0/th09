#include "RuntimePolarMath.hpp"
#include "AsciiManager.hpp"
#include "PlayerLifecycleView.hpp"
#include "RngRuntimeLeaves.hpp"
#include "FrontFactoryConstructView.hpp"
#include "FrontNativePanelState.hpp"
#include "GameManagerRuntimeView.hpp"
#include "FrontSide.hpp"
#include "EffectManager.hpp"
#include "SoundPlayer.hpp"
#include "CardAttack.hpp"
#include "EnemyManager.hpp"
#include "GameManagerValueCC.hpp"

#include <stddef.h>

// The original side allocation at +0x0C/+0x10/+0x14/+0x18 is the
// constructed 0x38-byte AsciiGameManagerSideView, not a second side.
extern RngRuntimeView g_ReplayRng;

void PlayerLifecycleView::EnterDeathState()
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
