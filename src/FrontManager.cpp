#include "AnmManager.hpp"
#include "SoundPlayer.hpp"
#include "AsciiManager.hpp"
#include "ScreenEffect.hpp"
#include "ZunTimer.hpp"
#include "FrontFactoryConstructView.hpp"
#include "FrontSide.hpp"
#include "Background.hpp"
#include "CardAttack.hpp"
#include "GameManagerRuntimeView.hpp"
#include "GameManagerSetupView.hpp"
#include "Supervisor.hpp"
#include <stddef.h>
#include "FrontNativePanelVertices.hpp"
#include "FrontNativePanelState.hpp"
#include "AsciiGameManagerView.hpp"
#include "Chain.hpp"
#include "ZunMemory.hpp"
#include <d3d8.h>
#include "StageResourcePolicy.hpp"
#include <new>
#include <stdlib.h>
#include "GameConfiguration.hpp"
#include "PlayerLifecycleView.hpp"
#include "PlayStats.hpp"
#include <string.h>

// --- Merged from src/FrontCalcCallback.cpp ---

extern GameManager g_GameManager;
extern int g_SoundPlayerBgmValue;
extern int g_OpponentParameterTable[];

// Two consecutive 16-bit script selections in the real file-backed
// neutral-message record. Their byte offsets are observed at the call sites.
struct FrontNeutralMessageVariantView
{
    unsigned char header00[8];
    short selection08;
    short selection0A;
};
typedef char FrontNeutralMessageVariantNativeOffsets[
    (sizeof(FrontNeutralMessageVariantView) == 0x0C &&
     offsetof(FrontNeutralMessageVariantView, selection08) == 0x08 &&
     offsetof(FrontNeutralMessageVariantView, selection0A) == 0x0A) ? 1 : -1];

