#include "EffectManager.hpp"
#include "Background.hpp"
#include "CardAttack.hpp"
#include "FrontSide.hpp"
#include "TitleScoreRecordView.hpp"
#include "FrontFactoryConstructView.hpp"
#include "EnemyManager.hpp"
#include "BulletManager.hpp"
#include "ExAttackController.hpp"
#include "RngRuntimeLeaves.hpp"
#include "SoundPlayer.hpp"
#include "EnemyManagerCardAttackSpawn.hpp"
#include "PlayerLifecycleView.hpp"
#include "PlayerRegisterChain.hpp"
#include "AnmCaptureRequest.hpp"
#include "AsciiManager.hpp"
#include "GameManagerRuntimeView.hpp"
#include "AnmManager.hpp"
#include "Chain.hpp"
#include "GameConfiguration.hpp"
#include "ScreenEffect.hpp"
#include "ReplayInputState.hpp"
#include "ReplayManagerRuntimeView.hpp"
#include "Supervisor.hpp"
#include "SupervisorThreadStartView.hpp"
#include "SupervisorSetupLayoutView.hpp"
#include "PlayerSharedRuntimeView.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "GameManagerSetupView.hpp"
#include "GameDifficulty.hpp"
#include "GameplaySetupNativeSides.hpp"
#include "AsciiGameManagerView.hpp"

// --- Merged from src/GameManagerSetup.cpp ---

// Partial target-facing reconstruction of the TH09 gameplay setup thread.
// The local layout views name only fields exercised by this bounded packet;
// they do not claim the complete original GameManager or Supervisor layouts.
// Provisional helper names describe observed call-site roles only.



void __fastcall ResetExAttackRecords(ExAttackController *controller);


// The 0xA0 score/phase buffer is the same concrete side-runtime object
// already carried by the 0x38-byte native GameManager side owner.

typedef char SetupStateBufferSizeIsA0[
    (sizeof(SetupStateBuffer) == 0xA0) ? 1 : -1];
typedef char SetupPlayerCounterA0[
    (offsetof(Player, header) +
     offsetof(PlayerHeaderState, state7C) == 0xA0) ? 1 : -1];
typedef char SetupPlayerCounterA4[
    (offsetof(Player, header) +
     offsetof(PlayerHeaderState, state80) == 0xA4) ? 1 : -1];

typedef char SetupLoadingPositionSizeCheck[
    (sizeof(SetupLoadingPosition) == 0x0C) ? 1 : -1];

// The gameplay spawn thread receives a real Enemy from the original
// EnemyManager allocation. Its +0x335C and +0x3380 reward fields already
// belong to that native 0x5430-byte record, not a separate spawn overlay.
typedef char SetupNativeSpawnedEnemyFields[
    (offsetof(Enemy, itemDropType) == 0x335C &&
     offsetof(Enemy, secondaryFlags) == 0x3380) ? 1 : -1];




typedef char SetupScoreRecordViewSizeCheck[
    (sizeof(TitleScoreRecordView) == 0x2C) ? 1 : -1];


// The same original-bound SupervisorSetupLayout is declared in
// SupervisorSetupLayoutView.hpp and shared with the Title loading callback.
typedef char SupervisorSetupLayoutLoadingAnmAt5D0[
    (offsetof(SupervisorSetupLayout, loadingAnm) == 0x5D0) ? 1 : -1];
typedef char SupervisorSetupLayoutLoadingFlagAt740[
    (offsetof(SupervisorSetupLayout, loadingVmsHaveBeenSetup) == 0x740) ? 1 : -1];

typedef char SetupGameManagerInstructionMaskAt120[
    (offsetof(GameManagerSetupLayout, instructionMask) ==
     offsetof(GameManager, instructionMask)) ? 1 : -1];
// OnUpdate's replay mode, selectors and pause flag are the same original
// manager words read by the independent replay recording/playback owners.
typedef char SetupGameManagerNativeReplayOffsets[
    (offsetof(GameManagerSetupLayout, gameMode) ==
         offsetof(GameManager, gameMode) &&
     offsetof(GameManagerSetupLayout, replayPauseRecorded) ==
         offsetof(GameManager, replayPauseRecorded) &&
     offsetof(SetupSideState, selector) ==
         offsetof(GameManagerSide, replaySelector)) ? 1 : -1];

GameManager g_GameManager;

extern Chain g_Chain;
extern ChainElem g_GameManagerCalcChain;
extern ChainElem g_GameManagerDrawChain;
extern int g_ScreenEffectCounter;
extern RngRuntimeView g_ReplayRng;

extern AsciiManager g_AsciiManager;
extern AnmVm g_SupervisorLoadingVms[3];


extern void __fastcall ReleaseGameSubsystem(void *object);
extern void __fastcall ReleaseSubsystem0(void *object);
extern void __fastcall ReleaseSubsystem4(void *object);

extern void __fastcall ResetGameManager(GameManagerSetupLayout *manager);
extern void __fastcall FormatCurrentDateString(char *buffer);
extern void __fastcall ReleaseStageObject(void *object);
extern void __fastcall DispatchReplayStage(ReplayManager *manager, int replayMode);
extern void __fastcall FinishLoading(Supervisor *supervisor);
extern void *__fastcall CreateGameSubsystem();
extern int __fastcall PreloadPlayerAnmResources();
extern void __fastcall SupervisorCalculateFps(int shouldDraw);
extern void __fastcall GameplaySetupThread(void *unused);
// Setup owns three real 0x38-byte side records, including the third
// shared EffectManager slot; the global gameplay view exposes the first
// two playable sides. Both are actual native C++ side arrays.
// The reset owner traverses all three physical +0x38 side records,
// including the shared EffectManager slot. Its receiver is the passed
// GameManager pointer, not the global side-base used in setup.

