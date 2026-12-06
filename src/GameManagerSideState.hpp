#pragma once

#include <stddef.h>

struct EffectManager;
struct EnemyRewardPlayerView;
class EtamaController;
struct Player;
struct Background;
struct EnemyManager;
struct CardAttack;
struct FrontSide;
struct FrontSidePlayerRuntimeView;
struct FrontSideSideRuntimeView;
struct AsciiPlayerPopupPositionView;
struct GameSideRuntime;

// Shared 0x38-byte gameplay side allocation. Legacy Player names below
// identify the same slots; original C++ names and several roles are unknown.
// TH09 side +0x34 low bit is modified by the exact Enemy ECL callback.
// Keep the bitfield in the shared allocation view, not an Enemy-only copy.
struct EnemySideFlagBits34
{
    unsigned int bit0 : 1;
    unsigned int unknown01_31 : 31;
};
typedef char EnemySideFlagBitsSizeIs04[
    (sizeof(EnemySideFlagBits34) == sizeof(unsigned int)) ? 1 : -1];

struct GameManagerSide
{
    // Native exact 0x40F860 score publication through side +0x1C.
    void AddScore(int score);
    union { unsigned char unknown00[4]; void *subsystem0; Background *background; };
    // The same original +0x04..+0x1C gameplay side controllers are consumed
    // by GameManager setup, ECL/Enemy and the replay/ASCII owners.
    union {
        AsciiPlayerPopupPositionView *player;
        Player *playerLifecycle;
        EnemyRewardPlayerView *rewardPlayer;
        FrontSidePlayerRuntimeView *hudPlayer;
        void *subsystem1;
        void *playerSubsystem;
    };
    union { EtamaController *etama; void *subsystem2; unsigned char unknown08[4]; };
    union { EffectManager *effectManager; void *subsystem3; };
    union { void *subsystem4; EnemyManager *enemyManager; void *attackTarget; };
    union { void *subsystem5; CardAttack *cardAttack; void *attackOwner; };
    union { void *subsystem6; FrontSide *frontSide; };
    union { GameSideRuntime *runtime; GameSideRuntime *state; FrontSideSideRuntimeView *hudRuntime; unsigned char unknown1C[4]; };
    int characterId;
    int previousCharacterId;
    union { int replaySelector; int selector; unsigned char unknown28[4]; };
    union {
        unsigned char unknown2C[8];
        struct {
            union { unsigned int selectedParameterU32; int selectedParameter; };
            union { unsigned int auxPathIndexU32; int auxPathIndex; };
        };
    };
    union { unsigned int flags; EnemySideFlagBits34 flagBits; };
};

typedef char AsciiGameManagerSideViewSizeIs38[
    (sizeof(GameManagerSide) == 0x38) ? 1 : -1];
// Genuine Create/Register call targets independently identify these side
// subsystems; the aliases do not change the 0x38-byte i386 storage record.
typedef char AsciiGameManagerTypedSubsystemsAtOffsets[
    (offsetof(GameManagerSide, background) == 0x00 &&
     offsetof(GameManagerSide, playerLifecycle) == 0x04 &&
     offsetof(GameManagerSide, etama) == 0x08 &&
     offsetof(GameManagerSide, effectManager) == 0x0C &&
     offsetof(GameManagerSide, enemyManager) == 0x10 &&
     offsetof(GameManagerSide, cardAttack) == 0x14 &&
     offsetof(GameManagerSide, frontSide) == 0x18) ? 1 : -1];

typedef char AsciiGameManagerEnemySideAliases[
    (offsetof(GameManagerSide, rewardPlayer) == 0x04 &&
     offsetof(GameManagerSide, playerLifecycle) == 0x04 &&
     offsetof(GameManagerSide, cardAttack) == 0x14 &&
     offsetof(GameManagerSide, characterId) == 0x20 &&
     offsetof(GameManagerSide, flagBits) == 0x34) ? 1 : -1];

typedef char AsciiGameManagerNativeSetupSideOffsets[
    (offsetof(GameManagerSide, subsystem0) == 0x00 &&
     offsetof(GameManagerSide, subsystem1) == 0x04 &&
     offsetof(GameManagerSide, subsystem2) == 0x08 &&
     offsetof(GameManagerSide, subsystem3) == 0x0C &&
     offsetof(GameManagerSide, subsystem4) == 0x10 &&
     offsetof(GameManagerSide, subsystem5) == 0x14 &&
     offsetof(GameManagerSide, subsystem6) == 0x18 &&
     offsetof(GameManagerSide, state) == 0x1C &&
     offsetof(GameManagerSide, characterId) == 0x20 &&
     offsetof(GameManagerSide, previousCharacterId) == 0x24 &&
     offsetof(GameManagerSide, selector) == 0x28 &&
     offsetof(GameManagerSide, flags) == 0x34) ? 1 : -1];

