#pragma once

#include <stddef.h>

struct EffectManager;
struct EnemyRewardPlayerView;
class EtamaController;
struct PlayerLifecycleView;
struct Background;
struct EnemyManagerView;
struct CardAttack;
struct FrontSide;
struct FrontSidePlayerRuntimeView;
struct FrontSideSideRuntimeView;
struct AsciiPlayerPopupPositionView;
struct AsciiGameSideRuntimeView;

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

struct AsciiGameManagerSideView
{
    // Native exact 0x40F860 score publication through side +0x1C.
    void AddScore(int score);
    union { unsigned char unknown00[4]; void *subsystem0; Background *background; };
    // The same original +0x04..+0x1C gameplay side controllers are consumed
    // by GameManager setup, ECL/Enemy and the replay/ASCII owners.
    union {
        AsciiPlayerPopupPositionView *player;
        PlayerLifecycleView *playerLifecycle;
        EnemyRewardPlayerView *rewardPlayer;
        FrontSidePlayerRuntimeView *hudPlayer;
        void *subsystem1;
        void *playerSubsystem;
    };
    union { EtamaController *etama; void *subsystem2; unsigned char unknown08[4]; };
    union { EffectManager *effectManager; void *subsystem3; };
    union { void *subsystem4; EnemyManagerView *enemyManager; void *attackTarget; };
    union { void *subsystem5; CardAttack *cardAttack; void *attackOwner; };
    union { void *subsystem6; FrontSide *frontSide; };
    union { AsciiGameSideRuntimeView *runtime; AsciiGameSideRuntimeView *state; FrontSideSideRuntimeView *hudRuntime; unsigned char unknown1C[4]; };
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
    (sizeof(AsciiGameManagerSideView) == 0x38) ? 1 : -1];
// Genuine Create/Register call targets independently identify these side
// subsystems; the aliases do not change the 0x38-byte i386 storage record.
typedef char AsciiGameManagerTypedSubsystemsAtOffsets[
    (offsetof(AsciiGameManagerSideView, background) == 0x00 &&
     offsetof(AsciiGameManagerSideView, playerLifecycle) == 0x04 &&
     offsetof(AsciiGameManagerSideView, etama) == 0x08 &&
     offsetof(AsciiGameManagerSideView, effectManager) == 0x0C &&
     offsetof(AsciiGameManagerSideView, enemyManager) == 0x10 &&
     offsetof(AsciiGameManagerSideView, cardAttack) == 0x14 &&
     offsetof(AsciiGameManagerSideView, frontSide) == 0x18) ? 1 : -1];

typedef char AsciiGameManagerEnemySideAliases[
    (offsetof(AsciiGameManagerSideView, rewardPlayer) == 0x04 &&
     offsetof(AsciiGameManagerSideView, playerLifecycle) == 0x04 &&
     offsetof(AsciiGameManagerSideView, cardAttack) == 0x14 &&
     offsetof(AsciiGameManagerSideView, characterId) == 0x20 &&
     offsetof(AsciiGameManagerSideView, flagBits) == 0x34) ? 1 : -1];

typedef char AsciiGameManagerNativeSetupSideOffsets[
    (offsetof(AsciiGameManagerSideView, subsystem0) == 0x00 &&
     offsetof(AsciiGameManagerSideView, subsystem1) == 0x04 &&
     offsetof(AsciiGameManagerSideView, subsystem2) == 0x08 &&
     offsetof(AsciiGameManagerSideView, subsystem3) == 0x0C &&
     offsetof(AsciiGameManagerSideView, subsystem4) == 0x10 &&
     offsetof(AsciiGameManagerSideView, subsystem5) == 0x14 &&
     offsetof(AsciiGameManagerSideView, subsystem6) == 0x18 &&
     offsetof(AsciiGameManagerSideView, state) == 0x1C &&
     offsetof(AsciiGameManagerSideView, characterId) == 0x20 &&
     offsetof(AsciiGameManagerSideView, previousCharacterId) == 0x24 &&
     offsetof(AsciiGameManagerSideView, selector) == 0x28 &&
     offsetof(AsciiGameManagerSideView, flags) == 0x34) ? 1 : -1];