int GameManagerSetupLayout::OnUpdate(GameManagerSetupLayout *gameManager)
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    SupervisorSetupLayout *supervisor =
        reinterpret_cast<SupervisorSetupLayout *>(&g_Supervisor);

    // Advance the real persistent gameplay frame counter without a
    // second unsigned-pointer alias to the same object storage.
    ++g_GameManager.playtimeFrames;

    if (g_GameManager.gameMode != 2 ||
        g_GameManager.sides[0].replaySelector != 0 ||
        g_GameManager.sides[1].replaySelector != 0)
    {
        // The source is the distinct third ReplayInputState: its five word
        // members cannot alias either destination [0] or [1]. Bind each real
        // source lvalue so VC7.1 allocates the original AX/CX/DX/DI/SI five
        // word capture, followed by the two ordered five-word publications.
        const unsigned short &w0 = g_ReplayInputStates[2].currentInput;
        const unsigned short &w1 = g_ReplayInputStates[2].word02;
        const unsigned short &w2 = g_ReplayInputStates[2].repeatOutput;
        const unsigned short &w3 = g_ReplayInputStates[2].word06;
        const unsigned short &w4 = g_ReplayInputStates[2].word08;
        g_ReplayInputStates[0].currentInput = w0;
        g_ReplayInputStates[0].word02 = w1;
        g_ReplayInputStates[0].repeatOutput = w2;
        g_ReplayInputStates[0].word06 = w3;
        g_ReplayInputStates[0].word08 = w4;
        g_ReplayInputStates[1].currentInput = w0;
        g_ReplayInputStates[1].word02 = w1;
        g_ReplayInputStates[1].repeatOutput = w2;
        g_ReplayInputStates[1].word06 = w3;
        g_ReplayInputStates[1].word08 = w4;

    }

    if (g_GameManager.gameplaySetupState != 0)
    {
        if (g_GameManager.gameplaySetupState == 2)
            return CHAIN_CALLBACK_RESULT_EXIT_GAME_SUCCESS;
        ++gameManager->gameplaySetupWaitFrames;
        return CHAIN_CALLBACK_RESULT_BREAK;
    }

    if (globalManager.stageStartupMode != 0)
    {
        g_AnmManager->ReleaseSurface(8);
        supervisor->loadingVmsHaveBeenSetup = 0;
        if (globalManager.stageStartupMode == 1)
            supervisor->PlayMusic(0, 0);
        globalManager.stageStartupMode = 0;
    }

    if (gameManager->menuState97C8Active == 0 &&
        gameManager->menuStateA7A8Active == 0 &&
        gameManager->inGameMenu == 0 &&
        (gameManager->flags & 2u) == 0 &&
        (g_ReplayInputStates[2].word06 & 8u) != 0)
    {
        gameManager->inGameMenu = 1;
        gameManager->replayPauseRecorded = 1;
        g_SoundPlayer.QueueCommand(6, 0, "Pause");
        g_SoundPlayer.PlaySoundByIdx(SOUND_PAUSE, 0);
        supervisor->UpdateGameTime();
    }

    if ((gameManager->flags & 2u) != 0)
    {
        if (g_ReplayInputStates[2].word06 != 0)
            supervisor->curState = 1;

        ++gameManager->demoFrameCount;
        if (gameManager->demoFrameCount == 6000)
        {
            ScreenEffect::RegisterChain(
                SCREEN_EFFECT_FULL_FADE_OUT, 120, 0, 0, 0, 0x23, 2);
            supervisor->FadeOutMusic(3.0f);
        }
        if (gameManager->demoFrameCount == 6120)
        {
            supervisor->curState = 1;
            return CHAIN_CALLBACK_RESULT_BREAK;
        }
    }

    if (gameManager->inGameMenu == 1 ||
        gameManager->inGameMenu == 2 ||
        gameManager->menuState97C8Active != 0 ||
        gameManager->menuStateA7A8Active != 0)
    {
        return CHAIN_CALLBACK_RESULT_BREAK;
    }

    if (!globalManager.gameSubsystem->IsBlocked())
    {
        ++g_GameManager.activeFrames;

        if (++g_GameManager.rankElapsedFrames % g_GameManager.rankStepInterval ==
            g_GameManager.rankStepInterval - 1 &&
            static_cast<int>(
                ++g_GameManager.rankLevel) >
                    g_GameManager.rankMax)
        {
            g_GameManager.rankLevel = g_GameManager.rankMax;
        }

        g_GameManager.rankTierFrames++;
        // These difficulty counters belong to each side's subsystem1 object;
        // the separate state buffer is allocated as 0xA0 bytes.
        // Increment the four real Player difficulty counters with the
        // original per-side below-16 bounds tests and read chronology.
        if (g_GameManager.rankElapsedFrames % 3600u == 3599u)
        {
            if (globalManager.sides[0].playerLifecycle->header.state7C < 16)
                ++globalManager.sides[0].playerLifecycle->header.state7C;
            if (globalManager.sides[0].playerLifecycle->header.state80 < 16)
                ++globalManager.sides[0].playerLifecycle->header.state80;
            if (globalManager.sides[1].playerLifecycle->header.state7C < 16)
                ++globalManager.sides[1].playerLifecycle->header.state7C;
            if (globalManager.sides[1].playerLifecycle->header.state80 < 16)
                ++globalManager.sides[1].playerLifecycle->header.state80;
        }

        if (g_GameManager.rankTier < 6 &&
            g_GameManager.rankTierFrames % 720u == 719u)
        {
            ++g_GameManager.rankTier;
        }

        if ((globalManager.flags & 0x1800u) == 0 &&
            (globalManager.sides[0].flags & 1u) == 0)
        {
            unsigned int elapsed = gameManager->rankElapsedFrames;
            int increase;
            if (elapsed < 1800u)
                increase = 3;
            else if (elapsed < 3600u)
                increase = 4;
            else
                increase = elapsed < 5400u ? 6 : 7;
            g_GameManager.exGaugeBonus = static_cast<int>(
                static_cast<unsigned int>(g_GameManager.exGaugeBonus) +
                static_cast<unsigned int>(increase));
        }

        if (g_GameManager.exGaugeBonus > 10000)
        {
            // Sample an unsigned four-lane value before the later int adjustment.
            unsigned short laneSample =
                g_ReplayRng.NextU16() % 4;
            int lane = laneSample;
            if (lane == g_GameManager.lastSpawnLane)
            {
                lane++;
                if (lane >= 4)
                    lane = 0;
            }

            // This signed spawn-credit accumulator is an actual i386 DWORD;
            // subtract the redeemed threshold modulo the original word size.
            g_GameManager.exGaugeBonus -= 10000;
            CardAttackSpawnPosition position;
            position.x = 0.0f;
            position.z = 0.0f;
            g_GameManager.lastSpawnLane = lane;
            position.y = -32.0f;

            Enemy *object =
                static_cast<Enemy *>(
                    static_cast<EnemyManagerCardAttackSpawnView *>(globalManager.sides[0].enemyManager)
                        ->SpawnEnemyRecord(19, &position, 830, -2, 10000, 0, 0));
            object->itemDropType = lane;
            object->secondaryFlags |= 0x2000u;

            object =
                static_cast<Enemy *>(
                    static_cast<EnemyManagerCardAttackSpawnView *>(globalManager.sides[1].enemyManager)
                        ->SpawnEnemyRecord(19, &position, 830, -2, 10000, 0, 0));
            object->secondaryFlags |= 0x2000u;
            object->itemDropType = lane;

            g_SoundPlayer.PlaySoundByIdx(SOUND_WARNING, 0);
            globalManager.sides[0].frontSide->ClearState(1);
            globalManager.sides[1].frontSide->ClearState(1);
        }
    }

    for (int sideIndex = 0; sideIndex < GameplaySetupNativeSides::PlayableCount; sideIndex++)
    {
        if (globalManager.sides[sideIndex].state->value08 >= 1000000000u)
            globalManager.sides[sideIndex].state->value08 = 999999999u;

        if (globalManager.sides[sideIndex].state->value04 !=
            globalManager.sides[sideIndex].state->value08)
        {
            if (globalManager.sides[sideIndex].state->value08 <
                globalManager.sides[sideIndex].state->value04)
            {
                globalManager.sides[sideIndex].state->value08 =
                    globalManager.sides[sideIndex].state->value04;
            }

            unsigned int step =
                (globalManager.sides[sideIndex].state->value08 -
                 globalManager.sides[sideIndex].state->value04) /
                15u;
            if (step >= 578910u)
                step = 578910u;
            else if (step == 0)
                step = 1;

            if (globalManager.sides[sideIndex].state->value0C < step)
                globalManager.sides[sideIndex].state->value0C = step;
            if (globalManager.sides[sideIndex].state->value04 +
                    globalManager.sides[sideIndex].state->value0C >
                globalManager.sides[sideIndex].state->value08)
            {
                globalManager.sides[sideIndex].state->value0C =
                    globalManager.sides[sideIndex].state->value08 -
                    globalManager.sides[sideIndex].state->value04;
            }
            globalManager.sides[sideIndex].state->value04 +=
                globalManager.sides[sideIndex].state->value0C;
            if (globalManager.sides[sideIndex].state->value04 >=
                globalManager.sides[sideIndex].state->value08)
            {
                globalManager.sides[sideIndex].state->value0C = 0;
                globalManager.sides[sideIndex].state->value04 =
                    globalManager.sides[sideIndex].state->value08;
            }
        }
    }

    if (g_GameManager.gameMode == 0)
    {
        if (globalManager.sides[0].state->value04 >=
            2000000u * globalManager.sides[0].state->phase + 1000000u)
        {
            globalManager.AdvanceTimedState();
        }
    }
    if (g_GameManager.gameMode == 1 &&
        globalManager.sides[0].state->value04 >=
            500000u * (static_cast<unsigned int>(
            globalManager.sides[0].state->phase) + 1u))
    {
        globalManager.AdvanceTimedState();
    }

    ++gameManager->stageFrameCount;
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}