// The native Front allocation owns two 0x64-byte panel rows containing
// five 0x14-byte vertices each; colors/timers and result-table entries
// are independent DWORDs. Retain the original signed selector arithmetic
// and call ordering without adding a bounds guard or shadow storage.
// The GameManager's native 0x38-byte side records and result-table
// entries are already declared as C++ arrays with the original strides.
int __fastcall FrontCalcCallback(void *frontArg)
{
    FrontFactoryConstructView *front = static_cast<FrontFactoryConstructView *>(frontArg);

    g_AnmManager->ExecuteScript(&front->frontVms00C[0]);
    g_AnmManager->ExecuteScript(&front->frontVms00C[1]);
    g_AnmManager->ExecuteScript(&front->frontVms00C[2]);
    g_AnmManager->ExecuteScript(&front->frontVms00C[3]);
    g_AnmManager->ExecuteScript(&front->frontVms00C[4]);
    g_AnmManager->ExecuteScript(&front->frontVms00C[5]);
    g_AnmManager->ExecuteScript(&front->frontVms00C[6]);
    g_AnmManager->ExecuteScript(&front->resultVms11EAC[0]);
    g_AnmManager->ExecuteScript(&front->resultVms11EAC[1]);
    g_AnmManager->ExecuteScript(&front->vm106B4);

    if (g_SoundPlayerBgmValue != front->dynamicSprite10958)
    {
        front->dynamicSprite10958 = g_SoundPlayerBgmValue;
        if (g_SoundPlayerBgmValue >= 0)
        {
            front->frontAnm08->ExecuteAnmIdx(&front->vm106B4, 87);
            front->frontAnm08->SetSprite(
                &front->vm106B4,
                static_cast<int>(static_cast<unsigned int>(g_SoundPlayerBgmValue) + 82u));
        }
    }

    for (int side = 0; side < 2; ++side)
    {
        if (FRONT_NATIVE_TIMER(front, side) > 0)
        {
            if ((FRONT_NATIVE_TIMER(front, side) & 1) != 0)
            {
                for (int vertex = 0; vertex < 5; ++vertex)
                    FRONT_NATIVE_VERTEX(front, side, vertex).diffuse =
                        FRONT_NATIVE_COLOR(front, side);
            }
            else
            {
                for (int vertex = 0; vertex < 5; ++vertex)
                    FRONT_NATIVE_VERTEX(front, side, vertex).diffuse = 0xFFFFFFFFUL;
            }
            --FRONT_NATIVE_TIMER(front, side);
        }
        else
        {
            for (int vertex = 0; vertex < 5; ++vertex)
                FRONT_NATIVE_VERTEX(front, side, vertex).diffuse = 0x80FFFFFFUL;
        }
    }

    front->messageRuntimeE944.Update();

    if (front->transitionVmCount1095C == 0)
        return 1;

    g_AnmManager->ExecuteScript(&front->resultVms10968[0]);
    g_AnmManager->ExecuteScript(&front->resultVms10968[1]);
    g_AnmManager->ExecuteScript(&front->resultVms10968[2]);

    if (front->transitionVmCount1095C >= 2)
    {
        g_AnmManager->ExecuteScript(&front->resultVms10968[3]);
        g_AnmManager->ExecuteScript(&front->resultVms10968[4]);
        g_AnmManager->ExecuteScript(&front->resultVms10968[5]);
        g_AnmManager->ExecuteScript(&front->resultVms10968[6]);

        if (front->messageRuntimeE944.currentIndex08 < 0)
        {
            if (g_GameManager.IsGameMode0())
            {
                if (front->transitionSide10964 == 0)
                {
                    if (g_GameManager.stageNumber >= 8)
                    {
                        g_Supervisor.curState =
                            g_GameManager.IsReplayNeutral() ? 1 : 9;
                    }
                    else
                    {
                        g_Supervisor.curState = 3;
                    }
                }
                else
                {
                    g_GameManager.menuState97C8Active = 1;
                }
            }
            else if (g_GameManager.IsGameMode1())
            {
                if (front->transitionSide10964 == 0)
                {
                    if (g_GameManager.stageNumber >= 8)
                    {
                        g_Supervisor.curState =
                            g_GameManager.IsReplayNeutral() ? 1 : 9;
                    }
                    else
                    {
                        g_Supervisor.curState = 3;
                    }
                }
                else
                {
                    g_GameManager.menuState97C8Active = 1;
                }
            }
            else
            {
                g_GameManager.menuStateA7A8Active = 1;
            }
        }

    }
    else
    {
        int frame = front->transitionFrame10960;
        if (frame == 0)
        {
            unsigned int targetBit =
                (1u << (1 - front->transitionSide10964)) << 11;
            g_GameManager.flags ^=
                (g_GameManager.flags ^ targetBit) & 0x1800u;

            g_GameManager.sides[static_cast<int>(1u - static_cast<unsigned int>(front->transitionSide10964))]
                .cardAttack->timer98 = 0;

            PlayerPosition point;
            point.x = 0.0f;
            point.y = 224.0f;
            point.z = 0.0f;

            g_GameManager.sides[0].playerLifecycle->CreateCircleType1(
                    reinterpret_cast<const PlayerRegionPointView *>(&point), 500.0f, 0.0f, 30000, 0);
            g_GameManager.sides[0].playerLifecycle->CreateCircleType4(
                    reinterpret_cast<const PlayerRegionPointView *>(&point), 500.0f, 0.0f, 200, 30000, 0);
            g_GameManager.sides[1].playerLifecycle->CreateCircleType1(
                    reinterpret_cast<const PlayerRegionPointView *>(&point), 500.0f, 0.0f, 30000, 0);
            g_GameManager.sides[1].playerLifecycle->CreateCircleType4(
                    reinterpret_cast<const PlayerRegionPointView *>(&point), 500.0f, 0.0f, 200, 30000, 0);

            g_GameManager.sides[0].playerLifecycle->ownerState.Reset();
            g_GameManager.sides[1].playerLifecycle->ownerState.Reset();
        }
        else if (frame == 30)
        {
            g_SoundPlayer.PlaySoundByIdx(SOUND_PLAYER_DEFEATED, 0);

            g_GameManager.sides[static_cast<int>(1u - static_cast<unsigned int>(front->transitionSide10964))]
                .background->transitionMode = 1;
            g_GameManager.sides[static_cast<int>(1u - static_cast<unsigned int>(front->transitionSide10964))]
                .background->transitionFrames = 30;

            ScreenEffect::RegisterChain(
                SCREEN_EFFECT_SHAKE,
                60, 16, 0, 0, 35,
                static_cast<int>(
                    1u - static_cast<unsigned int>(front->transitionSide10964)));
            ScreenEffect::RegisterChain(
                SCREEN_EFFECT_SHAKE,
                60, 4, 0, 0, 35,
                front->transitionSide10964);
        }
        else if (frame == 60)
        {
            if (!g_GameManager.IsGameMode2())
            {
                if (front->transitionSide10964 != 0 &&
                    g_GameManager.sides[0].runtime->value00 > 0.0f)
                {
                    g_GameManager.sides[0].runtime->value00 -= 1.0f;
                    g_GameManager.sides[0].runtime->resultTransition += 1.0f;
                    front->transitionStarted11EA4 = 1;
                }
                else if (front->transitionSide10964 == 0)
                {
                    // The two script selections are real 16-bit words
                    // of the file-backed neutral-message record.
                    front->messageRuntimeE944.Setup(
                        reinterpret_cast<const FrontNeutralMessageVariantView *>(
                            g_GameManager.neutralMessageSource)->selection08,
                        0);
                }
                else
                {
                    front->messageRuntimeE944.Setup(
                        reinterpret_cast<const FrontNeutralMessageVariantView *>(
                            g_GameManager.neutralMessageSource)->selection0A,
                        0);
                }
            }
            else if (
                g_GameManager.runtimeValues[2] >= g_GameManager.runtimeValues[1] ||
                g_GameManager.runtimeValues[3] >= g_GameManager.runtimeValues[1])
            {
                front->messageRuntimeE944.SetupRandomForSide(
                        front->transitionSide10964);
            }
            else
            {
                front->transitionStarted11EA4 = 1;
            }
        }
        else if (
            front->transitionStarted11EA4 != 0 && frame == 160)
        {
            g_GameManager.sides[0].frontSide->BeginAuxTransition();
            g_GameManager.sides[1].frontSide->BeginAuxTransition();
        }
        else if (
            front->transitionStarted11EA4 != 0 && frame == 190)
        {
            GameManagerSetupLayout::CleanupGameplayState();

            if (g_GameManager.IsGameMode0() ||
                g_GameManager.IsGameMode1())
            {
                int modeValue = g_GameManager.runtimeValues[0];
                if (modeValue >= 4 &&
                    (g_GameManager.flags & 0x4000u) != 0)
                {
                    g_GameManager.sides[1].selectedParameter =
                        g_OpponentParameterTable[static_cast<int>(45u * static_cast<unsigned int>(g_GameManager.difficulty) +
                                             5u * static_cast<unsigned int>(g_GameManager.stageNumber)) + 4];
                }
                else
                {
                    g_GameManager.sides[1].selectedParameter =
                        g_OpponentParameterTable[static_cast<int>(45u * static_cast<unsigned int>(g_GameManager.difficulty) +
                                             5u * static_cast<unsigned int>(g_GameManager.stageNumber) +
                                             static_cast<unsigned int>(modeValue)) + 1];
                }
            }
        }

    }

    // Advance the native transition frame after its signed state checks.
    ++front->transitionFrame10960;
    return 1;
}

