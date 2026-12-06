#pragma once
#include "GameManagerRuntimeView.hpp"

// Shared declaration of the maintained setup owner. Fields remain partial
// target-backed views; original nominal C++ ownership is still provisional.

// Setup resets three physical 0x38-byte records but creates player-side
// controllers only for records 0/1. Record 2 carries the shared EffectManager.
// The unused third-record members have no asserted gameplay role.
struct ReplayManagerView;
struct PlayerSharedRuntimeView;
struct FrontFactoryConstructView;
typedef AsciiGameManagerSideView SetupSideState;
typedef char SetupSideStateSizeCheck[(sizeof(SetupSideState) == 0x38) ? 1 : -1];

struct GameManagerSetupLayout
{
    // Runtime and replay own two playable records; the setup allocation
    // includes one additional physical record for the shared EffectManager.
    enum
    {
        SideRecordCount = sizeof(((AsciiGameManagerView *)0)->sides) /
                          sizeof(((AsciiGameManagerView *)0)->sides[0]) + 1
    };
    SetupSideState sides[SideRecordCount];
    // The +0xA8 gameplay subsystem is the exact native Front allocation
    // returned by CreateGameSubsystem. Its other receiver projection still
    // shares this physical pointer cell for the update path.
    union { FrontFactoryConstructView *gameSubsystem; PlayerSharedRuntimeView *playerSharedRuntime; };
    void *secondarySubsystem;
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
    unsigned char usedCharacters[0x10];
    GameConfiguration *configuration;
    float speed;
    unsigned char unknown_F0[4];
    int valueF4;
    int valueF8;
    int stageNumber;
    int rankMin;
    int roundsToWin;
    int side0WinCount;
    int side1WinCount;
    int value110;
    unsigned char unknown114[4];
    int gameMode;
    int setupMode;
    unsigned int instructionMask;
    int gameplaySetupState;
    int gameplaySetupWaitFrames;
    int playtimeFrames;
    int replayPauseRecorded;
    unsigned int flags;
    unsigned char unknown_138[4];
    unsigned char inGameMenu;
    unsigned char menuState97C8Active;
    unsigned char menuStateA7A8Active;
    unsigned char unknown_13F;
    int demoFrameCount;
    unsigned char unknown_144;
    unsigned char modeByte;
    unsigned short seed;
    unsigned char unknown_148[0x1FE];
    unsigned short seedCopy;
    int stageFrameCount;
    unsigned char unknown_34C[0x28];
    int lastSpawnLane;
    unsigned char unknown_378[0x14];
    int stageStartupMode;

    void AdvanceTimedState();
    static int OnUpdate(GameManagerSetupLayout *gameManager);
    static int OnDraw(GameManagerSetupLayout *gameManager);
    static int AddedCallback(GameManagerSetupLayout *gameManager);
    static int DeletedCallback(GameManagerSetupLayout *gameManager);
    static int RegisterChain();
    static void CleanupGameplayState();
};

// The original reset walks flag words at +0x34/+0x6C/+0xA4. The setup,
// cleanup and delete owners share the EffectManager slot at +0x7C.
typedef char SetupThirdRecordNativeFields[
    (sizeof(GameManagerSetupLayout) == 0x390 &&
     offsetof(GameManagerSetupLayout, sides) + 2 * sizeof(SetupSideState) +
         offsetof(SetupSideState, effectManager) == 0x7C &&
     offsetof(GameManagerSetupLayout, sides) + 2 * sizeof(SetupSideState) +
         offsetof(SetupSideState, flags) == 0xA4 &&
     offsetof(GameManagerSetupLayout, gameSubsystem) == 0xA8 &&
     offsetof(GameManagerSetupLayout, playerSharedRuntime) == 0xA8 &&
     offsetof(GameManagerSetupLayout, secondarySubsystem) == 0xAC) ? 1 : -1];

// Reset clears these original dwords independently of the adjacent rank
// ceiling/rate and replay-mode fields; their higher-level roles stay unknown.
typedef char SetupResetNativeWords[
    (offsetof(GameManagerSetupLayout, valueBC) == 0xBC &&
     offsetof(GameManagerSetupLayout, value110) == 0x110 &&
     sizeof(((GameManagerSetupLayout *)0)->valueBC) == 4 &&
     sizeof(((GameManagerSetupLayout *)0)->value110) == 4) ? 1 : -1];

// Setup allocates/copies the configuration in the same +0xE8 pointer cell
// read by Replay, then releases it from the deleted callback.
typedef char SetupNativeConfigurationAtE8[
    (offsetof(GameManagerSetupLayout, configuration) == 0xE8 &&
     offsetof(GameManagerSetupLayout, configuration) ==
         offsetof(AsciiGameManagerView, configuration) &&
     sizeof(((GameManagerSetupLayout *)0)->configuration) == 4) ? 1 : -1];