int GameManagerSetupLayout::OnDraw(GameManagerSetupLayout *gameManager)
{
    SupervisorSetupLayout *supervisor =
        reinterpret_cast<SupervisorSetupLayout *>(&g_Supervisor);

    if (gameManager->inGameMenu != 0)
        gameManager->inGameMenu = 2;

    if (supervisor->curState != 2)
        return CHAIN_CALLBACK_RESULT_BREAK;

    if ((gameManager->flags & 0x60u) == 0x20u)
        return CHAIN_CALLBACK_RESULT_BREAK;

    if (gameManager->gameplaySetupState != 0)
        return CHAIN_CALLBACK_RESULT_BREAK;

    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

int GameManagerSetupLayout::RegisterChain()
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    GameManagerSetupLayout *manager = &globalManager;

    globalManager.stageFrameCount = 0;
    g_GameManagerCalcChain.callback =
        (ChainCallback)GameManagerSetupLayout::OnUpdate;
    g_GameManagerCalcChain.addedCallback =
        (ChainLifetimeCallback)GameManagerSetupLayout::AddedCallback;
    g_GameManagerCalcChain.deletedCallback =
        (ChainLifetimeCallback)GameManagerSetupLayout::DeletedCallback;
    g_GameManagerCalcChain.arg = manager;
    if (g_Chain.AddToCalcChain(&g_GameManagerCalcChain, 2))
        return -1;

    g_GameManagerDrawChain.callback =
        (ChainCallback)GameManagerSetupLayout::OnDraw;
    g_GameManagerDrawChain.addedCallback = NULL;
    g_GameManagerDrawChain.deletedCallback = NULL;
    g_GameManagerDrawChain.arg = manager;
    g_Chain.AddToDrawChain(&g_GameManagerDrawChain, 5);
    return 0;
}


