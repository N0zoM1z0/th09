#pragma once

#include "Chain.hpp"
#include "ZunTimer.hpp"
#include "Float3.hpp"
#include "GameManagerSideState.hpp"
#include "AnmVmLifecycle.hpp"
#include "PlayerCollisionRegionCreate.hpp"

#include <stddef.h>

struct Bullet;
struct PlayerDamageFloat3;
struct EffectManager;
struct Effect;
class AnmLoaded;

typedef AsciiGameManagerSideView PlayerSideStateView;

typedef char PlayerSideStateSizeIs38[(sizeof(PlayerSideStateView) == 0x38) ? 1 : -1];
typedef char PlayerSideEffectAt0C[(offsetof(PlayerSideStateView, effectManager) == 0x0C) ? 1 : -1];
// Preserve every formerly separate Player-facing slot in the shared record.
typedef char PlayerSideNativeStorageOffsets[
    (offsetof(PlayerSideStateView, playerSubsystem) == 0x04 &&
     offsetof(PlayerSideStateView, unknown08) == 0x08 &&
     offsetof(PlayerSideStateView, attackTarget) == 0x10 &&
     offsetof(PlayerSideStateView, attackOwner) == 0x14 &&
     offsetof(PlayerSideStateView, frontSide) == 0x18 &&
     offsetof(PlayerSideStateView, unknown1C) == 0x1C &&
     offsetof(PlayerSideStateView, characterId) == 0x20 &&
     offsetof(PlayerSideStateView, previousCharacterId) == 0x24 &&
     offsetof(PlayerSideStateView, unknown28) == 0x28 &&
     offsetof(PlayerSideStateView, selectedParameter) == 0x2C &&
     offsetof(PlayerSideStateView, auxPathIndex) == 0x30 &&
     offsetof(PlayerSideStateView, flags) == 0x34) ? 1 : -1];

struct PlayerShtDescriptorView
{
    short fireInterval;
    unsigned char unknown02[0x02];
    float positionOffsetX;
    float positionOffsetY;
    float hitboxX;
    float hitboxY;
    float angle;
    float speed;
    short damage;
    short unknown1E;
    short sourceOptionIndex;
    short shotType;
    short animationIndex;
    short soundIndex;
    void *spawnCallback;
    void *updateCallback;
    void *drawCallback;
    void *collisionCallback;
};

typedef char PlayerShtDescriptorSizeIs38[(sizeof(PlayerShtDescriptorView) == 0x38) ? 1 : -1];
// Independently exact Type1 shot spawn uses these native SHT fields, the
// same 0x38-byte descriptor allocation populated by the SHT file loader.
typedef char PlayerShtNativeType1SpawnFields[
    (offsetof(PlayerShtDescriptorView, positionOffsetX) == 0x04 &&
     offsetof(PlayerShtDescriptorView, positionOffsetY) == 0x08 &&
     offsetof(PlayerShtDescriptorView, sourceOptionIndex) == 0x20 &&
     sizeof(PlayerShtDescriptorView) == 0x38) ? 1 : -1];
// Exact SHT spawn callback type 7 reads two float words from this native
// loader-owned 0x38-byte descriptor. Do not introduce a second descriptor.
typedef char PlayerShtNativeAngleAndSpeed[
    (offsetof(PlayerShtDescriptorView, fireInterval) == 0x00 &&
     offsetof(PlayerShtDescriptorView, angle) == 0x14 &&
     offsetof(PlayerShtDescriptorView, speed) == 0x18 &&
     offsetof(PlayerShtDescriptorView, spawnCallback) == 0x28) ? 1 : -1];

struct PlayerShtPowerLevelView
{
    PlayerShtDescriptorView *descriptors;
    int unknown04;
};

typedef char PlayerShtPowerLevelSizeIs8[(sizeof(PlayerShtPowerLevelView) == 8) ? 1 : -1];

struct PlayerShtFileView
{
    unsigned char unknown00[0x02];
    unsigned short shotPowerLevelCount;
    float hurtboxSize;
    float grazeBoxSize;
    unsigned char unknown0C[0x04];
    float itemCollectionBoxSize;
    float normalAxisSpeed;
    float focusedAxisSpeed;
    float normalDiagonalSpeed;
    float focusedDiagonalSpeed;
    float chargeRate;
    float shotDuration;
    char modePath0[0x40];
    char modePath1[0x40];
    char modePath2[0x40];
    unsigned char unknownEC[0x42C - 0xEC];
    PlayerShtPowerLevelView shotPowerLevels[1];
};

// Loader and both movement consumers share these four target-observed speeds.
typedef char PlayerShtMovementSpeedsAt14[
    (offsetof(PlayerShtFileView, normalAxisSpeed) == 0x14 &&
     offsetof(PlayerShtFileView, focusedAxisSpeed) == 0x18 &&
     offsetof(PlayerShtFileView, normalDiagonalSpeed) == 0x1C &&
     offsetof(PlayerShtFileView, focusedDiagonalSpeed) == 0x20) ? 1 : -1];

