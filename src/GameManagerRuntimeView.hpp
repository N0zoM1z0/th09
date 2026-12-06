#pragma once

#include "Float3.hpp"
#include "GameManagerSideState.hpp"

#include <stddef.h>

struct EffectManager;
class EtamaController;
struct Player;
struct ReplayInputGateView;
struct Background;
struct EnemyManager;
struct CardAttack;
struct FrontSide;
struct ReplayManager;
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
struct GameSideRuntime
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
    (offsetof(GameSideRuntime, value08) == 0x08 &&
     offsetof(GameManagerSide, state) == 0x1C) ? 1 : -1];

typedef GameSideRuntime SetupStateBuffer;
// The 33-byte original score leaf adds signed score/10 at side-runtime
// +0x08. This shares the exact native scoreboard word with value08;
// no second side-score allocation or signedness-changing memory copy.
typedef char AsciiGameSideNativeScoreWordAt08[
    (sizeof(GameSideRuntime) == 0xA0 &&
     offsetof(GameSideRuntime, value08) == 0x08 &&
     offsetof(GameSideRuntime, score) == 0x08) ? 1 : -1];

typedef char AsciiGameSideNativeScoreSizeIsA0[
    (sizeof(GameSideRuntime) == 0xA0 &&
     offsetof(GameSideRuntime, resultTransition) == 0x34 &&
     offsetof(GameSideRuntime, phase) == 0x10 &&
     offsetof(GameSideRuntime, value14) == 0x14) ? 1 : -1];

struct GameManager
{
    GameManagerSide sides[2];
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
    union { void *stageObject; ReplayManager *replayManager; };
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
    (offsetof(GameManager, instructionMask) == 0x120 &&
     offsetof(GameManager, instructionMaskLowByte) == 0x120 &&
     offsetof(GameManager, value380) == 0x380 &&
     sizeof(GameManager) == 0x390) ? 1 : -1];
typedef char AsciiGameManagerNativeCardAttackTransitionFlags[
    (offsetof(GameManager, flags) == 0x134 &&
     sizeof(GameManager) == 0x390) ? 1 : -1];
typedef char AsciiGameManagerSideCharacterAt20[
    (offsetof(GameManagerSide, characterId) == 0x20) ? 1 : -1];

typedef char AsciiGameManagerSidePlayerAt04[
    (offsetof(GameManagerSide, player) == 0x04) ? 1 : -1];
typedef char AsciiGameManagerSideRuntimeAt1C[
    (offsetof(GameManagerSide, runtime) == 0x1C) ? 1 : -1];
typedef char AsciiGameManagerSideEtamaAt08[
    (offsetof(GameManagerSide, etama) == 0x08) ? 1 : -1];
typedef char AsciiGameManagerSideEffectManagerAt0C[
    (offsetof(GameManagerSide, effectManager) == 0x0C) ? 1 : -1];
typedef char AsciiGameManagerField0FC[
    (offsetof(GameManager, stageNumber) == 0x0FC) ? 1 : -1];
typedef char AsciiGameManagerValueAtB4[
    (offsetof(GameManager, rankLevel) == 0xB4) ? 1 : -1];
typedef char AsciiGameManagerSetupCountersAtB0[
    (offsetof(GameManager, rankElapsedFrames) == 0xB0 &&
     offsetof(GameManager, rankLevel) == 0xB4 &&
     offsetof(GameManager, rankTier) == 0xB8 &&
     offsetof(GameManager, rankTierFrames) == 0xC0 &&
     offsetof(GameManager, rankStepInterval) == 0xC4 &&
     offsetof(GameManager, rankMax) == 0xC8 &&
     offsetof(GameManager, exGaugeBonus) == 0xCC &&
     offsetof(GameManager, activeFrames) == 0xD0 &&
     offsetof(GameManager, stageObject) == 0xD4 &&
     offsetof(GameManager, replayManager) == 0xD4 &&
     offsetof(GameManager, usedCharacters) == 0xD8 &&
     offsetof(GameManager, configuration) == 0xE8) ? 1 : -1];
typedef char AsciiGameManagerSpeedAtEC[
    (offsetof(GameManager, speed) == 0xEC) ? 1 : -1];
typedef char AsciiGameManagerGameModeAt118[
    (offsetof(GameManager, gameMode) == 0x118) ? 1 : -1];