int GameManagerSetupLayout::AddedCallback(GameManagerSetupLayout *gameManager)
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    SupervisorSetupLayout *supervisor =
        reinterpret_cast<SupervisorSetupLayout *>(&g_Supervisor);

    if (supervisor->curState != 3 &&
        supervisor->curState != 12 &&
        supervisor->curState != 10)
    {
        supervisor->flags |= 0x200;
    }
    else
    {
        supervisor->flags &= ~0x200u;
    }

    SetupLoadingPosition position;
    position.z = 0.0f;
    globalManager.gameplaySetupState = 1;

    if (supervisor->wantedState2 == 1)
    {
        position.x = 500.0f;
        position.y = 440.0f;
        supervisor->SetupLoadingVmsAndInitCapture(&position);
        supervisor->StartEffect(0);
    }
    else
    {
        position.x = 280.0f;
        position.y = 430.0f;
        supervisor->SetupLoadingVmsAndInitCapture(&position);
    }

    if ((gameManager->flags & 0x60u) >= 0x40u)
        gameManager->flags = (gameManager->flags & ~0x40u) | 0x20u;

    supervisor->ThreadStart((LPTHREAD_START_ROUTINE)GameplaySetupThread, NULL);
    supervisor->UpdateGameTime();
    supervisor->UpdatePlayTime();
    return 0;
}




int GameManagerSetupLayout::DeletedCallback(GameManagerSetupLayout *gameManager)
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    SupervisorSetupLayout *supervisor =
        reinterpret_cast<SupervisorSetupLayout *>(&g_Supervisor);

    globalManager.sides[0].previousCharacterId = globalManager.sides[0].characterId;
    globalManager.sides[1].previousCharacterId = globalManager.sides[1].characterId;
    globalManager.valueF8 = globalManager.valueF4;
    gameManager->flags &= ~4u;

    if (supervisor->curState != 3 &&
        supervisor->curState != 12 &&
        supervisor->curState != 10)
    {
        supervisor->value598 = 1;
    }
    else
    {
        supervisor->value598 = 0;
    }

    memset(g_AsciiManager.scorePopups, 0, sizeof(g_AsciiManager.scorePopups));

    SetupStateBuffer *state =
        globalManager.sides[0].state;
    if (state != NULL)
    {
        g_TitleScoreRecord.score = state->value08;
        g_TitleScoreRecord.category0 =
            static_cast<unsigned char>(globalManager.sides[0].characterId);
        g_TitleScoreRecord.category1 =
            static_cast<unsigned char>(globalManager.setupMode);
        g_TitleScoreRecord.scoreDigit = state->value14;
        g_TitleScoreRecord.value10 = 0.0f;
        g_TitleScoreRecord.magic = 0x52435348u;
        g_TitleScoreRecord.unknown17 = 0;
        g_TitleScoreRecord.chapterSizeCopy = sizeof(g_TitleScoreRecord);
        g_TitleScoreRecord.chapterSize = sizeof(g_TitleScoreRecord);
        g_TitleScoreRecord.version = 2;
        g_TitleScoreRecord.runtimeMarker = 0;
    }

    if ((globalManager.flags & 8u) != 0 && supervisor->value598 != 0)
    {
        ReleaseStageObject(gameManager->stageObject);
        gameManager->stageObject = NULL;
    }

    SetupSideState *side = &gameManager->sides[0];
    int sideCount = GameplaySetupNativeSides::PlayableCount;
    do
    {
        ReleaseSubsystem0(side->background);
        side->background = NULL;
        PlayerRelease(static_cast<Player *>(side->playerLifecycle));
        side->playerLifecycle = NULL;
        EtamaController::Release(static_cast<EtamaController *>(side->etama));
        side->etama = NULL;
        EffectManager::Release(static_cast<EffectManager *>(side->effectManager));
        side->effectManager = NULL;
        ReleaseSubsystem4(side->enemyManager);
        side->enemyManager = NULL;
        CardAttack::Destroy(static_cast<CardAttack *>(side->cardAttack));
        side->cardAttack = NULL;
        FrontSide::Destroy(static_cast<FrontSide *>(side->frontSide));
        side->frontSide = NULL;
        side++;
    } while (--sideCount != 0);

    ReleaseGameSubsystem(gameManager->gameSubsystem);
    gameManager->gameSubsystem = NULL;
    ExAttackController::Release(static_cast<ExAttackController *>(gameManager->secondarySubsystem));
    gameManager->secondarySubsystem = NULL;
    EffectManager::Release(gameManager->sides[GameplaySetupNativeSides::SharedEffectIndex].effectManager);
    gameManager->sides[GameplaySetupNativeSides::SharedEffectIndex].effectManager = NULL;

    if (gameManager->configuration != NULL)
    {
        operator delete(gameManager->configuration);
        gameManager->configuration = NULL;
    }

    while (g_SoundPlayer.ProcessQueues())
    {
    }

    g_GameManager.stageFrameCount = 0;
    return 0;
}


