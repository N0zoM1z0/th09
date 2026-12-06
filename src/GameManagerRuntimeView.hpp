#pragma once

#include "Float3.hpp"
#include "GameManagerSideState.hpp"

#include <stddef.h>

struct EffectManager;
class EtamaController;
struct PlayerLifecycleView;
struct ReplayInputGateView;
struct Background;
struct EnemyManagerView;
struct CardAttack;
struct FrontSide;
struct ReplayManagerView;
struct GameConfiguration;
struct OpponentSelectionEntry;
struct FrontFactoryConstructView;
struct CardAttackResourceView;
struct ExAttackController;
struct FrontMessageInitSourceView;
struct FrontMessageSourceView;
struct FrontMessageNeutralSourceView;

struct AsciiPlayerPopupPositionView
{
    unsigned char unknown0000[0x1B88];
    Float3 position;
};

// This is the target-backed 0xA0-byte side score/phase buffer, allocated
// from GameManager setup and read from the ASCII side runtime at +0x1C.
struct AsciiGameSideRuntimeView
{
    float value00;
    unsigned int value04;
    union { unsigned int value08; int score; };
    unsigned int value0C;
    union { unsigned char unknown10[4]; int phase; };
    union { unsigned char counter14; unsigned char value14; };
    unsigned char unknown15[0x34 - 0x15];
    // The original Front transition reads/writes this float at side runtime +0x34.
    float resultTransition;
    unsigned char unknown38[0xA0 - 0x38];
};

// Both the independently exact 33-byte score leaf and real GameManager
// setup operate on the same side +0x1C, runtime +0x08 native score word.
typedef char AsciiGameSideNativeScoreAt08[
    (offsetof(AsciiGameSideRuntimeView, value08) == 0x08 &&
     offsetof(AsciiGameManagerSideView, state) == 0x1C) ? 1 : -1];

typedef AsciiGameSideRuntimeView SetupStateBuffer;
// The 33-byte original score leaf adds signed score/10 at side-runtime
// +0x08. This shares the exact native scoreboard word with value08;
// no second side-score allocation or signedness-changing memory copy.
typedef char AsciiGameSideNativeScoreWordAt08[
    (sizeof(AsciiGameSideRuntimeView) == 0xA0 &&
     offsetof(AsciiGameSideRuntimeView, value08) == 0x08 &&
     offsetof(AsciiGameSideRuntimeView, score) == 0x08) ? 1 : -1];

typedef char AsciiGameSideNativeScoreSizeIsA0[
    (sizeof(AsciiGameSideRuntimeView) == 0xA0 &&
     offsetof(AsciiGameSideRuntimeView, resultTransition) == 0x34 &&
     offsetof(AsciiGameSideRuntimeView, phase) == 0x10 &&
     offsetof(AsciiGameSideRuntimeView, value14) == 0x14) ? 1 : -1];