#undef FRONT_NATIVE_TIMER
#undef FRONT_NATIVE_COLOR

// --- Merged from src/FrontDeathTransition.cpp ---

void FrontFactoryConstructView::SelectOpponentSide(int sideIndex)
{
    transitionState11EA8 = 1;
    ++g_GameManager.runtimeValues[0];

    int sideCount = ++g_GameManager.runtimeValues[2 + sideIndex];
    if (sideCount >= g_GameManager.runtimeValues[1])
    {
        frontAnm08->ExecuteAnmIdx(&resultVms10968[0], 60);
        frontAnm08->ExecuteAnmIdx(&resultVms10968[1], 61);
        frontAnm08->ExecuteAnmIdx(&resultVms10968[2], 62);

        resultVms10968[1].pos2.x = -999.0f;
        resultVms10968[2].pos2.x = -999.0f;
        resultVms10968[1].pos.x = -999.0f;
        resultVms10968[2].pos.x = -999.0f;

        frontAnm08->SetSprite(&resultVms10968[1 + sideIndex], 44);
        frontAnm08->SetSprite(&resultVms10968[2 - sideIndex], 45);
    }

    transitionSide10964 = sideIndex;
    transitionVmCount1095C = 1;
    transitionFrame10960 = 0;
    transitionStarted11EA4 = 0;
}