void GameManagerSetupLayout::AdvanceTimedState()
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    SetupStateBuffer *state =
        globalManager.sides[0].state;

    if (state->value00 < 7.0f)
    {
        state->value00 += 1.0f;
        g_SoundPlayer.PlaySoundByIdx(SOUND_EXTEND, 0);
        state = globalManager.sides[0].state;
    }

    state->phase = static_cast<int>(static_cast<unsigned int>(state->phase) + 1u);

    SetupStateBuffer *thresholdState =
        globalManager.sides[0].state;
    if (globalManager.gameMode == 1)
    {
        if (thresholdState->phase >= 8)
            thresholdState->phase = 99999;
    }
    else if (thresholdState->phase >= 5)
    {
        thresholdState->phase = 99999;
    }
}


void GameManagerSetupLayout::CleanupGameplayState()
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    ResetGameManager(&globalManager);
    g_AsciiManager.Reset();
    globalManager.gameSubsystem->InitializeMessageRuntime();
    ResetExAttackRecords(static_cast<ExAttackController *>(globalManager.secondarySubsystem));

    for (int sideIndex = 0; sideIndex < GameplaySetupNativeSides::PlayableCount; sideIndex++)
    {
        SetupSideState *side = &globalManager.sides[sideIndex];
        side->flags &= ~1u;
        static_cast<Background *>(side->background)->ClearSpellBackgroundState();
        static_cast<Player *>(side->playerLifecycle)->InitializeAddedState();
        static_cast<EtamaController *>(side->etama)->ResetProjectiles();
        static_cast<EffectManager *>(side->effectManager)->ResetPool();
        static_cast<EnemyManager *>(side->enemyManager)->ResetForGameplayCleanup();
        static_cast<CardAttack *>(side->cardAttack)->RefreshResource();
        static_cast<FrontSide *>(side->frontSide)->ResetTransitionState();
    }

    globalManager.sides[GameplaySetupNativeSides::SharedEffectIndex].effectManager->ResetPool();

    if (globalManager.gameMode == 2)
    {
        globalManager.rankLevel = static_cast<int>(
            static_cast<unsigned int>(globalManager.rankLevel) - 8u);
        if (globalManager.rankLevel < globalManager.rankMin)
            globalManager.rankLevel = globalManager.rankMin;
    }
    else
    {
        int stageValue = globalManager.rankMin;

        switch (globalManager.setupMode)
        {
        case DIFFICULTY_EASY:
            globalManager.rankLevel = globalManager.stageNumber / 3 + 1;
            globalManager.rankMax = globalManager.stageNumber / 2 + 6;
            globalManager.rankStepInterval = static_cast<int>(
                600u * (static_cast<unsigned int>(stageValue) + 3u));
            break;
        case DIFFICULTY_NORMAL:
            globalManager.rankLevel = static_cast<int>(
                static_cast<unsigned int>(globalManager.stageNumber) + 1u);
            globalManager.rankMax = static_cast<int>(
                static_cast<unsigned int>(globalManager.stageNumber) + 10u);
            globalManager.rankStepInterval = static_cast<int>(
                600u * (static_cast<unsigned int>(stageValue) + 2u));
            break;
        case DIFFICULTY_HARD:
            globalManager.rankLevel = static_cast<int>(
                static_cast<unsigned int>(globalManager.stageNumber) + 3u);
            globalManager.rankMax = globalManager.stageNumber / 2 + 15;
            globalManager.rankStepInterval = static_cast<int>(
                600u * static_cast<unsigned int>(stageValue) + 900u);
            break;
        case DIFFICULTY_LUNATIC:
            globalManager.rankLevel = static_cast<int>(
                static_cast<unsigned int>(globalManager.stageNumber) + 6u);
            globalManager.rankMax = globalManager.stageNumber / 2 + 17;
            globalManager.rankStepInterval = static_cast<int>(
                600u * static_cast<unsigned int>(stageValue) + 900u);
            break;
        case DIFFICULTY_EXTRA:
            globalManager.rankLevel = 18;
            globalManager.rankMax = 22;
            globalManager.rankStepInterval = static_cast<int>(
                600u * (static_cast<unsigned int>(stageValue) + 1u));
            break;
        default:
            break;
        }

        // The retail difficulty and stage limits are computed as native
        // modulo-32 DWORD multiplications and subtractions. Keep the
        // final signed threshold comparisons after restoring their word bits.
        // The pinned build coalesces the per-case limits into this final
        // publication, followed by the conditional minimum publication.
        globalManager.rankLevel = static_cast<int>(
            static_cast<unsigned int>(globalManager.rankLevel) -
            2u * static_cast<unsigned int>(stageValue));
        if (globalManager.rankLevel < 1)
            globalManager.rankLevel = 1;
    }

    globalManager.rankElapsedFrames = 0;
    globalManager.stageFrameCount = 0;
    globalManager.exGaugeBonus = static_cast<int>(
        static_cast<unsigned int>(globalManager.exGaugeBonus) - 1000u);
    if (globalManager.exGaugeBonus < 0)
        globalManager.exGaugeBonus = 0;
}