struct AsciiGameManagerView
{
    AsciiGameManagerSideView sides[2];
    unsigned char unknown070[0x0C];
    EffectManager *sharedEffectManager;
    unsigned char unknown080[0x28];
    // Original +0xA8 pointer is the same 0x1293C-byte Front allocation
    // constructed by CreateGameSubsystem and used by gameplay cleanup.
    union {
        void *gameSubsystem;
        FrontFactoryConstructView *frontFactory;
        CardAttackResourceView *cardAttackResource;
    };
    ExAttackController *exAttackController;
    unsigned int rankElapsedFrames;
    int rankLevel;
    int rankTier;
    int valueBC;
    unsigned int rankTierFrames;
    unsigned int rankStepInterval;
    int rankMax;
    int exGaugeBonus;
    int activeFrames;
    union { void *stageObject; ReplayManagerView *replayManager; };
    unsigned char usedCharacters[16];
    union {
        ReplayInputGateView *replayInputGate;
        GameConfiguration *configuration;
    };
    float speed;
    union {
        unsigned char unknown0F0[4];
        OpponentSelectionEntry *selectedEntry;
        FrontMessageInitSourceView *frontMessageInitSource;
        FrontMessageSourceView *frontMessageSource;
        FrontMessageNeutralSourceView *frontMessageNeutralSource;
        void *neutralMessageSource;
    };
    int valueF4;
    int valueF8;
    int stageNumber;
    union {
        struct {
            int rankMin;
            int roundsToWin;
            int side0WinCount;
            int side1WinCount;
        };
        int runtimeValues[4];
    };
    unsigned char unknown110[4];
    int replayMode;
    int gameMode;
    int difficulty;
    // Native ECL and exact enemy-timeline instruction dispatch share the
    // +0x120 word/byte owner, never a second GameManager projection.
    union { unsigned int instructionMask; unsigned char instructionMaskLowByte; };
    int gameplaySetupState;
    int gameplaySetupWaitFrames;
    int playtimeFrames;
    int replayPauseRecorded;
    // CardAttack::OnUpdate and StartAttack consume exactly the original
    // two-bit transition window in the native +0x134 GameManager flags.
    union {
        unsigned int flags;
        struct {
            unsigned int lowFlags : 11;
            unsigned int transitionBits : 2;
            unsigned int highFlags : 19;
        };
    };
    int selectedStage;
    unsigned char inGameMenu;
    unsigned char menuState97C8Active;
    unsigned char menuStateA7A8Active;
    unsigned char resetFlag;
    int demoFrameCount;
    union {
        struct {
            unsigned char unknown144;
            unsigned char modeByte;
            unsigned short seed;
            unsigned char unknown148[0x346 - 0x148];
        };
        struct {
            unsigned char unknown144_path;
            char selectedReplayPath[260];
        };
    };
    unsigned short seedCopy;
    // Original TH09 ScreenEffect::CalcShakeEnvelope reads this i32 counter.
    int stageFrameCount;
    unsigned char unknown34C[0x350 - 0x34C];
    float coordinateOffsetX;
    float coordinateOffsetY;
    // Same original eight-float playfield record initialized by the
    // independently exact GameManager coordinate-bound initializer.
    float playfieldWidth;
    float playfieldHeight;
    float playfieldMinX;
    float playfieldMinY;
    float playfieldClampWidth;
    float playfieldClampHeight;
    unsigned char unknown370[4];
    int lastSpawnLane;
    union {
        struct {
            int side0LifeSetting;
            int side1LifeSetting;
        };
        int sideLifeSettings[2];
    };
    // Original RunEcl opcode 148 adds 1800 here; the GameManager reset
    // clears exactly the same physical four-byte word at +0x380.
    int value380;
    unsigned char unknown384[0x390 - 0x384];

    int IsWithinPlayfield(float x, float y, float width, float height);
    float TransformPopupX(float value);
    float TransformPopupY(float value);
    float InverseTransformPopupX(float value);
    float InverseTransformPopupY(float value);
    int IsGameMode0();
    int IsGameMode1();
    int IsGameMode2();
    void SelectOpponentConfiguration();
    int IsReplayNeutral();
    int HasFlagBit0();
};

typedef char AsciiGameManagerNativeEclStorage[
    (offsetof(AsciiGameManagerView, instructionMask) == 0x120 &&
     offsetof(AsciiGameManagerView, instructionMaskLowByte) == 0x120 &&
     offsetof(AsciiGameManagerView, value380) == 0x380 &&
     sizeof(AsciiGameManagerView) == 0x390) ? 1 : -1];
typedef char AsciiGameManagerNativeCardAttackTransitionFlags[
    (offsetof(AsciiGameManagerView, flags) == 0x134 &&
     sizeof(AsciiGameManagerView) == 0x390) ? 1 : -1];
typedef char AsciiGameManagerSideCharacterAt20[
    (offsetof(AsciiGameManagerSideView, characterId) == 0x20) ? 1 : -1];

typedef char AsciiGameManagerSidePlayerAt04[
    (offsetof(AsciiGameManagerSideView, player) == 0x04) ? 1 : -1];