// --- Merged from src/FrontDrawCallback.cpp ---

// Render the two five-vertex panel strips from their constructed native
// FrontPanelVertexView storage, without a separate vertex allocation.
typedef char FrontDrawNativePanelVertex[
    (sizeof(FrontPanelVertexView) == 0x14 &&
     offsetof(FrontPanelVertexView, rhw) == 0x0C &&
     offsetof(FrontPanelVertexView, diffuse) == 0x10) ? 1 : -1];

int __fastcall FrontDrawLineStrip(
    FrontPanelVertexView *vertices, int primitiveCount);

extern AsciiManager g_AsciiManager;

int __fastcall FrontDrawCallback(void *frontArg)
{
    FrontFactoryConstructView *front = static_cast<FrontFactoryConstructView *>(frontArg);

    g_Supervisor.ConfigureScreenViewport(2);

    g_AnmManager->DrawNoRotation(&front->frontVms00C[0]);
    g_AnmManager->DrawNoRotation(&front->frontVms00C[1]);
    g_AnmManager->DrawNoRotation(&front->frontVms00C[2]);
    g_AnmManager->DrawNoRotation(&front->frontVms00C[3]);
    g_AnmManager->DrawNoRotation(&front->frontVms00C[4]);
    g_AnmManager->DrawNoRotation(&front->frontVms00C[5]);
    g_AnmManager->DrawNoRotation(&front->frontVms00C[6]);
    g_AnmManager->DrawNoRotation(&front->markerVms123F4[0]);
    g_AnmManager->DrawNoRotation(&front->markerVms123F4[1]);

    FrontDrawLineStrip((&FRONT_NATIVE_VERTEX(front, 0, 0)), 4);
    FrontDrawLineStrip((&FRONT_NATIVE_VERTEX(front, 1, 0)), 4);

    front->messageRuntimeE944.Draw();

    if (front->transitionVmCount1095C != 0)
    {
        Float3 scorePosition;
        scorePosition.z = 0.0f;

        g_AnmManager->DrawNoRotation(&front->resultVms10968[0]);

        g_Supervisor.ConfigureScreenViewport(0);

        front->resultVms10968[1].pos.x =
            g_GameManager.TransformPopupX(
                front->resultVms10968[1].pos2.x);
        front->resultVms10968[1].pos.y =
            g_GameManager.TransformPopupY(
                front->resultVms10968[1].pos2.y);
        g_AnmManager->DrawNoRotation(&front->resultVms10968[1]);

        if (front->transitionVmCount1095C >= 2 &&
            front->transitionSide10964 == 0)
        {
            front->resultVms10968[3].pos.x =
                g_GameManager.TransformPopupX(
                    front->resultVms10968[3].pos2.x);
            front->resultVms10968[3].pos.y =
                g_GameManager.TransformPopupY(
                    front->resultVms10968[3].pos2.y);
            g_AnmManager->DrawNoRotation(
                &front->resultVms10968[3]);

            front->resultVms10968[4].pos.x =
                g_GameManager.TransformPopupX(
                    front->resultVms10968[4].pos2.x);
            front->resultVms10968[4].pos.y =
                g_GameManager.TransformPopupY(
                    front->resultVms10968[4].pos2.y);
            g_AnmManager->DrawNoRotation(
                &front->resultVms10968[4]);

            front->resultVms10968[5].pos.x =
                g_GameManager.TransformPopupX(
                    front->resultVms10968[5].pos2.x);
            front->resultVms10968[5].pos.y =
                g_GameManager.TransformPopupY(
                    front->resultVms10968[5].pos2.y);
            g_AnmManager->DrawNoRotation(
                &front->resultVms10968[5]);

            front->resultVms10968[6].pos.x =
                g_GameManager.TransformPopupX(
                    front->resultVms10968[6].pos2.x);
            front->resultVms10968[6].pos.y =
                g_GameManager.TransformPopupY(
                    front->resultVms10968[6].pos2.y);
            g_AnmManager->DrawNoRotation(
                &front->resultVms10968[6]);

            scorePosition.x = 224.0f;
            scorePosition.y = 226.0f;
        }

        g_Supervisor.ConfigureScreenViewport(1);

        front->resultVms10968[2].pos.x =
            g_GameManager.TransformPopupX(
                front->resultVms10968[2].pos2.x);
        front->resultVms10968[2].pos.y =
            g_GameManager.TransformPopupY(
                front->resultVms10968[2].pos2.y);
        g_AnmManager->DrawNoRotation(&front->resultVms10968[2]);

        if (front->transitionVmCount1095C >= 2 &&
            front->transitionSide10964 == 1)
        {
            front->resultVms10968[3].pos.x =
                g_GameManager.TransformPopupX(
                    front->resultVms10968[3].pos2.x);
            front->resultVms10968[3].pos.y =
                g_GameManager.TransformPopupY(
                    front->resultVms10968[3].pos2.y);
            g_AnmManager->DrawNoRotation(
                &front->resultVms10968[3]);

            front->resultVms10968[6].pos.x =
                g_GameManager.TransformPopupX(
                    front->resultVms10968[6].pos2.x);
            front->resultVms10968[6].pos.y =
                g_GameManager.TransformPopupY(
                    front->resultVms10968[6].pos2.y);
            g_AnmManager->DrawNoRotation(
                &front->resultVms10968[6]);

            scorePosition.x = 544.0f;
            scorePosition.y = 226.0f;
        }

        if (front->transitionVmCount1095C >= 2 &&
            front->transitionFrame10960 > 20)
        {
            Float3 *position =
                &scorePosition;

            g_AsciiManager.AddFormatText(
                position, "%7d", front->resultValues11E88[0]);
            scorePosition.y += 16.0f;
            g_AsciiManager.AddFormatText(
                position, "%7d", front->resultValues11E88[1]);
            scorePosition.y += 16.0f;
            g_AsciiManager.AddFormatText(
                position, "%7d", front->resultValues11E88[2]);
            scorePosition.y += 16.0f;
            g_AsciiManager.AddFormatText(
                position, "%7d", front->resultValues11E88[3]);
            scorePosition.y += 16.0f;
            g_AsciiManager.AddFormatText(
                position, "%7d", front->resultValues11E88[4]);
            scorePosition.y += 16.0f;
            scorePosition.x -= 9.0f;

            if (g_GameManager.stageNumber == 8)
            {
                g_AsciiManager.AddFormatText(
                    position, "%8d", front->resultValues11E88[5]);
            }

            scorePosition.y += 32.0f;
            g_AsciiManager.AddFormatText(
                position, "%8d", front->resultValues11E88[6]);
        }
    }

    g_Supervisor.ConfigureScreenViewport(2);

    if (g_GameManager.IsGameMode2())
    {
        Float3 position(297.0f, 0.0f, 0.0f);
        g_AsciiManager.AddFormatText(
            &position,
            "%.2d:%.2d",
            g_GameManager.activeFrames / 3600,
            (g_GameManager.activeFrames / 60) % 60);
    }
    else
    {
        Float3 position(260.0f, 0.0f, 0.0f);
        g_AsciiManager.AddFormatText(
            &position,
            "STAGE %d %.2d:%.2d",
            static_cast<int>(static_cast<unsigned int>(g_GameManager.stageNumber) + 1u),
            g_GameManager.activeFrames / 3600,
            (g_GameManager.activeFrames / 60) % 60);
    }

    g_AnmManager->DrawNoRotation(&front->vm106B4);
    g_AnmManager->DrawNoRotation(&front->resultVms11EAC[0]);
    g_AnmManager->DrawNoRotation(&front->resultVms11EAC[1]);
    return 1;
}