void __fastcall GameplaySetupThread(void *unused)
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    SupervisorSetupLayout *supervisor = reinterpret_cast<SupervisorSetupLayout *>(&g_Supervisor);
    unsigned int previousMode;
    int sideIndex;

    (void)unused;

    ResetGameManager(&globalManager);
    FormatCurrentDateString(g_TitleScoreRecord.date);

    globalManager.flags |= 4;
    globalManager.flags &= ~0x1800u;
    globalManager.lastSpawnLane = -1;
    previousMode = globalManager.gameMode;
    globalManager.activeFrames = 0;
    globalManager.stageFrameCount = 0;
    globalManager.stageStartupMode = 1;
    globalManager.instructionMask = 0xff;
    globalManager.rankTier = 2;
    globalManager.exGaugeBonus = 0;
    globalManager.rankTierFrames = 0;
    globalManager.demoFrameCount = 0;
    globalManager.rankMin = 0;
    globalManager.roundsToWin = (previousMode == 2) + 1;
    globalManager.flags &= ~0x4000u;
    globalManager.side0WinCount = 0;
    globalManager.side1WinCount = 0;

    if ((globalManager.flags & 8) == 0)
    {
        if (supervisor->flags & 0x200)
        {
            memset(globalManager.usedCharacters, 0, sizeof(globalManager.usedCharacters));
            goto mode_ready;
        }
    }
    else
    {
        memset(globalManager.usedCharacters, 0, sizeof(globalManager.usedCharacters));
        if (supervisor->flags & 0x200)
            goto mode_ready;
        previousMode = globalManager.gameMode;
    }

    if (previousMode == 0 || previousMode == 1)
        globalManager.stageNumber = static_cast<int>(static_cast<unsigned int>(globalManager.stageNumber) + 1u);