typedef char AsciiGameManagerSideRuntimeAt1C[
    (offsetof(AsciiGameManagerSideView, runtime) == 0x1C) ? 1 : -1];
typedef char AsciiGameManagerSideEtamaAt08[
    (offsetof(AsciiGameManagerSideView, etama) == 0x08) ? 1 : -1];
typedef char AsciiGameManagerSideEffectManagerAt0C[
    (offsetof(AsciiGameManagerSideView, effectManager) == 0x0C) ? 1 : -1];
typedef char AsciiGameManagerField0FC[
    (offsetof(AsciiGameManagerView, stageNumber) == 0x0FC) ? 1 : -1];
typedef char AsciiGameManagerValueAtB4[
    (offsetof(AsciiGameManagerView, rankLevel) == 0xB4) ? 1 : -1];
typedef char AsciiGameManagerSetupCountersAtB0[
    (offsetof(AsciiGameManagerView, rankElapsedFrames) == 0xB0 &&
     offsetof(AsciiGameManagerView, rankLevel) == 0xB4 &&
     offsetof(AsciiGameManagerView, rankTier) == 0xB8 &&
     offsetof(AsciiGameManagerView, rankTierFrames) == 0xC0 &&
     offsetof(AsciiGameManagerView, rankStepInterval) == 0xC4 &&
     offsetof(AsciiGameManagerView, rankMax) == 0xC8 &&
     offsetof(AsciiGameManagerView, exGaugeBonus) == 0xCC &&
     offsetof(AsciiGameManagerView, activeFrames) == 0xD0 &&
     offsetof(AsciiGameManagerView, stageObject) == 0xD4 &&
     offsetof(AsciiGameManagerView, replayManager) == 0xD4 &&
     offsetof(AsciiGameManagerView, usedCharacters) == 0xD8 &&
     offsetof(AsciiGameManagerView, configuration) == 0xE8) ? 1 : -1];
typedef char AsciiGameManagerSpeedAtEC[
    (offsetof(AsciiGameManagerView, speed) == 0xEC) ? 1 : -1];
typedef char AsciiGameManagerGameModeAt118[
    (offsetof(AsciiGameManagerView, gameMode) == 0x118) ? 1 : -1];
typedef char AsciiGameManagerNativeSetupControlOffsets[
    (offsetof(AsciiGameManagerView, valueF4) == 0xF4 &&
     offsetof(AsciiGameManagerView, valueF8) == 0xF8 &&
     offsetof(AsciiGameManagerView, stageNumber) == 0xFC &&
     offsetof(AsciiGameManagerView, rankMin) == 0x100 &&
     offsetof(AsciiGameManagerView, roundsToWin) == 0x104 &&
     offsetof(AsciiGameManagerView, difficulty) == 0x11C &&
     offsetof(AsciiGameManagerView, instructionMask) == 0x120 &&
     offsetof(AsciiGameManagerView, gameplaySetupState) == 0x124 &&
     offsetof(AsciiGameManagerView, gameplaySetupWaitFrames) == 0x128 &&
     offsetof(AsciiGameManagerView, playtimeFrames) == 0x12C &&
     offsetof(AsciiGameManagerView, menuState97C8Active) == 0x13D &&
     offsetof(AsciiGameManagerView, menuState97C8Active) == 0x13D &&
     offsetof(AsciiGameManagerView, menuStateA7A8Active) == 0x13E &&
     offsetof(AsciiGameManagerView, demoFrameCount) == 0x140 &&
     offsetof(AsciiGameManagerView, modeByte) == 0x145 &&
     offsetof(AsciiGameManagerView, seed) == 0x146 &&
     offsetof(AsciiGameManagerView, seedCopy) == 0x346) ? 1 : -1];
typedef char AsciiGameManagerDifficultyAt11C[
    (offsetof(AsciiGameManagerView, difficulty) == 0x11C) ? 1 : -1];