typedef char AsciiGameManagerNativeSetupControlOffsets[
    (offsetof(GameManager, valueF4) == 0xF4 &&
     offsetof(GameManager, valueF8) == 0xF8 &&
     offsetof(GameManager, stageNumber) == 0xFC &&
     offsetof(GameManager, rankMin) == 0x100 &&
     offsetof(GameManager, roundsToWin) == 0x104 &&
     offsetof(GameManager, difficulty) == 0x11C &&
     offsetof(GameManager, instructionMask) == 0x120 &&
     offsetof(GameManager, gameplaySetupState) == 0x124 &&
     offsetof(GameManager, gameplaySetupWaitFrames) == 0x128 &&
     offsetof(GameManager, playtimeFrames) == 0x12C &&
     offsetof(GameManager, menuState97C8Active) == 0x13D &&
     offsetof(GameManager, menuState97C8Active) == 0x13D &&
     offsetof(GameManager, menuStateA7A8Active) == 0x13E &&
     offsetof(GameManager, demoFrameCount) == 0x140 &&
     offsetof(GameManager, modeByte) == 0x145 &&
     offsetof(GameManager, seed) == 0x146 &&
     offsetof(GameManager, seedCopy) == 0x346) ? 1 : -1];
typedef char AsciiGameManagerDifficultyAt11C[
    (offsetof(GameManager, difficulty) == 0x11C) ? 1 : -1];
typedef char AsciiGameManagerFlagsAt134[
    (offsetof(GameManager, flags) == 0x134) ? 1 : -1];
typedef char AsciiGameManagerReplayStateOffsets[
    (offsetof(GameManager, replayInputGate) == 0xE8 &&
     offsetof(GameManager, replayMode) == 0x114 &&
     offsetof(GameManager, replayPauseRecorded) == 0x130 &&
     offsetof(GameManagerSide, replaySelector) == 0x28) ? 1 : -1];
typedef char AsciiGameManagerMenuAt13C[
    (offsetof(GameManager, inGameMenu) == 0x13C) ? 1 : -1];
typedef char AsciiGameManagerValue348At348[
    (offsetof(GameManager, stageFrameCount) == 0x348) ? 1 : -1];
typedef char AsciiGameManagerCoordinateXAt350[
    (offsetof(GameManager, coordinateOffsetX) == 0x350) ? 1 : -1];
typedef char AsciiGameManagerCoordinateYAt354[
    (offsetof(GameManager, coordinateOffsetY) == 0x354) ? 1 : -1];
// This native allocation, the previously separate 0x390-byte reset view
// and the exact 79-byte coordinate initializer cover the same byte owner.
typedef char AsciiGameManagerNativePlayfieldBounds[
    (offsetof(GameManager, playfieldWidth) == 0x358 &&
     offsetof(GameManager, playfieldHeight) == 0x35C &&
     offsetof(GameManager, playfieldMinX) == 0x360 &&
     offsetof(GameManager, playfieldMinY) == 0x364 &&
     offsetof(GameManager, playfieldClampWidth) == 0x368 &&
     offsetof(GameManager, playfieldClampHeight) == 0x36C &&
     offsetof(GameManager, side0LifeSetting) == 0x378 &&
     offsetof(GameManager, side1LifeSetting) == 0x37C &&
     sizeof(GameManager) == 0x390) ? 1 : -1];

// StartupThread needs only the shared layout while retaining its original
// StartupGameManager-typed external symbol (the type participates in MSVC's
// decorated name). Ordinary owners keep the canonical runtime declaration.
#ifndef TH09_GAME_MANAGER_TYPES_ONLY
extern GameManager g_GameManager;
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
    (sizeof(GameManager) == 0x390 &&
     offsetof(GameManager, usedCharacters) == 0xD8 &&
     sizeof(((GameManager *)0)->usedCharacters) == 16 &&
     offsetof(GameManager, selectedEntry) == 0xF0 &&
     offsetof(GameManager, valueF4) == 0xF4 &&
     offsetof(GameManager, stageNumber) == 0xFC &&
     offsetof(GameManager, difficulty) == 0x11C &&
     offsetof(GameManager, selectedStage) == 0x138 &&
     offsetof(GameManagerSide, selectedParameter) == 0x2C &&
     sizeof(GameManagerSide) == 0x38) ? 1 : -1];

typedef char NativeGameManagerFrontOwnerAtA8[
    (offsetof(GameManager, frontFactory) == 0xA8 &&
     offsetof(GameManager, gameSubsystem) == 0xA8) ? 1 : -1];