// The charge update reads the same SHT object published by the loader.
typedef char PlayerShtChargeFields[
    (offsetof(PlayerShtFileView, chargeRate) == 0x24 &&
     offsetof(PlayerShtFileView, shotDuration) == 0x28 &&
     sizeof(((PlayerShtFileView *)0)->modePath0) == 0x40 &&
     sizeof(((PlayerShtFileView *)0)->modePath1) == 0x40 &&
     sizeof(((PlayerShtFileView *)0)->modePath2) == 0x40) ? 1 : -1];

typedef char PlayerShtModePath0At2C[(offsetof(PlayerShtFileView, modePath0) == 0x2C) ? 1 : -1];
typedef char PlayerShtModePath1At6C[(offsetof(PlayerShtFileView, modePath1) == 0x6C) ? 1 : -1];
typedef char PlayerShtModePath2AtAC[(offsetof(PlayerShtFileView, modePath2) == 0xAC) ? 1 : -1];
typedef char PlayerShtLevelsAt42C[(offsetof(PlayerShtFileView, shotPowerLevels) == 0x42C) ? 1 : -1];

struct PlayerPositionView
{
    float x;
    float y;
    float z;

    PlayerPositionView operator+(const PlayerPositionView &other) const;
    PlayerPositionView operator-(const PlayerPositionView &other) const;
    PlayerPositionView &operator+=(const PlayerPositionView &other);
    PlayerPositionView operator/(float scalar) const;
    operator float *();
};

typedef char PlayerPositionSizeIsC[(sizeof(PlayerPositionView) == 0x0C) ? 1 : -1];
typedef PlayerPositionView PlayerHalfSizeView;

struct PlayerColorBgraView
{
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    unsigned char alpha;
};
typedef char PlayerColorBgraSizeIs4[(sizeof(PlayerColorBgraView) == 4) ? 1 : -1];

// The original ANM loader, Enemy calc and Etama controller bind +0x30
// as height and +0x34 as width in the same native 0x44-byte resource.
// Player VM sprite pointers refer to that shared original allocation.
class AnmLoadedSprite;

struct PlayerHeaderStateView
{
    ZunTimer timer00;
    unsigned char unknown0C[0x5C - 0x0C];
    ZunTimer timer5C;
    ZunTimer timer68;
    unsigned int flags;
    void *selfLink;
    int state7C;
    int state80;
    int state84;
    int state88;
    int state8C;
    int state90;
    int state94;
    AnmLoaded *anmFile;

    PlayerHeaderStateView();
    void Reset();
};
typedef char PlayerHeaderStateSizeIs9C[(sizeof(PlayerHeaderStateView) == 0x9C) ? 1 : -1];
// Original unclassified 0x41EE00 constructor calls exact ZunTimer::ZunTimer
// at Header +0x00, +0x5C and +0x68; VC7.1 naturally emits those calls.
typedef char PlayerHeaderNativeConstructedTimers[
    (offsetof(PlayerHeaderStateView, timer00) == 0x00 &&
     offsetof(PlayerHeaderStateView, timer5C) == 0x5C &&
     offsetof(PlayerHeaderStateView, timer68) == 0x68 &&
     offsetof(PlayerHeaderStateView, flags) == 0x74 &&
     offsetof(PlayerHeaderStateView, selfLink) == 0x78 &&
     sizeof(PlayerHeaderStateView) == 0x9C) ? 1 : -1];

typedef char PlayerHeaderNativeAnmAt98[(offsetof(PlayerHeaderStateView, anmFile) == 0x98) ? 1 : -1];

// Preserve the original Player-specific ctor/rotation method symbols but
// consume exactly the same 0x2A4-byte native VM storage that those methods
// and all original AnmManager interpreters address. No extra instance data.
struct PlayerAnmVmView : AnmVm
{
    PlayerAnmVmView();
    void SetZRotation(float angle);
    void SetBlendModeAdditive();
    void SetBlendModeNormal();
};
typedef char PlayerAnmVmSizeIs2A4[
    (sizeof(PlayerAnmVmView) == sizeof(AnmVm) &&
     sizeof(PlayerAnmVmView) == 0x2A4) ? 1 : -1];
typedef char PlayerAnmVmNativeMembers[
    (offsetof(PlayerAnmVmView, color1Script) == 0x1F0 &&
     offsetof(PlayerAnmVmView, type) == 0x1FC &&
     offsetof(PlayerAnmVmView, pos) == 0x208 &&
     offsetof(PlayerAnmVmView, loadedSprite) == 0x224 &&
     offsetof(PlayerAnmVmView, pos2) == 0x288) ? 1 : -1];

struct PlayerLifecycleView;
struct EnemyView;

// The native Player allocation owns a complete 0x20-byte POD tracking window.
// Do not add a constructed Float3 field here: that would change the original
// Player constructor. Float3 math is borrowed only at its call sites.
struct PlayerEnemyTrackingNativeView
{
    float trackedX;
    float trackedY;
    float trackedZ;
    unsigned char unknown0C[0x0C];
    EnemyView *homingTarget;
    unsigned int trailingWord;
};
typedef char PlayerEnemyTrackingNativeSizeIs20[
    (sizeof(PlayerEnemyTrackingNativeView) == 0x20 &&
     offsetof(PlayerEnemyTrackingNativeView, trackedX) == 0x00 &&
     offsetof(PlayerEnemyTrackingNativeView, trackedY) == 0x04 &&
     offsetof(PlayerEnemyTrackingNativeView, unknown0C) == 0x0C &&
     offsetof(PlayerEnemyTrackingNativeView, homingTarget) == 0x18 &&
     offsetof(PlayerEnemyTrackingNativeView, trailingWord) == 0x1C)
    ? 1 : -1];