// --- Merged from src/FrontEnemyIndicator.cpp ---

// Verified against the complete 0x1293C-byte native factory allocation;
// no second 0x12698-byte indicator owner exists.
typedef char FrontEnemyIndicatorNativeVmFields[
    (sizeof(AnmVm) == 0x2A4 &&
     offsetof(AnmVmBase, color1Script) + offsetof(AnmVmScriptColor, a) == 0x1F3 &&
     offsetof(AnmVmBase, pos) == 0x208 &&
     offsetof(FrontFactoryConstructView, markerVms123F4) == 0x123F4) ? 1 : -1];

extern GameManager g_GameManager;
extern Supervisor g_Supervisor;

// Directly index the shared native VM and GameManager side arrays. The
// unsigned i386 side index retains the original unguarded element stride.
void FrontFactoryConstructView::SetSideEnemyIndicatorPosition(
    int sideIndex, const Float3 *enemyPosition)
{
    g_Supervisor.SelectSide(sideIndex);

    if (enemyPosition->x < -112.0f || enemyPosition->x > 112.0f)
    {
        markerVms123F4[static_cast<unsigned int>(sideIndex)].color1Script.a = 0;
        return;
    }

    float distance =
        g_GameManager.sides[static_cast<unsigned int>(sideIndex)].player->position.x -
        enemyPosition->x;
    if (distance < 0.0f)
        distance = -distance;

    if (distance < 64.0f)
        markerVms123F4[static_cast<unsigned int>(sideIndex)].color1Script.a =
            static_cast<unsigned char>(distance) * 3 + 64;
    else
        markerVms123F4[static_cast<unsigned int>(sideIndex)].color1Script.a = 0xFF;

    markerVms123F4[static_cast<unsigned int>(sideIndex)].pos.x =
        g_GameManager.TransformPopupX(enemyPosition->x);
    markerVms123F4[static_cast<unsigned int>(sideIndex)].pos.y = 472.0f;
    markerVms123F4[static_cast<unsigned int>(sideIndex)].pos.z = 0.0f;
}