mode_ready:
    if (globalManager.configuration != NULL)
    {
        operator delete(globalManager.configuration);
        globalManager.configuration = NULL;
    }

    GameConfiguration *allocation =
        static_cast<GameConfiguration *>(operator new(sizeof(GameConfiguration)));
    GameConfiguration *newConfiguration = allocation;
    if (allocation != NULL)
        allocation->Initialize();
    else
        newConfiguration = NULL;
    globalManager.configuration = newConfiguration;
    *globalManager.configuration = supervisor->cfg;
    globalManager.speed = 1.0f;

    if (supervisor->flags & 0x200)
    {
        g_GameManager.flags &= ~0x2000u;

        for (sideIndex = 0; sideIndex < GameplaySetupNativeSides::PlayableCount; sideIndex++)
        {
            if (g_GameManager.sides[sideIndex].state != NULL)
            {
                operator delete(g_GameManager.sides[sideIndex].state);
                g_GameManager.sides[sideIndex].state = NULL;
            }
            g_GameManager.sides[sideIndex].state =
                static_cast<SetupStateBuffer *>(
                    operator new(sizeof(SetupStateBuffer)));
            memset(g_GameManager.sides[sideIndex].state, 0, sizeof(SetupStateBuffer));
        }

        if (g_GameManager.gameMode == 0)
            g_GameManager.sides[0].state->value00 =
                static_cast<float>(g_GameManager.configuration->valueAC) + 2.0f;
        else
            g_GameManager.sides[0].state->value00 = 0.0f;

        g_GameManager.replayManager->Release();
        g_GameManager.stageObject = NULL;

        if ((g_GameManager.flags & 8) == 0)
        {
            g_GameManager.seedCopy = g_ReplayRng.seed;
            g_GameManager.SelectOpponentConfiguration();
            g_GameManager.replayManager = ReplayManager::Create(0, NULL);
        }
        else
        {
            g_GameManager.replayManager = ReplayManager::Create(
                1, reinterpret_cast<const char *>(&g_GameManager.modeByte));
            g_GameManager.SelectOpponentConfiguration();
        }
    }
    else
    {
        if (g_GameManager.gameMode == 0)
        {
            SetupStateBuffer *state =
                g_GameManager.sides[0].state;
            if (state->value04 >= 2000000u * state->phase + 1000000u)
                globalManager.AdvanceTimedState();
        }
        if (g_GameManager.gameMode == 1)
        {
            SetupStateBuffer *state =
                g_GameManager.sides[0].state;
            if (state->value04 >= 500000u * (static_cast<unsigned int>(state->phase) + 1u))
                globalManager.AdvanceTimedState();
        }

        if ((g_GameManager.flags & 8) == 0)
        {
            g_GameManager.seedCopy = g_ReplayRng.seed;
            g_GameManager.SelectOpponentConfiguration();
            DispatchReplayStage(
                g_GameManager.replayManager, 0);
        }
        else
        {
            DispatchReplayStage(
                g_GameManager.replayManager, 1);
            g_GameManager.SelectOpponentConfiguration();
        }

        if (g_GameManager.gameMode == 0 || g_GameManager.gameMode == 1)
            memset(g_GameManager.sides[1].state, 0, sizeof(SetupStateBuffer));
    }

    g_Supervisor.InitializeViewports();
    g_GameManager.rankElapsedFrames = 0;
    globalManager.gameSubsystem =
        static_cast<FrontFactoryConstructView *>(CreateGameSubsystem());
    if (globalManager.gameSubsystem == NULL)
        goto setup_failed;

    PreloadPlayerAnmResources();

    for (sideIndex = 0; sideIndex < GameplaySetupNativeSides::PlayableCount; sideIndex++)
    {
        if (g_GameManager.sides[sideIndex].selector != 0)
            g_GameManager.configuration->sideFocusMode[static_cast<unsigned int>(sideIndex)] = 0;
        g_GameManager.sides[sideIndex].flags &= ~1u;

        g_GameManager.sides[sideIndex].background = Background::Create(sideIndex);
        if (g_GameManager.sides[sideIndex].background == NULL)
            goto setup_failed;
        g_GameManager.sides[sideIndex].playerLifecycle = PlayerRegisterChain(0, sideIndex, g_GameManager.sides[sideIndex].selector);
        if (g_GameManager.sides[sideIndex].playerLifecycle == NULL)
            goto setup_failed;
        g_GameManager.sides[sideIndex].etama = EtamaController::Register(sideIndex);
        if (g_GameManager.sides[sideIndex].etama == NULL)
            goto setup_failed;
        g_GameManager.sides[sideIndex].effectManager = EffectManager::Create(sideIndex, 0x100, 7);
        if (g_GameManager.sides[sideIndex].effectManager == NULL)
            goto setup_failed;
        g_GameManager.sides[sideIndex].enemyManager = EnemyManager::Create(sideIndex);
        if (g_GameManager.sides[sideIndex].enemyManager == NULL)
            goto setup_failed;
        g_GameManager.sides[sideIndex].cardAttack = CardAttack::Create(sideIndex);
        if (g_GameManager.sides[sideIndex].cardAttack == NULL)
            goto setup_failed;
        g_GameManager.sides[sideIndex].frontSide = FrontSide::Create(sideIndex);
        if (g_GameManager.sides[sideIndex].frontSide == NULL)
            goto setup_failed;
    }

    globalManager.sides[GameplaySetupNativeSides::SharedEffectIndex].effectManager = EffectManager::Create(GameplaySetupNativeSides::SharedEffectIndex, 0x320, 1);
    if (globalManager.sides[GameplaySetupNativeSides::SharedEffectIndex].effectManager == NULL)
        goto setup_failed;

    globalManager.secondarySubsystem = ExAttackController::Register();
    if (globalManager.secondarySubsystem == NULL)
        goto setup_failed;

    switch (g_GameManager.difficulty)
    {
    case DIFFICULTY_EXTRA:
        g_GameManager.rankLevel = 18;
        g_GameManager.sides[0].playerLifecycle->header.state7C = 10;
        g_GameManager.sides[0].playerLifecycle->header.state80 = 10;
        g_GameManager.sides[1].playerLifecycle->header.state7C = 10;
        g_GameManager.sides[1].playerLifecycle->header.state80 = 10;
        g_GameManager.rankStepInterval = 600;
        g_GameManager.rankMax = 22;
        break;

    case DIFFICULTY_NORMAL:
        g_GameManager.rankLevel = 1;
        g_GameManager.sides[0].playerLifecycle->header.state7C = 1;
        g_GameManager.sides[0].playerLifecycle->header.state80 = 1;
        g_GameManager.sides[1].playerLifecycle->header.state7C = 1;
        g_GameManager.sides[1].playerLifecycle->header.state80 = 1;
        if (g_GameManager.gameMode == 2)
        {
            g_GameManager.rankStepInterval = 900;
            g_GameManager.rankMax = 20;
        }
        else
        {
            g_GameManager.rankStepInterval = 1200;
            g_GameManager.rankLevel = static_cast<int>(static_cast<unsigned int>(g_GameManager.stageNumber) + 1u);
            g_GameManager.rankMax = static_cast<int>(static_cast<unsigned int>(g_GameManager.stageNumber) + 10u);
        }
        break;

    // The mode-1 fixed-rate arm is kept before the mode-3/2 cases in the
    // source switch. VC7.1 then schedules its shared publishing blocks as
    // in the original binary, including the mode-0 short back-jump.
    case DIFFICULTY_LUNATIC:
        g_GameManager.rankLevel = 8;
        g_GameManager.sides[0].playerLifecycle->header.state7C = 8;
        g_GameManager.sides[0].playerLifecycle->header.state80 = 8;
        g_GameManager.sides[1].playerLifecycle->header.state7C = 8;
        g_GameManager.sides[1].playerLifecycle->header.state80 = 8;
        if (g_GameManager.gameMode == 2)
        {
            g_GameManager.rankStepInterval = 900;
            g_GameManager.rankMax = 22;
            break;
        }
        g_GameManager.rankStepInterval = 720;
        g_GameManager.rankLevel = static_cast<int>(static_cast<unsigned int>(g_GameManager.stageNumber) + 6u);
        g_GameManager.rankMax = g_GameManager.stageNumber / 2 + 17;
        break;

    case DIFFICULTY_HARD:
        g_GameManager.rankLevel = 6;
        g_GameManager.sides[0].playerLifecycle->header.state7C = 4;
        g_GameManager.sides[0].playerLifecycle->header.state80 = 4;
        g_GameManager.sides[1].playerLifecycle->header.state7C = 4;
        g_GameManager.sides[1].playerLifecycle->header.state80 = 4;
        if (g_GameManager.gameMode == 2)
        {
            g_GameManager.rankStepInterval = 720;
            g_GameManager.rankMax = 22;
            break;
        }
        g_GameManager.rankStepInterval = 900;
        g_GameManager.rankLevel = static_cast<int>(static_cast<unsigned int>(g_GameManager.stageNumber) + 3u);
        g_GameManager.rankMax = g_GameManager.stageNumber / 2 + 15;
        break;

    case DIFFICULTY_EASY:
        g_GameManager.rankLevel = 1;
        g_GameManager.sides[0].playerLifecycle->header.state7C = 1;
        g_GameManager.sides[0].playerLifecycle->header.state80 = 1;
        g_GameManager.sides[1].playerLifecycle->header.state7C = 1;
        g_GameManager.sides[1].playerLifecycle->header.state80 = 1;
        g_GameManager.rankStepInterval = 1800;
        // Mode 2 uses the fixed rate; other modes use round-derived limits.
        if (g_GameManager.gameMode != 2)
        {
            g_GameManager.rankLevel = g_GameManager.stageNumber / 3 + 1;
            g_GameManager.rankMax = g_GameManager.stageNumber / 2 + 6;
        }
        else
        {
            g_GameManager.rankMax = 16;
        }
        break;
    default:
        {}
    }

    SupervisorCalculateFps(0);
    FinishLoading(&g_Supervisor);
    while ((g_GameManager.flags & 0x60u) != 0)
        Sleep(17);

    g_GameManager.gameplaySetupState = 0;
    supervisor->runningSubthreadHandle = 0;
    supervisor->subthreadCloseRequestActive = 0;
    supervisor->subthreadActive = 0;
    supervisor->screenTransitionCountdown = 60;
    supervisor->value59C = 0;
    g_ScreenEffectCounter = 2;
    supervisor->systemTime = timeGetTime();
    return;