typedef char AsciiGameManagerFlagsAt134[
    (offsetof(AsciiGameManagerView, flags) == 0x134) ? 1 : -1];
typedef char AsciiGameManagerReplayStateOffsets[
    (offsetof(AsciiGameManagerView, replayInputGate) == 0xE8 &&
     offsetof(AsciiGameManagerView, replayMode) == 0x114 &&
     offsetof(AsciiGameManagerView, replayPauseRecorded) == 0x130 &&
     offsetof(AsciiGameManagerSideView, replaySelector) == 0x28) ? 1 : -1];
typedef char AsciiGameManagerMenuAt13C[
    (offsetof(AsciiGameManagerView, inGameMenu) == 0x13C) ? 1 : -1];
typedef char AsciiGameManagerValue348At348[
    (offsetof(AsciiGameManagerView, stageFrameCount) == 0x348) ? 1 : -1];
typedef char AsciiGameManagerCoordinateXAt350[
    (offsetof(AsciiGameManagerView, coordinateOffsetX) == 0x350) ? 1 : -1];
typedef char AsciiGameManagerCoordinateYAt354[
    (offsetof(AsciiGameManagerView, coordinateOffsetY) == 0x354) ? 1 : -1];
// This native allocation, the previously separate 0x390-byte reset view
// and the exact 79-byte coordinate initializer cover the same byte owner.
typedef char AsciiGameManagerNativePlayfieldBounds[
    (offsetof(AsciiGameManagerView, playfieldWidth) == 0x358 &&
     offsetof(AsciiGameManagerView, playfieldHeight) == 0x35C &&
     offsetof(AsciiGameManagerView, playfieldMinX) == 0x360 &&
     offsetof(AsciiGameManagerView, playfieldMinY) == 0x364 &&
     offsetof(AsciiGameManagerView, playfieldClampWidth) == 0x368 &&
     offsetof(AsciiGameManagerView, playfieldClampHeight) == 0x36C &&
     offsetof(AsciiGameManagerView, side0LifeSetting) == 0x378 &&
     offsetof(AsciiGameManagerView, side1LifeSetting) == 0x37C &&
     sizeof(AsciiGameManagerView) == 0x390) ? 1 : -1];

// StartupThread needs only the shared layout while retaining its original
// StartupGameManager-typed external symbol (the type participates in MSVC's
// decorated name). Ordinary owners keep the canonical runtime declaration.
#ifndef TH09_GAME_MANAGER_TYPES_ONLY
extern AsciiGameManagerView g_GameManager;
#endif

struct RenderCoordinateOriginView
{
    unsigned char unknown000[0xCC];
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
};

// Opponent selection's original 799-byte exact owner uses these same
// physical +0xD8/+0xF0/+0xF4/+0xFC/+0x11C/+0x138 manager words.
// No independent source-only 0x13C-byte opponent manager is allocated.
typedef char NativeGameManagerOpponentSelectionOffsets[
    (sizeof(AsciiGameManagerView) == 0x390 &&
     offsetof(AsciiGameManagerView, usedCharacters) == 0xD8 &&
     sizeof(((AsciiGameManagerView *)0)->usedCharacters) == 16 &&
     offsetof(AsciiGameManagerView, selectedEntry) == 0xF0 &&
     offsetof(AsciiGameManagerView, valueF4) == 0xF4 &&
     offsetof(AsciiGameManagerView, stageNumber) == 0xFC &&
     offsetof(AsciiGameManagerView, difficulty) == 0x11C &&
     offsetof(AsciiGameManagerView, selectedStage) == 0x138 &&
     offsetof(AsciiGameManagerSideView, selectedParameter) == 0x2C &&
     sizeof(AsciiGameManagerSideView) == 0x38) ? 1 : -1];

typedef char NativeGameManagerFrontOwnerAtA8[
    (offsetof(AsciiGameManagerView, frontFactory) == 0xA8 &&
     offsetof(AsciiGameManagerView, gameSubsystem) == 0xA8) ? 1 : -1];