// --- Merged from src/FrontFactory.cpp ---

extern Chain g_Chain;

int FrontCalcCallback(void *front);
int FrontDrawCallback(void *front);
int FrontAddedCallback(void *front);

void *__fastcall CreateGameSubsystem()
{
    FrontFactoryConstructView *constructed = new FrontFactoryConstructView;
    FrontFactoryConstructView *front = static_cast<FrontFactoryConstructView *>(
        g_ZunMemory.AddToRegistry(
            constructed, sizeof(FrontFactoryConstructView),
            const_cast<char *>("FrontInf")));

    front->Reset();

    front->calcChain00 =
        g_Chain.CreateElem(reinterpret_cast<ChainCallback>(FrontCalcCallback));
    front->calcChain00->arg = front;
    front->calcChain00->addedCallback =
        reinterpret_cast<ChainLifetimeCallback>(FrontAddedCallback);
    if (g_Chain.AddToCalcChain(front->calcChain00, 22) != 0)
        return 0;

    front->drawChain04 =
        g_Chain.CreateElem(reinterpret_cast<ChainCallback>(FrontDrawCallback));
    front->drawChain04->arg = front;
    g_Chain.AddToDrawChain(front->drawChain04, 28);
    return front;
}

// --- Merged from src/FrontLineStrip.cpp ---

// Native Front panel vertices, not a separate source-only line record.
typedef char FrontLineNativePanelVertexSize[
    (sizeof(FrontPanelVertexView) == 0x14) ? 1 : -1];

// Original +0x08 D3D8 device belongs to the full native Supervisor,
// already used by the neighboring Front-message draw callback.
typedef char FrontLineNativeSupervisorDeviceAt08[
    (offsetof(Supervisor, d3dDevice) == 0x08) ? 1 : -1];