struct PlayerCollisionQueryRecordView
{
    PlayerPositionView position00;
    PlayerPositionView origin;
    PlayerPositionView halfSize;
    float radius;
    float angle;
    int unknown2C;

    PlayerCollisionQueryRecordView();
};
typedef char PlayerCollisionQueryRecordSizeIs30[
    (sizeof(PlayerCollisionQueryRecordView) == 0x30) ? 1 : -1];

struct PlayerCollisionQueryStateView
{
    PlayerLifecycleView *ownerPlayer;
    PlayerCollisionQueryRecordView records[128];
    int count;

    // Keep the default constructor implicit. With the record constructor
    // out-of-line, VC7.1 emits the observed 128-element array-helper call.
    // Retail bytes cannot distinguish this from an explicit empty constructor.
    PlayerCollisionQueryRecordView *FindCollision(
        const PlayerPositionView &center,
        const PlayerPositionView &halfSize,
        float extraRadius);
    PlayerCollisionQueryRecordView *FindCollisionAtPlayer();
    void AppendLaserRecord(
        const PlayerPositionView *position,
        const PlayerPositionView *size,
        const PlayerPositionView *origin,
        float angle, int unknown);
    void AppendBoxRecord(
        const PlayerPositionView *position,
        const PlayerPositionView *size,
        int unknown);
    void AppendCircleRecord(
        const PlayerPositionView *position,
        float radius,
        int unknown);
};
typedef char PlayerCollisionQueryStateSizeIs1808[
    (sizeof(PlayerCollisionQueryStateView) == 0x1808) ? 1 : -1];
typedef char PlayerCollisionQueryCountAt1804[
    (offsetof(PlayerCollisionQueryStateView, count) == 0x1804) ? 1 : -1];

// The original Player constructor calls the independently exact 12-byte
// ZunTimer::ZunTimer @0x403390 for every embedded +0x0C-byte timer.
// This alias names the genuine timer, not a second opaque ctor class.
typedef ZunTimer PlayerTimerCtorView;
typedef char PlayerTimerCtorSizeIsC[(sizeof(PlayerTimerCtorView) == 0x0C) ? 1 : -1];
typedef char PlayerTimerCtorNativeFields[
    (offsetof(PlayerTimerCtorView, previous) == 0x00 &&
     offsetof(PlayerTimerCtorView, subFrame) == 0x04 &&
     offsetof(PlayerTimerCtorView, current) == 0x08) ? 1 : -1];

struct PlayerConstructedVector3View
{
    float x;
    float y;
    float z;
    PlayerConstructedVector3View();
};
typedef char PlayerConstructedVector3SizeIsC[(sizeof(PlayerConstructedVector3View) == 0x0C) ? 1 : -1];

struct PlayerLifecycleView;
typedef int (__fastcall *PlayerOptionUpdateCallback)(
    PlayerLifecycleView *player, void *option);

// The option's +0x000..+0x2A3 region has the same physical VM extent as
// the independently exact original AnmVm constructor and script interpreter.
// Its 0x2F4-byte enclosing option ctor retains its own original method ABI;
// the original C++ class composition is not asserted beyond this storage.
struct PlayerOptionStateCtorView
{
    AnmVm vm;
    Float3 position;
    unsigned char unknown2B0[0x2E0 - 0x2B0];
    ZunTimer timer;
    PlayerOptionUpdateCallback updateCallback;
    unsigned char unknown2F0[4];