setup_failed:
    g_GameManager.gameplaySetupState = 2;
    FinishLoading(&g_Supervisor);
    supervisor->runningSubthreadHandle = 0;
    supervisor->subthreadCloseRequestActive = 0;
    supervisor->subthreadActive = 0;
    supervisor->value59C = 0;
    g_ScreenEffectCounter = 2;
}

void __fastcall ResetGameManager(GameManagerSetupLayout *manager)
{
    for (int i = 0; i < 3; ++i)
        manager->sides[i].flags &= ~1u;

    manager->rankElapsedFrames = 0;
    manager->rankTier = 2;
    manager->rankTierFrames = 0;
    manager->activeFrames = 0;
    manager->valueBC = 0;
    manager->value110 = 0;
    manager->gameplaySetupWaitFrames = 0;
    manager->playtimeFrames = 0;
    manager->replayPauseRecorded = 0;
    manager->inGameMenu = 0;
    manager->menuState97C8Active = 0;
    manager->menuStateA7A8Active = 0;
    reinterpret_cast<GameManager *>(manager)->value380 = 0;
}

// The gameplay cleanup resets the actual native Supervisor frame-time
// multiplier at +0x5B8, the same field consumed by Player movement, ECL,
// bullet integration and Title. There is no extra cut-chain Supervisor.
typedef char GameManagerCutChainNativeSupervisorRateAt5B8[
    (offsetof(Supervisor, framerateMultiplier) == 0x5B8 &&
     sizeof(Supervisor) == 0x7B0) ? 1 : -1];

void __fastcall GameManager_CutChain()
{
    GameManagerSetupLayout &globalManager =
        *reinterpret_cast<GameManagerSetupLayout *>(&g_GameManager);

    if (globalManager.sides[0].state->value08 >= 1000000000u)
        globalManager.sides[0].state->value08 = 999999999u;
    globalManager.sides[0].state->value04 =
        globalManager.sides[0].state->value08;

    if (globalManager.sides[1].state->value08 >= 1000000000u)
        globalManager.sides[1].state->value08 = 999999999u;
    globalManager.sides[1].state->value04 =
        globalManager.sides[1].state->value08;

    g_Supervisor.framerateMultiplier = 1.0f;
    g_Chain.Cut(&g_GameManagerCalcChain);
    g_Chain.Cut(&g_GameManagerDrawChain);
}

void __fastcall FormatCurrentDateString(char *buffer)
{
    time_t now;
    time(&now);
    strftime(buffer, 10, "%y/%m/%d", localtime(&now));
}

// --- Merged from src/GameManagerPlayfield.cpp ---

int GameManager::IsWithinPlayfield(
    float x, float y, float width, float height)
{
    if (width / 2.0f + x < -144.0f)
        return 0;
    if (144.0f < x - width / 2.0f)
        return 0;
    if (height / 2.0f + y < 0.0f)
        return 0;
    if (448.0f < y - height / 2.0f)
        return 0;
    return 1;
}