int __fastcall FrontDrawLineStrip(
    FrontPanelVertexView *vertices,
    int primitiveCount)
{
    g_AnmManager->FlushVertexBuffer();

    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    g_Supervisor.d3dDevice->SetRenderState(
        D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_Supervisor.d3dDevice->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
    g_Supervisor.d3dDevice->DrawPrimitiveUP(
        D3DPT_LINESTRIP,
        primitiveCount,
        vertices,
        sizeof(FrontPanelVertexView));

    g_AnmManager->ClearVertexShader();
    g_AnmManager->ClearSprite();
    g_AnmManager->ClearTexture();
    g_AnmManager->ClearColorOp();
    g_AnmManager->ClearBlendMode();
    g_AnmManager->ClearZWrite();

    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    return g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}

// --- Merged from src/FrontRelease.cpp ---

extern Chain g_Chain;

int ShouldReleaseStageResources()
{
    return g_Supervisor.value598;
}

// The original +0xE944 message subobject and chain heads are members of
// the constructed 0x1293C-byte Front object, not a separate release view.
typedef char NativeFrontReleaseChainAndMessageOffsets[
    (offsetof(FrontFactoryConstructView, calcChain00) == 0x00 &&
     offsetof(FrontFactoryConstructView, drawChain04) == 0x04 &&
     offsetof(FrontFactoryConstructView, messageRuntimeE944) == 0xE944) ? 1 : -1];

int FrontFactoryConstructView::ReleaseCore()
{
    if (ShouldReleaseStageResources())
        messageRuntimeE944.ReleaseForSideCount(10 * g_GameManager.sides[1].characterId);

    return 0;
}

void __fastcall ReleaseGameSubsystem(void *object)
{
    FrontFactoryConstructView *front = static_cast<FrontFactoryConstructView *>(object);
    if (front != NULL)
    {
        front->ReleaseCore();
        g_Chain.Cut(front->drawChain04);
        g_Chain.Cut(front->calcChain00);
        operator delete(front);
    }
}

// --- Merged from src/FrontResultBonus.cpp ---

// The result score uses the real native Player and side allocations.
typedef char FrontResultRealNativePlayerScores[
    (offsetof(Player, header) + offsetof(PlayerHeaderState, state84) == 0xA8 &&
     offsetof(Player, header) + offsetof(PlayerHeaderState, state8C) == 0xB0 &&
     offsetof(Player, header) + offsetof(PlayerHeaderState, state90) == 0xB4 &&
     offsetof(Player, header) + offsetof(PlayerHeaderState, state94) == 0xB8 &&
     offsetof(Player, ownerState) + offsetof(PlayerOwnerState, maxState) == 0x30418 &&
     sizeof(GameManagerSide) == 0x38 &&
     offsetof(GameManagerSide, playerLifecycle) == 0x04 &&
     offsetof(GameManagerSide, state) == 0x1C &&
     offsetof(GameSideRuntime, phase) == 0x10) ? 1 : -1];


// The result transition uses genuine 0x38-byte GameManager side slots.
// Preserve independent live reads and modulo-32 native index addresses.
static inline GameManagerSide &NativeResultBonusSide(int index)
{
    return *reinterpret_cast<GameManagerSide *>(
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
        100000 * NativeResultBonusSide(side).playerLifecycle->header.state84;

    {
        Player *player =
            NativeResultBonusSide(side).playerLifecycle;
        if (player->ownerState.maxState < 1000)
            this->resultValues11E88[1] =
                10000 *
                NativeResultBonusSide(side).playerLifecycle->ownerState.maxState;
        else
            this->resultValues11E88[1] = 9999990;
    }

    if (NativeResultBonusSide(side).playerLifecycle->header.state8C > 66)
        this->resultValues11E88[2] = 9999990;
    else
        this->resultValues11E88[2] =
            150000 * NativeResultBonusSide(side).playerLifecycle->header.state8C;

    if (NativeResultBonusSide(side).playerLifecycle->header.state90 > 33)
        this->resultValues11E88[3] = 9999990;
    else
        this->resultValues11E88[3] =
            300000 * NativeResultBonusSide(side).playerLifecycle->header.state90;

    if (NativeResultBonusSide(side).playerLifecycle->header.state94 > 33)
        this->resultValues11E88[4] = 9999990;
    else
        this->resultValues11E88[4] =
            300000 * NativeResultBonusSide(side).playerLifecycle->header.state94;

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

// --- Merged from src/FrontSideAuxTransition.cpp ---

typedef char FrontSideNativeAuxTransitionFields[
    (offsetof(FrontSide, aux) +
     offsetof(FrontSideAux, unknown554) == 0xABCC &&
     offsetof(FrontSide, transitionTimer) == 0xABD0) ? 1 : -1];

void FrontSide::BeginAuxTransition()
{
    aux.unknown554 = 1;
    transitionTimer = 0;
}

// --- Merged from src/FrontStartupLifecycle.cpp ---

int PreloadFrontStartup()
{
    return g_AnmManager->PreloadAnm(10, "front.anm") == NULL;
}

void SupervisorDeletedReleaseSubsystemC()
{
    g_AnmManager->ReleaseAnm(10);
}

// --- Merged from src/FrontSupport.cpp ---

int FrontFactoryConstructView::Reset()
{
    memset(this, 0, sizeof(*this));
    return 0;
}