    PlayerOptionStateCtorView();
};
typedef char PlayerOptionStateCtorSizeIs2F4[(sizeof(PlayerOptionStateCtorView) == 0x2F4) ? 1 : -1];
typedef char PlayerOptionNativeAnmVmAt00[
    (sizeof(AnmVm) == 0x2A4 &&
     offsetof(PlayerOptionStateCtorView, vm) == 0x00 &&
     offsetof(PlayerOptionStateCtorView, vm) +
         offsetof(AnmVm, pos) == 0x208 &&
     offsetof(PlayerOptionStateCtorView, vm) +
         offsetof(AnmVm, loadedSprite) == 0x224 &&
     offsetof(PlayerOptionStateCtorView, vm) +
         offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];
typedef char PlayerOptionStatePositionAt2A4[
    (offsetof(PlayerOptionStateCtorView, position) == 0x2A4) ? 1 : -1];
typedef char PlayerOptionStateTimerAt2E0[
    (offsetof(PlayerOptionStateCtorView, timer) == 0x2E0) ? 1 : -1];
typedef char PlayerOptionStateUpdateAt2EC[
    (offsetof(PlayerOptionStateCtorView, updateCallback) == 0x2EC) ? 1 : -1];

struct PlayerShotCtorView;
typedef int (__fastcall *PlayerShotUpdateCallback)(
    PlayerLifecycleView *player, PlayerShotCtorView *shot);
typedef int (__fastcall *PlayerShotDrawCallback)(
    PlayerLifecycleView *player, PlayerShotCtorView *shot);

struct PlayerShotCtorView
{
    PlayerAnmVmView vm;
    PlayerPositionView position;
    // Original shot ctor at 0x41F030 passes this +0x2B0 allocation to
    // __ehvec_ctor with 0x20 entries of 0x0C bytes, followed by +0x430
    // collision half-size and the independently observed +0x43C velocity.
    PlayerConstructedVector3View trailVectors[32];
    PlayerPositionView hitbox;
    PlayerPositionView velocity;
    float auxiliary;
    float speed;
    float angle;
    PlayerTimerCtorView timer;
    short damage;
    short state;
    short shotType;
    unsigned char unknown466[2];
    short sourceOption;
    // Native trail segment count; draw/update callbacks consume two history
    // samples per segment from the 32 constructed 0x0C-byte vectors.
    short trailSegmentCount;
    short animationIndex;
    unsigned char tintFlag;
    unsigned char unknown46F;
    short mode;
    unsigned char flag;
    unsigned char unknown473;
    PlayerShotUpdateCallback updateCallback;
    PlayerShotDrawCallback drawCallback;
    // Complete native 0x484-byte Player shot tail. The shooter publishes
    // these two exact pointer fields after successful callback dispatch.
    void *collisionCallback;
    PlayerShtDescriptorView *descriptor;

    PlayerShotCtorView();
};
typedef char PlayerShotCtorSizeIs484[(sizeof(PlayerShotCtorView) == 0x484) ? 1 : -1];
typedef char PlayerShotPositionAt2A4[(offsetof(PlayerShotCtorView, position) == 0x2A4) ? 1 : -1];
typedef char PlayerShotNativeConstructedVectors[
    (offsetof(PlayerShotCtorView, trailVectors) == 0x2B0 &&
     sizeof(((PlayerShotCtorView *)0)->trailVectors) == 0x180 &&
     sizeof(((PlayerShotCtorView *)0)->trailVectors[0]) == 0x0C &&
     offsetof(PlayerShotCtorView, hitbox) == 0x430) ? 1 : -1];
typedef char PlayerShotVelocityAt43C[(offsetof(PlayerShotCtorView, velocity) == 0x43C) ? 1 : -1];
typedef char PlayerShotTimerAt454[(offsetof(PlayerShotCtorView, timer) == 0x454) ? 1 : -1];
typedef char PlayerShotStateAt462[(offsetof(PlayerShotCtorView, state) == 0x462) ? 1 : -1];
typedef char PlayerShotTypeAt464[(offsetof(PlayerShotCtorView, shotType) == 0x464) ? 1 : -1];
// Original-exact shot callbacks and SHT descriptors share these short
// fields in the native 0x484-byte PlayerShotCtor allocation.
typedef char PlayerShtNativeShotInitFullFields[
    (offsetof(PlayerShtDescriptorView, hitboxX) == 0x0C &&
     offsetof(PlayerShtDescriptorView, hitboxY) == 0x10 &&
     offsetof(PlayerShtDescriptorView, damage) == 0x1C &&
     offsetof(PlayerShtDescriptorView, shotType) == 0x22 &&
     offsetof(PlayerShtDescriptorView, animationIndex) == 0x24 &&
     offsetof(PlayerShtDescriptorView, soundIndex) == 0x26) ? 1 : -1];
typedef char PlayerShotNativeInitializationFields[
    (offsetof(PlayerShotCtorView, damage) == 0x460 &&
     offsetof(PlayerShotCtorView, mode) == 0x470 &&
     offsetof(PlayerShotCtorView, flag) == 0x472 &&
     offsetof(PlayerShotCtorView, unknown473) == 0x473 &&
     offsetof(PlayerShotCtorView, timer) == 0x454) ? 1 : -1];

typedef char PlayerShotNativeSourceAndField[
    (offsetof(PlayerShotCtorView, sourceOption) == 0x468 &&
     offsetof(PlayerShotCtorView, trailSegmentCount) == 0x46A &&
     offsetof(PlayerShotCtorView, animationIndex) == 0x46C) ? 1 : -1];
typedef char PlayerShotTintAt46E[(offsetof(PlayerShotCtorView, tintFlag) == 0x46E) ? 1 : -1];
typedef char PlayerShotUpdateCallbackAt474[
    (offsetof(PlayerShotCtorView, updateCallback) == 0x474) ? 1 : -1];
typedef char PlayerShotDrawCallbackAt478[
    (offsetof(PlayerShotCtorView, drawCallback) == 0x478 &&
     offsetof(PlayerShotCtorView, collisionCallback) == 0x47C &&
     offsetof(PlayerShotCtorView, descriptor) == 0x480) ? 1 : -1];

// Original Player+0x3031C group: the reset word and transition countdown
// share this actual 0x1C-byte state allocation with other Player owners.
struct PlayerState3031CView
{
    // Original ctor at 0x41EE20 calls the 12-byte ZunTimer constructor
    // on this first word; exact shot spawn publishes a pointer at +0x0C.
    ZunTimer timer00;
    PlayerShotCtorView *shot;
    int stateWord;
    unsigned char unknown14[4];
    int transitionCounter;
    PlayerState3031CView();
};
typedef char PlayerState3031CSizeIs1C[(sizeof(PlayerState3031CView) == 0x1C) ? 1 : -1];
typedef char PlayerNativeTransitionStateWords[
    (offsetof(PlayerState3031CView, timer00) == 0x00 &&
     sizeof(((PlayerState3031CView *)0)->timer00) == 0x0C &&
     offsetof(PlayerState3031CView, shot) == 0x0C &&
     offsetof(PlayerState3031CView, stateWord) == 0x10 &&
     offsetof(PlayerState3031CView, transitionCounter) == 0x18) ? 1 : -1];

struct PlayerOwnerStateView;
typedef int (__fastcall *PlayerOwnerRewardCallback)(
    PlayerOwnerStateView *state, PlayerPositionView *position);

struct PlayerOwnerStateView
{
    union { void *owner; PlayerLifecycleView *playerOwner; };
    int state;
    int maxState;
    int value0C;
    int maxValue;
    ZunTimer timer14;
    ZunTimer timer20;
    int rewardMeter;
    int spawnCounter;
    int value34;
    int state38;
    int activeFrameCounter;
    union { void *callback; PlayerOwnerRewardCallback rewardCallback; };

    PlayerOwnerStateView();
    void PrepareReset();
    void Reset();
    void ApplyReward(PlayerPositionView *position,
                    int value0, int value1, int value2, int value3);
    void ApplyRewardWithStateAdvance(PlayerPositionView *position,
                    int value0, int value1, int value2, int value3);
};
typedef char PlayerOwnerStateSizeIs44[(sizeof(PlayerOwnerStateView) == 0x44) ? 1 : -1];
typedef char PlayerOwnerStateNativeFullMembers[
    (offsetof(PlayerOwnerStateView, owner) == 0x00 &&
     offsetof(PlayerOwnerStateView, state) == 0x04 &&
     offsetof(PlayerOwnerStateView, maxState) == 0x08 &&
     offsetof(PlayerOwnerStateView, value0C) == 0x0C &&
     offsetof(PlayerOwnerStateView, maxValue) == 0x10 &&
     offsetof(PlayerOwnerStateView, timer14) == 0x14 &&
     offsetof(PlayerOwnerStateView, timer20) == 0x20 &&
     offsetof(PlayerOwnerStateView, rewardMeter) == 0x2C &&
     offsetof(PlayerOwnerStateView, spawnCounter) == 0x30 &&
     offsetof(PlayerOwnerStateView, value34) == 0x34 &&
     offsetof(PlayerOwnerStateView, state38) == 0x38 &&
     offsetof(PlayerOwnerStateView, activeFrameCounter) == 0x3C &&
     offsetof(PlayerOwnerStateView, callback) == 0x40) ? 1 : -1];

struct PlayerTailStateCtorView
{
    int type;
    PlayerPositionView position;
    PlayerPositionView velocity;
    int active;
    PlayerAnmVmView vm;

    PlayerTailStateCtorView();
};
typedef char PlayerTailStateCtorSizeIs2C4[(sizeof(PlayerTailStateCtorView) == 0x2C4) ? 1 : -1];
typedef char PlayerTailStateTypeAt00[
    (offsetof(PlayerTailStateCtorView, type) == 0x00) ? 1 : -1];
typedef char PlayerTailStatePositionAt04[
    (offsetof(PlayerTailStateCtorView, position) == 0x04) ? 1 : -1];
typedef char PlayerTailStateVelocityAt10[
    (offsetof(PlayerTailStateCtorView, velocity) == 0x10) ? 1 : -1];
typedef char PlayerTailStateActiveAt1C[
    (offsetof(PlayerTailStateCtorView, active) == 0x1C) ? 1 : -1];
typedef char PlayerTailStateVmAt20[
    (offsetof(PlayerTailStateCtorView, vm) == 0x20) ? 1 : -1];

// Original Player movement writes these 0x20 bytes between the item-box
// half size and four option records. AddedState and gameplay pattern code
// independently read the same angle/speed fields at +0x1CD8..+0x1CE8.
struct PlayerMovementFields
{
    PlayerPositionView velocity;
    float movementAngle;
    float speedMultiplier0;
    float speedMultiplier1;
    float speedMultiplier2;
    float speedMultiplier3;
};
typedef char PlayerMovementFieldsSize20[
    (sizeof(PlayerMovementFields) == 0x20) ? 1 : -1];
typedef char PlayerMovementAngleAt0C[
    (offsetof(PlayerMovementFields, movementAngle) == 0x0C) ? 1 : -1];
typedef char PlayerMovementScaleLastAt1C[
    (offsetof(PlayerMovementFields, speedMultiplier3) == 0x1C) ? 1 : -1];

// The Player +0x1B80 DWORD is shared by focus state, charge attack and
// the separately named added-state flag. Keep the opaque bits in one native
// word rather than treating each gameplay owner as a different storage.
struct PlayerFlagBits1B80View
{
    unsigned int focusState : 2;
    unsigned int chargeAttackActive : 1;
    unsigned int frontSideClearPending : 1;
    unsigned int unknown04_31 : 28;
};
typedef char PlayerFlagBits1B80SizeIs4[
    (sizeof(PlayerFlagBits1B80View) == sizeof(unsigned int)) ? 1 : -1];

struct PlayerLifecycleView
{
    int updateState;
    unsigned char playerType;
    unsigned char unknown0005[0x03];
    int sideIndex;
    PlayerSideStateView *sideState;
    PlayerSideStateView *opponentState;
    ChainElem *calcChain;
    ChainElem *drawChainHighPrio;
    ChainElem *drawChainLowPrio;
    int selector;
    PlayerHeaderStateView header;
    PlayerAnmVmView mainVm;
    Effect *focusEffect;
    Effect *secondaryEffect;
    PlayerCollisionQueryStateView collisionQuery;
    PlayerTimerCtorView stateTimer;
    union
    {
        unsigned int flags;
        PlayerFlagBits1B80View flagBits;
    };
    unsigned int unknown1B84;
    PlayerPositionView position;
    PlayerPositionView previousPosition;
    PlayerConstructedVector3View positionHistory[16];
    PlayerPositionView collisionBoundsMin;
    PlayerPositionView collisionBoundsMax;
    PlayerPositionView grazeBoundsMin;
    PlayerPositionView grazeBoundsMax;
    PlayerPositionView itemBoundsMin;
    PlayerPositionView itemBoundsMax;
    PlayerHalfSizeView hurtboxHalfSize;
    PlayerHalfSizeView grazeHalfSize;
    PlayerHalfSizeView itemCollectionHalfSize;
    PlayerMovementFields movement;
    PlayerOptionStateCtorView optionStates[4];
    // Native collision-region state within this Player allocation. The
    // separate CreateRegion receiver uses these same physical coordinates.
    PlayerCollisionRegionCreateRegionView collisionRegions[512];
    PlayerCollisionRegionCreateRegionView collisionRegionSentinel;
    PlayerCollisionRegionCreateRegionView *activeB100[514];
    PlayerCollisionRegionCreateRegionView *releasedB908[514];
    int collisionRegionActiveCount;
    int collisionRegionReleasedCount;
    unsigned char unknownC118[0xC11C - 0xC118];
    PlayerShotCtorView shots[128];
    PlayerState3031CView transitionState;
    PlayerShtFileView *primaryShtFile;
    unsigned char unknown3033C[0x30354 - 0x3033C];
    unsigned char shotCollisionCount;
    unsigned char unknown30355[0x30358 - 0x30355];
    int movementDirection;
    float horizontalSpeed;
    float verticalSpeed;
    PlayerEnemyTrackingNativeView tracking;
    float scalar30384;
    float scalar30388;
    PlayerTimerCtorView timer3038C;
    PlayerTimerCtorView timer30398;
    PlayerTimerCtorView timer303A4;
    PlayerTimerCtorView timer303B0;
    PlayerTimerCtorView timer303BC;
    PlayerTimerCtorView timer303C8;
    PlayerTimerCtorView timer303D4;
    Effect *stateEffect;
    unsigned char unknown303E4[0x303F0 - 0x303E4];
    int tableValue303F0;
    int tableValue303F4;
    int tableValue303F8;
    int tableValue303FC;
    int tableValue30400;
    void *callback30404;
    void *callback30408;
    unsigned char unknown3040C[0x04];
    PlayerOwnerStateView ownerState;
    PlayerTailStateCtorView tailStates[4];
    PlayerPositionView targetOverride;

    PlayerLifecycleView();
    void InitializeType(unsigned char playerType);
    void InitializeAddedState();
    void UpdateBeforeState();
    int GetUpdateState();
    void SetUpdateState(int state);
    int CalcDamageToEnemy(PlayerDamageFloat3 *position, PlayerDamageFloat3 *hitbox,
                          int *primaryAccumulator, int *bombHit,
                          int *secondaryAccumulator);
    PlayerCollisionRegionCreateRegionView *CreateRectType1(
        const PlayerRegionPointView *center, float width, float height,
        int lifetime, int delay);
    PlayerCollisionRegionCreateRegionView *CreateRectType0(
        const PlayerRegionPointView *center, float width, float height,
        int value, int lifetime, int delay);
    PlayerCollisionRegionCreateRegionView *CreateCircleType0(
        const PlayerRegionPointView *center, float radius, float radiusGrowth,
        int value, int lifetime, int delay);
    PlayerCollisionRegionCreateRegionView *CreateRectType4(
        const PlayerRegionPointView *center, float width, float height,
        int value, int lifetime, int delay);
    PlayerCollisionRegionCreateRegionView *CreateCircleType2(
        const PlayerRegionPointView *center, float radius, float radiusGrowth,
        int value, int lifetime, int delay);
    PlayerCollisionRegionCreateRegionView *AllocateCollisionRegion(
        const PlayerRegionPointView *center, int lifetime, int delay);
    PlayerCollisionRegionCreateRegionView *CreateCircleType1(
        const PlayerRegionPointView *center, float radius, float radiusGrowth,
        int lifetime, int delay);
    PlayerCollisionRegionCreateRegionView *CreateCircleType4(
        const PlayerRegionPointView *center, float radius, float radiusGrowth,
        int value, int lifetime, int delay);
    int UpdateMovementAndOptions();
    // ConfigureState3Effect13/14/15 handle bomb modes 0/1/2 directly.
    int CheckBulletCollision(
        PlayerPositionView *position,
        PlayerPositionView *collisionSize,
        Bullet *bullet);
    int CheckGrazeCollision(
        PlayerPositionView *position,
        PlayerPositionView *collisionSize,
        Bullet *bullet);
    int CalcItemBoxCollision(PlayerPositionView *position, PlayerPositionView *halfSize);
    int CalcCircleCollision(PlayerPositionView *position, float radius);
    int CalcItemCollectionCollision(PlayerPositionView *position, PlayerPositionView *size);
    int CalcLaserHitbox(
        PlayerPositionView *position,
        PlayerPositionView *halfSize,
        PlayerPositionView *origin,
        float angle,
        int expandForGraze);
    void __fastcall InitializeShot(PlayerShotCtorView *shot,
                                    PlayerShtDescriptorView *entry);
    // Native directional offset resolver used by the gameplay selector.
    float *ResolvePatternOffset(
        int pattern, int alternate, float *offsetX, float *offsetY);
    void UpdateShots();
    void __fastcall SpawnShots(int value, int powerLevel);
    int UpdateChargeAttack();
    void AddRespawnResource(float value);
    void SubtractResourceClamped(float amount);
    Effect *ConfigureState3Effect13();
    Effect *ConfigureState3Effect14();
    Effect *ConfigureState3Effect15();
    void EnterDeathState();
    void UpdateHeavyState();
    void DrawActiveShots();
    void SpawnRewardTailState(int type, PlayerPositionView *position);
    void DrawTailStates();
    void DrawHitShots();

    static int __fastcall OnUpdate(PlayerLifecycleView *player);
    static int __fastcall AddedCallback(PlayerLifecycleView *player);
    static int __fastcall OnDrawHighPrio(PlayerLifecycleView *player);
    static int __fastcall OnDrawLowPrio(PlayerLifecycleView *player);
};

// All 512 recyclable 0x44-byte region records are native Player members.
// The same concrete record class serves CreateRegion, the Player collision
// boss, and exact AddedState initialization, without new constructors.
typedef char PlayerLifecycleNativeFullRegionPool[
    (offsetof(PlayerLifecycleView, collisionRegions) == 0x28BC &&
     sizeof(((PlayerLifecycleView *)0)->collisionRegions) == 512 * 0x44 &&
     offsetof(PlayerLifecycleView, collisionRegionSentinel) == 0xB0BC &&
     offsetof(PlayerLifecycleView, activeB100) == 0xB100 &&
     offsetof(PlayerLifecycleView, releasedB908) == 0xB908 &&
     sizeof(((PlayerLifecycleView *)0)->collisionRegions[0]) ==
         sizeof(PlayerCollisionRegionCreateRegionView)) ? 1 : -1];

typedef char PlayerLifecycleNativeRegionAllocation[
    (offsetof(PlayerLifecycleView, collisionRegionSentinel) ==
         offsetof(PlayerCollisionRegionCreateView, embeddedB0BC) &&
     offsetof(PlayerLifecycleView, activeB100) ==
         offsetof(PlayerCollisionRegionCreateView, activeB100) &&
     offsetof(PlayerLifecycleView, releasedB908) ==
         offsetof(PlayerCollisionRegionCreateView, releasedB908) &&
     offsetof(PlayerLifecycleView, collisionRegionActiveCount) ==
         offsetof(PlayerCollisionRegionCreateView, activeCountC110) &&
     offsetof(PlayerLifecycleView, collisionRegionReleasedCount) ==
         offsetof(PlayerCollisionRegionCreateView, releasedCountC114) &&
     sizeof(((PlayerLifecycleView *)0)->activeB100) ==
         sizeof(((PlayerCollisionRegionCreateView *)0)->activeB100) &&
     sizeof(((PlayerLifecycleView *)0)->releasedB908) ==
         sizeof(((PlayerCollisionRegionCreateView *)0)->releasedB908)) ? 1 : -1];

typedef char PlayerLifecycleSizeIs30F70[(sizeof(PlayerLifecycleView) == 0x30F70) ? 1 : -1];
typedef char PlayerLifecycleTypeAt04[
    (offsetof(PlayerLifecycleView, playerType) == 0x04) ? 1 : -1];
typedef char PlayerLifecycleSideIndexAt08[(offsetof(PlayerLifecycleView, sideIndex) == 0x08) ? 1 : -1];
typedef char PlayerLifecycleHeaderAt24[(offsetof(PlayerLifecycleView, header) == 0x24) ? 1 : -1];
typedef char PlayerLifecycleMainVmAtC0[(offsetof(PlayerLifecycleView, mainVm) == 0xC0) ? 1 : -1];
typedef char PlayerLifecycleFocusEffectAt364[
    (offsetof(PlayerLifecycleView, focusEffect) == 0x364 &&
     offsetof(PlayerLifecycleView, secondaryEffect) == 0x368 &&
     offsetof(PlayerLifecycleView, collisionQuery) == 0x36C) ? 1 : -1];
typedef char PlayerLifecycleCollisionQueryAt36C[
    (offsetof(PlayerLifecycleView, collisionQuery) == 0x36C) ? 1 : -1];
typedef char PlayerLifecycleTimerAt1B74[
    (offsetof(PlayerLifecycleView, stateTimer) == 0x1B74) ? 1 : -1];
typedef char PlayerLifecycleBoundsMinAt1C60[
    (offsetof(PlayerLifecycleView, collisionBoundsMin) == 0x1C60) ? 1 : -1];
typedef char PlayerLifecycleBoundsMaxAt1C6C[
    (offsetof(PlayerLifecycleView, collisionBoundsMax) == 0x1C6C) ? 1 : -1];
typedef char PlayerLifecycleGrazeBoundsMinAt1C78[
    (offsetof(PlayerLifecycleView, grazeBoundsMin) == 0x1C78) ? 1 : -1];
typedef char PlayerLifecycleGrazeBoundsMaxAt1C84[
    (offsetof(PlayerLifecycleView, grazeBoundsMax) == 0x1C84) ? 1 : -1];
typedef char PlayerLifecycleGrazeHalfSizeAt1CB4[
    (offsetof(PlayerLifecycleView, grazeHalfSize) == 0x1CB4) ? 1 : -1];
typedef char PlayerLifecycleFlagsAt1B80[(offsetof(PlayerLifecycleView, flags) == 0x1B80) ? 1 : -1];
typedef char PlayerLifecyclePositionAt1B88[(offsetof(PlayerLifecycleView, position) == 0x1B88) ? 1 : -1];
typedef char PlayerLifecycleMovementAt1CCC[
    (offsetof(PlayerLifecycleView, movement) == 0x1CCC &&
     offsetof(PlayerLifecycleView, movement) +
         offsetof(PlayerMovementFields, velocity) == 0x1CCC &&
     offsetof(PlayerLifecycleView, movement) +
         offsetof(PlayerMovementFields, movementAngle) == 0x1CD8 &&
     offsetof(PlayerLifecycleView, movement) +
         offsetof(PlayerMovementFields, speedMultiplier0) == 0x1CDC &&
     offsetof(PlayerLifecycleView, movement) +
         offsetof(PlayerMovementFields, speedMultiplier1) == 0x1CE0 &&
     offsetof(PlayerLifecycleView, movement) +
         offsetof(PlayerMovementFields, speedMultiplier2) == 0x1CE4 &&
     offsetof(PlayerLifecycleView, movement) +
         offsetof(PlayerMovementFields, speedMultiplier3) == 0x1CE8) ? 1 : -1];
typedef char PlayerLifecycleOptionsAt1CEC[(offsetof(PlayerLifecycleView, optionStates) == 0x1CEC) ? 1 : -1];
typedef char PlayerLifecycleShotsAtC11C[(offsetof(PlayerLifecycleView, shots) == 0xC11C) ? 1 : -1];
typedef char PlayerLifecycleState3031CAt3031C[(offsetof(PlayerLifecycleView, transitionState) == 0x3031C) ? 1 : -1];
typedef char PlayerLifecycleNativeStateAndEffectWords[
    (offsetof(PlayerLifecycleView, transitionState) +
         offsetof(PlayerState3031CView, stateWord) == 0x3032C &&
     offsetof(PlayerLifecycleView, transitionState) +
         offsetof(PlayerState3031CView, transitionCounter) == 0x30334 &&
     offsetof(PlayerLifecycleView, stateEffect) == 0x303E0) ? 1 : -1];
typedef char PlayerLifecycleNativeChargeResourceAt30388[
    (offsetof(PlayerLifecycleView, scalar30384) == 0x30384 &&
     offsetof(PlayerLifecycleView, scalar30388) == 0x30388) ? 1 : -1];
typedef char PlayerLifecyclePrimaryShtAt30338[(offsetof(PlayerLifecycleView, primaryShtFile) == 0x30338) ? 1 : -1];
typedef char PlayerLifecycleTimer303C8At303C8[(offsetof(PlayerLifecycleView, timer303C8) == 0x303C8) ? 1 : -1];
typedef char PlayerLifecycleOwnerAt30410[(offsetof(PlayerLifecycleView, ownerState) == 0x30410) ? 1 : -1];
typedef char PlayerLifecycleTailStatesAt30454[(offsetof(PlayerLifecycleView, tailStates) == 0x30454) ? 1 : -1];

typedef char PlayerShotCollisionCountAt30354[
    (offsetof(PlayerLifecycleView, shotCollisionCount) == 0x30354) ? 1 : -1];
typedef char PlayerLifecycleMovementDirectionAt30358[
    (offsetof(PlayerLifecycleView, movementDirection) == 0x30358) ? 1 : -1];
typedef char PlayerLifecycleHorizontalSpeedAt3035C[
    (offsetof(PlayerLifecycleView, horizontalSpeed) == 0x3035C) ? 1 : -1];
typedef char PlayerLifecycleVerticalSpeedAt30360[
    (offsetof(PlayerLifecycleView, verticalSpeed) == 0x30360) ? 1 : -1];
