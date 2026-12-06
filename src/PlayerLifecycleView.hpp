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


typedef char PlayerSideStateSizeIs38[(sizeof(GameManagerSide) == 0x38) ? 1 : -1];
typedef char PlayerSideEffectAt0C[(offsetof(GameManagerSide, effectManager) == 0x0C) ? 1 : -1];
// Preserve every formerly separate Player-facing slot in the shared record.
typedef char PlayerSideNativeStorageOffsets[
    (offsetof(GameManagerSide, playerSubsystem) == 0x04 &&
     offsetof(GameManagerSide, unknown08) == 0x08 &&
     offsetof(GameManagerSide, attackTarget) == 0x10 &&
     offsetof(GameManagerSide, attackOwner) == 0x14 &&
     offsetof(GameManagerSide, frontSide) == 0x18 &&
     offsetof(GameManagerSide, unknown1C) == 0x1C &&
     offsetof(GameManagerSide, characterId) == 0x20 &&
     offsetof(GameManagerSide, previousCharacterId) == 0x24 &&
     offsetof(GameManagerSide, unknown28) == 0x28 &&
     offsetof(GameManagerSide, selectedParameter) == 0x2C &&
     offsetof(GameManagerSide, auxPathIndex) == 0x30 &&
     offsetof(GameManagerSide, flags) == 0x34) ? 1 : -1];

struct PlayerShtDescriptor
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

typedef char PlayerShtDescriptorSizeIs38[(sizeof(PlayerShtDescriptor) == 0x38) ? 1 : -1];
// Independently exact Type1 shot spawn uses these native SHT fields, the
// same 0x38-byte descriptor allocation populated by the SHT file loader.
typedef char PlayerShtNativeType1SpawnFields[
    (offsetof(PlayerShtDescriptor, positionOffsetX) == 0x04 &&
     offsetof(PlayerShtDescriptor, positionOffsetY) == 0x08 &&
     offsetof(PlayerShtDescriptor, sourceOptionIndex) == 0x20 &&
     sizeof(PlayerShtDescriptor) == 0x38) ? 1 : -1];
// Exact SHT spawn callback type 7 reads two float words from this native
// loader-owned 0x38-byte descriptor. Do not introduce a second descriptor.
typedef char PlayerShtNativeAngleAndSpeed[
    (offsetof(PlayerShtDescriptor, fireInterval) == 0x00 &&
     offsetof(PlayerShtDescriptor, angle) == 0x14 &&
     offsetof(PlayerShtDescriptor, speed) == 0x18 &&
     offsetof(PlayerShtDescriptor, spawnCallback) == 0x28) ? 1 : -1];

struct PlayerShtPowerLevel
{
    PlayerShtDescriptor *descriptors;
    int unknown04;
};

typedef char PlayerShtPowerLevelSizeIs8[(sizeof(PlayerShtPowerLevel) == 8) ? 1 : -1];

struct PlayerShtFile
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
    PlayerShtPowerLevel shotPowerLevels[1];
};

// Loader and both movement consumers share these four target-observed speeds.
typedef char PlayerShtMovementSpeedsAt14[
    (offsetof(PlayerShtFile, normalAxisSpeed) == 0x14 &&
     offsetof(PlayerShtFile, focusedAxisSpeed) == 0x18 &&
     offsetof(PlayerShtFile, normalDiagonalSpeed) == 0x1C &&
     offsetof(PlayerShtFile, focusedDiagonalSpeed) == 0x20) ? 1 : -1];

// The charge update reads the same SHT object published by the loader.
typedef char PlayerShtChargeFields[
    (offsetof(PlayerShtFile, chargeRate) == 0x24 &&
     offsetof(PlayerShtFile, shotDuration) == 0x28 &&
     sizeof(((PlayerShtFile *)0)->modePath0) == 0x40 &&
     sizeof(((PlayerShtFile *)0)->modePath1) == 0x40 &&
     sizeof(((PlayerShtFile *)0)->modePath2) == 0x40) ? 1 : -1];

typedef char PlayerShtModePath0At2C[(offsetof(PlayerShtFile, modePath0) == 0x2C) ? 1 : -1];
typedef char PlayerShtModePath1At6C[(offsetof(PlayerShtFile, modePath1) == 0x6C) ? 1 : -1];
typedef char PlayerShtModePath2AtAC[(offsetof(PlayerShtFile, modePath2) == 0xAC) ? 1 : -1];
typedef char PlayerShtLevelsAt42C[(offsetof(PlayerShtFile, shotPowerLevels) == 0x42C) ? 1 : -1];

struct PlayerPosition
{
    float x;
    float y;
    float z;

    PlayerPosition operator+(const PlayerPosition &other) const;
    PlayerPosition operator-(const PlayerPosition &other) const;
    PlayerPosition &operator+=(const PlayerPosition &other);
    PlayerPosition operator/(float scalar) const;
    operator float *();
};

typedef char PlayerPositionSizeIsC[(sizeof(PlayerPosition) == 0x0C) ? 1 : -1];
typedef PlayerPosition PlayerHalfSizeView;

struct PlayerColorBgra
{
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    unsigned char alpha;
};
typedef char PlayerColorBgraSizeIs4[(sizeof(PlayerColorBgra) == 4) ? 1 : -1];

// The original ANM loader, Enemy calc and Etama controller bind +0x30
// as height and +0x34 as width in the same native 0x44-byte resource.
// Player VM sprite pointers refer to that shared original allocation.
class AnmLoadedSprite;

struct PlayerHeaderState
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

    PlayerHeaderState();
    void Reset();
};
typedef char PlayerHeaderStateSizeIs9C[(sizeof(PlayerHeaderState) == 0x9C) ? 1 : -1];
// Original unclassified 0x41EE00 constructor calls exact ZunTimer::ZunTimer
// at Header +0x00, +0x5C and +0x68; VC7.1 naturally emits those calls.
typedef char PlayerHeaderNativeConstructedTimers[
    (offsetof(PlayerHeaderState, timer00) == 0x00 &&
     offsetof(PlayerHeaderState, timer5C) == 0x5C &&
     offsetof(PlayerHeaderState, timer68) == 0x68 &&
     offsetof(PlayerHeaderState, flags) == 0x74 &&
     offsetof(PlayerHeaderState, selfLink) == 0x78 &&
     sizeof(PlayerHeaderState) == 0x9C) ? 1 : -1];

typedef char PlayerHeaderNativeAnmAt98[(offsetof(PlayerHeaderState, anmFile) == 0x98) ? 1 : -1];

// Preserve the original Player-specific ctor/rotation method symbols but
// consume exactly the same 0x2A4-byte native VM storage that those methods
// and all original AnmManager interpreters address. No extra instance data.
struct PlayerAnmVm : AnmVm
{
    PlayerAnmVm();
    void SetZRotation(float angle);
    void SetBlendModeAdditive();
    void SetBlendModeNormal();
};
typedef char PlayerAnmVmSizeIs2A4[
    (sizeof(PlayerAnmVm) == sizeof(AnmVm) &&
     sizeof(PlayerAnmVm) == 0x2A4) ? 1 : -1];
typedef char PlayerAnmVmNativeMembers[
    (offsetof(PlayerAnmVm, color1Script) == 0x1F0 &&
     offsetof(PlayerAnmVm, type) == 0x1FC &&
     offsetof(PlayerAnmVm, pos) == 0x208 &&
     offsetof(PlayerAnmVm, loadedSprite) == 0x224 &&
     offsetof(PlayerAnmVm, pos2) == 0x288) ? 1 : -1];

struct Player;
struct Enemy;

// The native Player allocation owns a complete 0x20-byte POD tracking window.
// Do not add a constructed Float3 field here: that would change the original
// Player constructor. Float3 math is borrowed only at its call sites.
struct PlayerEnemyTracking
{
    float trackedX;
    float trackedY;
    float trackedZ;
    unsigned char unknown0C[0x0C];
    Enemy *homingTarget;
    unsigned int trailingWord;
};
typedef char PlayerEnemyTrackingNativeSizeIs20[
    (sizeof(PlayerEnemyTracking) == 0x20 &&
     offsetof(PlayerEnemyTracking, trackedX) == 0x00 &&
     offsetof(PlayerEnemyTracking, trackedY) == 0x04 &&
     offsetof(PlayerEnemyTracking, unknown0C) == 0x0C &&
     offsetof(PlayerEnemyTracking, homingTarget) == 0x18 &&
     offsetof(PlayerEnemyTracking, trailingWord) == 0x1C)
    ? 1 : -1];

struct PlayerCollisionQueryRecord
{
    PlayerPosition position00;
    PlayerPosition origin;
    PlayerPosition halfSize;
    float radius;
    float angle;
    int unknown2C;

    PlayerCollisionQueryRecord();
};
typedef char PlayerCollisionQueryRecordSizeIs30[
    (sizeof(PlayerCollisionQueryRecord) == 0x30) ? 1 : -1];

struct PlayerCollisionQueryState
{
    Player *ownerPlayer;
    PlayerCollisionQueryRecord records[128];
    int count;

    // Keep the default constructor implicit. With the record constructor
    // out-of-line, VC7.1 emits the observed 128-element array-helper call.
    // Retail bytes cannot distinguish this from an explicit empty constructor.
    PlayerCollisionQueryRecord *FindCollision(
        const PlayerPosition &center,
        const PlayerPosition &halfSize,
        float extraRadius);
    PlayerCollisionQueryRecord *FindCollisionAtPlayer();
    void AppendLaserRecord(
        const PlayerPosition *position,
        const PlayerPosition *size,
        const PlayerPosition *origin,
        float angle, int unknown);
    void AppendBoxRecord(
        const PlayerPosition *position,
        const PlayerPosition *size,
        int unknown);
    void AppendCircleRecord(
        const PlayerPosition *position,
        float radius,
        int unknown);
};
typedef char PlayerCollisionQueryStateSizeIs1808[
    (sizeof(PlayerCollisionQueryState) == 0x1808) ? 1 : -1];
typedef char PlayerCollisionQueryCountAt1804[
    (offsetof(PlayerCollisionQueryState, count) == 0x1804) ? 1 : -1];

// The original Player constructor calls the independently exact 12-byte
// ZunTimer::ZunTimer @0x403390 for every embedded +0x0C-byte timer.
// This alias names the genuine timer, not a second opaque ctor class.
typedef ZunTimer PlayerTimerCtorView;
typedef char PlayerTimerCtorSizeIsC[(sizeof(PlayerTimerCtorView) == 0x0C) ? 1 : -1];
typedef char PlayerTimerCtorNativeFields[
    (offsetof(PlayerTimerCtorView, previous) == 0x00 &&
     offsetof(PlayerTimerCtorView, subFrame) == 0x04 &&
     offsetof(PlayerTimerCtorView, current) == 0x08) ? 1 : -1];

struct PlayerVector3
{
    float x;
    float y;
    float z;
    PlayerVector3();
};
typedef char PlayerConstructedVector3SizeIsC[(sizeof(PlayerVector3) == 0x0C) ? 1 : -1];

struct Player;
typedef int (__fastcall *PlayerOptionUpdateCallback)(
    Player *player, void *option);

// The option's +0x000..+0x2A3 region has the same physical VM extent as
// the independently exact original AnmVm constructor and script interpreter.
// Its 0x2F4-byte enclosing option ctor retains its own original method ABI;
// the original C++ class composition is not asserted beyond this storage.
struct PlayerOption
{
    AnmVm vm;
    Float3 position;
    unsigned char unknown2B0[0x2E0 - 0x2B0];
    ZunTimer timer;
    PlayerOptionUpdateCallback updateCallback;
    unsigned char unknown2F0[4];

    PlayerOption();
};
typedef char PlayerOptionStateCtorSizeIs2F4[(sizeof(PlayerOption) == 0x2F4) ? 1 : -1];
typedef char PlayerOptionNativeAnmVmAt00[
    (sizeof(AnmVm) == 0x2A4 &&
     offsetof(PlayerOption, vm) == 0x00 &&
     offsetof(PlayerOption, vm) +
         offsetof(AnmVm, pos) == 0x208 &&
     offsetof(PlayerOption, vm) +
         offsetof(AnmVm, loadedSprite) == 0x224 &&
     offsetof(PlayerOption, vm) +
         offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];
typedef char PlayerOptionStatePositionAt2A4[
    (offsetof(PlayerOption, position) == 0x2A4) ? 1 : -1];
typedef char PlayerOptionStateTimerAt2E0[
    (offsetof(PlayerOption, timer) == 0x2E0) ? 1 : -1];
typedef char PlayerOptionStateUpdateAt2EC[
    (offsetof(PlayerOption, updateCallback) == 0x2EC) ? 1 : -1];

struct PlayerShot;
typedef int (__fastcall *PlayerShotUpdateCallback)(
    Player *player, PlayerShot *shot);
typedef int (__fastcall *PlayerShotDrawCallback)(
    Player *player, PlayerShot *shot);

struct PlayerShot
{
    PlayerAnmVm vm;
    PlayerPosition position;
    // Original shot ctor at 0x41F030 passes this +0x2B0 allocation to
    // __ehvec_ctor with 0x20 entries of 0x0C bytes, followed by +0x430
    // collision half-size and the independently observed +0x43C velocity.
    PlayerVector3 trailVectors[32];
    PlayerPosition hitbox;
    PlayerPosition velocity;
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
    PlayerShtDescriptor *descriptor;

    PlayerShot();
};
typedef char PlayerShotCtorSizeIs484[(sizeof(PlayerShot) == 0x484) ? 1 : -1];
typedef char PlayerShotPositionAt2A4[(offsetof(PlayerShot, position) == 0x2A4) ? 1 : -1];
typedef char PlayerShotNativeConstructedVectors[
    (offsetof(PlayerShot, trailVectors) == 0x2B0 &&
     sizeof(((PlayerShot *)0)->trailVectors) == 0x180 &&
     sizeof(((PlayerShot *)0)->trailVectors[0]) == 0x0C &&
     offsetof(PlayerShot, hitbox) == 0x430) ? 1 : -1];
typedef char PlayerShotVelocityAt43C[(offsetof(PlayerShot, velocity) == 0x43C) ? 1 : -1];
typedef char PlayerShotTimerAt454[(offsetof(PlayerShot, timer) == 0x454) ? 1 : -1];
typedef char PlayerShotStateAt462[(offsetof(PlayerShot, state) == 0x462) ? 1 : -1];
typedef char PlayerShotTypeAt464[(offsetof(PlayerShot, shotType) == 0x464) ? 1 : -1];
// Original-exact shot callbacks and SHT descriptors share these short
// fields in the native 0x484-byte PlayerShotCtor allocation.
typedef char PlayerShtNativeShotInitFullFields[
    (offsetof(PlayerShtDescriptor, hitboxX) == 0x0C &&
     offsetof(PlayerShtDescriptor, hitboxY) == 0x10 &&
     offsetof(PlayerShtDescriptor, damage) == 0x1C &&
     offsetof(PlayerShtDescriptor, shotType) == 0x22 &&
     offsetof(PlayerShtDescriptor, animationIndex) == 0x24 &&
     offsetof(PlayerShtDescriptor, soundIndex) == 0x26) ? 1 : -1];
typedef char PlayerShotNativeInitializationFields[
    (offsetof(PlayerShot, damage) == 0x460 &&
     offsetof(PlayerShot, mode) == 0x470 &&
     offsetof(PlayerShot, flag) == 0x472 &&
     offsetof(PlayerShot, unknown473) == 0x473 &&
     offsetof(PlayerShot, timer) == 0x454) ? 1 : -1];

typedef char PlayerShotNativeSourceAndField[
    (offsetof(PlayerShot, sourceOption) == 0x468 &&
     offsetof(PlayerShot, trailSegmentCount) == 0x46A &&
     offsetof(PlayerShot, animationIndex) == 0x46C) ? 1 : -1];
typedef char PlayerShotTintAt46E[(offsetof(PlayerShot, tintFlag) == 0x46E) ? 1 : -1];
typedef char PlayerShotUpdateCallbackAt474[
    (offsetof(PlayerShot, updateCallback) == 0x474) ? 1 : -1];
typedef char PlayerShotDrawCallbackAt478[
    (offsetof(PlayerShot, drawCallback) == 0x478 &&
     offsetof(PlayerShot, collisionCallback) == 0x47C &&
     offsetof(PlayerShot, descriptor) == 0x480) ? 1 : -1];

// Original Player+0x3031C group: the reset word and transition countdown
// share this actual 0x1C-byte state allocation with other Player owners.
struct PlayerTransitionState
{
    // Original ctor at 0x41EE20 calls the 12-byte ZunTimer constructor
    // on this first word; exact shot spawn publishes a pointer at +0x0C.
    ZunTimer timer00;
    PlayerShot *shot;
    int stateWord;
    unsigned char unknown14[4];
    int transitionCounter;
    PlayerTransitionState();
};
typedef char PlayerState3031CSizeIs1C[(sizeof(PlayerTransitionState) == 0x1C) ? 1 : -1];
typedef char PlayerNativeTransitionStateWords[
    (offsetof(PlayerTransitionState, timer00) == 0x00 &&
     sizeof(((PlayerTransitionState *)0)->timer00) == 0x0C &&
     offsetof(PlayerTransitionState, shot) == 0x0C &&
     offsetof(PlayerTransitionState, stateWord) == 0x10 &&
     offsetof(PlayerTransitionState, transitionCounter) == 0x18) ? 1 : -1];

struct PlayerOwnerState;
typedef int (__fastcall *PlayerOwnerRewardCallback)(
    PlayerOwnerState *state, PlayerPosition *position);

struct PlayerOwnerState
{
    union { void *owner; Player *playerOwner; };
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

    PlayerOwnerState();
    void PrepareReset();
    void Reset();
    void ApplyReward(PlayerPosition *position,
                    int value0, int value1, int value2, int value3);
    void ApplyRewardWithStateAdvance(PlayerPosition *position,
                    int value0, int value1, int value2, int value3);
};
typedef char PlayerOwnerStateSizeIs44[(sizeof(PlayerOwnerState) == 0x44) ? 1 : -1];
typedef char PlayerOwnerStateNativeFullMembers[
    (offsetof(PlayerOwnerState, owner) == 0x00 &&
     offsetof(PlayerOwnerState, state) == 0x04 &&
     offsetof(PlayerOwnerState, maxState) == 0x08 &&
     offsetof(PlayerOwnerState, value0C) == 0x0C &&
     offsetof(PlayerOwnerState, maxValue) == 0x10 &&
     offsetof(PlayerOwnerState, timer14) == 0x14 &&
     offsetof(PlayerOwnerState, timer20) == 0x20 &&
     offsetof(PlayerOwnerState, rewardMeter) == 0x2C &&
     offsetof(PlayerOwnerState, spawnCounter) == 0x30 &&
     offsetof(PlayerOwnerState, value34) == 0x34 &&
     offsetof(PlayerOwnerState, state38) == 0x38 &&
     offsetof(PlayerOwnerState, activeFrameCounter) == 0x3C &&
     offsetof(PlayerOwnerState, callback) == 0x40) ? 1 : -1];

struct PlayerTailState
{
    int type;
    PlayerPosition position;
    PlayerPosition velocity;
    int active;
    PlayerAnmVm vm;

    PlayerTailState();
};
typedef char PlayerTailStateCtorSizeIs2C4[(sizeof(PlayerTailState) == 0x2C4) ? 1 : -1];
typedef char PlayerTailStateTypeAt00[
    (offsetof(PlayerTailState, type) == 0x00) ? 1 : -1];
typedef char PlayerTailStatePositionAt04[
    (offsetof(PlayerTailState, position) == 0x04) ? 1 : -1];
typedef char PlayerTailStateVelocityAt10[
    (offsetof(PlayerTailState, velocity) == 0x10) ? 1 : -1];
typedef char PlayerTailStateActiveAt1C[
    (offsetof(PlayerTailState, active) == 0x1C) ? 1 : -1];
typedef char PlayerTailStateVmAt20[
    (offsetof(PlayerTailState, vm) == 0x20) ? 1 : -1];

// Original Player movement writes these 0x20 bytes between the item-box
// half size and four option records. AddedState and gameplay pattern code
// independently read the same angle/speed fields at +0x1CD8..+0x1CE8.
struct PlayerMovementFields
{
    PlayerPosition velocity;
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
struct PlayerFlagBits
{
    unsigned int focusState : 2;
    unsigned int chargeAttackActive : 1;
    unsigned int frontSideClearPending : 1;
    unsigned int unknown04_31 : 28;
};
typedef char PlayerFlagBits1B80SizeIs4[
    (sizeof(PlayerFlagBits) == sizeof(unsigned int)) ? 1 : -1];

struct Player
{
    int updateState;
    unsigned char playerType;
    unsigned char unknown0005[0x03];
    int sideIndex;
    GameManagerSide *sideState;
    GameManagerSide *opponentState;
    ChainElem *calcChain;
    ChainElem *drawChainHighPrio;
    ChainElem *drawChainLowPrio;
    int selector;
    PlayerHeaderState header;
    PlayerAnmVm mainVm;
    Effect *focusEffect;
    Effect *secondaryEffect;
    PlayerCollisionQueryState collisionQuery;
    PlayerTimerCtorView stateTimer;
    union
    {
        unsigned int flags;
        PlayerFlagBits flagBits;
    };
    unsigned int unknown1B84;
    PlayerPosition position;
    PlayerPosition previousPosition;
    PlayerVector3 positionHistory[16];
    PlayerPosition collisionBoundsMin;
    PlayerPosition collisionBoundsMax;
    PlayerPosition grazeBoundsMin;
    PlayerPosition grazeBoundsMax;
    PlayerPosition itemBoundsMin;
    PlayerPosition itemBoundsMax;
    PlayerHalfSizeView hurtboxHalfSize;
    PlayerHalfSizeView grazeHalfSize;
    PlayerHalfSizeView itemCollectionHalfSize;
    PlayerMovementFields movement;
    PlayerOption optionStates[4];
    // Native collision-region state within this Player allocation. The
    // separate CreateRegion receiver uses these same physical coordinates.
    PlayerCollisionRegionCreateRegionView collisionRegions[512];
    PlayerCollisionRegionCreateRegionView collisionRegionSentinel;
    PlayerCollisionRegionCreateRegionView *activeB100[514];
    PlayerCollisionRegionCreateRegionView *releasedB908[514];
    int collisionRegionActiveCount;
    int collisionRegionReleasedCount;
    unsigned char unknownC118[0xC11C - 0xC118];
    PlayerShot shots[128];
    PlayerTransitionState transitionState;
    PlayerShtFile *primaryShtFile;
    unsigned char unknown3033C[0x30354 - 0x3033C];
    unsigned char shotCollisionCount;
    unsigned char unknown30355[0x30358 - 0x30355];
    int movementDirection;
    float horizontalSpeed;
    float verticalSpeed;
    PlayerEnemyTracking tracking;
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
    PlayerOwnerState ownerState;
    PlayerTailState tailStates[4];
    PlayerPosition targetOverride;

    Player();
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
        PlayerPosition *position,
        PlayerPosition *collisionSize,
        Bullet *bullet);
    int CheckGrazeCollision(
        PlayerPosition *position,
        PlayerPosition *collisionSize,
        Bullet *bullet);
    int CalcItemBoxCollision(PlayerPosition *position, PlayerPosition *halfSize);
    int CalcCircleCollision(PlayerPosition *position, float radius);
    int CalcItemCollectionCollision(PlayerPosition *position, PlayerPosition *size);
    int CalcLaserHitbox(
        PlayerPosition *position,
        PlayerPosition *halfSize,
        PlayerPosition *origin,
        float angle,
        int expandForGraze);
    void __fastcall InitializeShot(PlayerShot *shot,
                                    PlayerShtDescriptor *entry);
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
    void SpawnRewardTailState(int type, PlayerPosition *position);
    void DrawTailStates();
    void DrawHitShots();

    static int __fastcall OnUpdate(Player *player);
    static int __fastcall AddedCallback(Player *player);
    static int __fastcall OnDrawHighPrio(Player *player);
    static int __fastcall OnDrawLowPrio(Player *player);
};

// All 512 recyclable 0x44-byte region records are native Player members.
// The same concrete record class serves CreateRegion, the Player collision
// boss, and exact AddedState initialization, without new constructors.
typedef char PlayerLifecycleNativeFullRegionPool[
    (offsetof(Player, collisionRegions) == 0x28BC &&
     sizeof(((Player *)0)->collisionRegions) == 512 * 0x44 &&
     offsetof(Player, collisionRegionSentinel) == 0xB0BC &&
     offsetof(Player, activeB100) == 0xB100 &&
     offsetof(Player, releasedB908) == 0xB908 &&
     sizeof(((Player *)0)->collisionRegions[0]) ==
         sizeof(PlayerCollisionRegionCreateRegionView)) ? 1 : -1];

typedef char PlayerLifecycleNativeRegionAllocation[
    (offsetof(Player, collisionRegionSentinel) ==
         offsetof(PlayerCollisionRegionCreateView, embeddedB0BC) &&
     offsetof(Player, activeB100) ==
         offsetof(PlayerCollisionRegionCreateView, activeB100) &&
     offsetof(Player, releasedB908) ==
         offsetof(PlayerCollisionRegionCreateView, releasedB908) &&
     offsetof(Player, collisionRegionActiveCount) ==
         offsetof(PlayerCollisionRegionCreateView, activeCountC110) &&
     offsetof(Player, collisionRegionReleasedCount) ==
         offsetof(PlayerCollisionRegionCreateView, releasedCountC114) &&
     sizeof(((Player *)0)->activeB100) ==
         sizeof(((PlayerCollisionRegionCreateView *)0)->activeB100) &&
     sizeof(((Player *)0)->releasedB908) ==
         sizeof(((PlayerCollisionRegionCreateView *)0)->releasedB908)) ? 1 : -1];

typedef char PlayerLifecycleSizeIs30F70[(sizeof(Player) == 0x30F70) ? 1 : -1];
typedef char PlayerLifecycleTypeAt04[
    (offsetof(Player, playerType) == 0x04) ? 1 : -1];
typedef char PlayerLifecycleSideIndexAt08[(offsetof(Player, sideIndex) == 0x08) ? 1 : -1];
typedef char PlayerLifecycleHeaderAt24[(offsetof(Player, header) == 0x24) ? 1 : -1];
typedef char PlayerLifecycleMainVmAtC0[(offsetof(Player, mainVm) == 0xC0) ? 1 : -1];
typedef char PlayerLifecycleFocusEffectAt364[
    (offsetof(Player, focusEffect) == 0x364 &&
     offsetof(Player, secondaryEffect) == 0x368 &&
     offsetof(Player, collisionQuery) == 0x36C) ? 1 : -1];
typedef char PlayerLifecycleCollisionQueryAt36C[
    (offsetof(Player, collisionQuery) == 0x36C) ? 1 : -1];
typedef char PlayerLifecycleTimerAt1B74[
    (offsetof(Player, stateTimer) == 0x1B74) ? 1 : -1];
typedef char PlayerLifecycleBoundsMinAt1C60[
    (offsetof(Player, collisionBoundsMin) == 0x1C60) ? 1 : -1];
typedef char PlayerLifecycleBoundsMaxAt1C6C[
    (offsetof(Player, collisionBoundsMax) == 0x1C6C) ? 1 : -1];
typedef char PlayerLifecycleGrazeBoundsMinAt1C78[
    (offsetof(Player, grazeBoundsMin) == 0x1C78) ? 1 : -1];
typedef char PlayerLifecycleGrazeBoundsMaxAt1C84[
    (offsetof(Player, grazeBoundsMax) == 0x1C84) ? 1 : -1];
typedef char PlayerLifecycleGrazeHalfSizeAt1CB4[
    (offsetof(Player, grazeHalfSize) == 0x1CB4) ? 1 : -1];
typedef char PlayerLifecycleFlagsAt1B80[(offsetof(Player, flags) == 0x1B80) ? 1 : -1];
typedef char PlayerLifecyclePositionAt1B88[(offsetof(Player, position) == 0x1B88) ? 1 : -1];
typedef char PlayerLifecycleMovementAt1CCC[
    (offsetof(Player, movement) == 0x1CCC &&
     offsetof(Player, movement) +
         offsetof(PlayerMovementFields, velocity) == 0x1CCC &&
     offsetof(Player, movement) +
         offsetof(PlayerMovementFields, movementAngle) == 0x1CD8 &&
     offsetof(Player, movement) +
         offsetof(PlayerMovementFields, speedMultiplier0) == 0x1CDC &&
     offsetof(Player, movement) +
         offsetof(PlayerMovementFields, speedMultiplier1) == 0x1CE0 &&
     offsetof(Player, movement) +
         offsetof(PlayerMovementFields, speedMultiplier2) == 0x1CE4 &&
     offsetof(Player, movement) +
         offsetof(PlayerMovementFields, speedMultiplier3) == 0x1CE8) ? 1 : -1];
typedef char PlayerLifecycleOptionsAt1CEC[(offsetof(Player, optionStates) == 0x1CEC) ? 1 : -1];
typedef char PlayerLifecycleShotsAtC11C[(offsetof(Player, shots) == 0xC11C) ? 1 : -1];
typedef char PlayerLifecycleState3031CAt3031C[(offsetof(Player, transitionState) == 0x3031C) ? 1 : -1];
typedef char PlayerLifecycleNativeStateAndEffectWords[
    (offsetof(Player, transitionState) +
         offsetof(PlayerTransitionState, stateWord) == 0x3032C &&
     offsetof(Player, transitionState) +
         offsetof(PlayerTransitionState, transitionCounter) == 0x30334 &&
     offsetof(Player, stateEffect) == 0x303E0) ? 1 : -1];
typedef char PlayerLifecycleNativeChargeResourceAt30388[
    (offsetof(Player, scalar30384) == 0x30384 &&
     offsetof(Player, scalar30388) == 0x30388) ? 1 : -1];
typedef char PlayerLifecyclePrimaryShtAt30338[(offsetof(Player, primaryShtFile) == 0x30338) ? 1 : -1];
typedef char PlayerLifecycleTimer303C8At303C8[(offsetof(Player, timer303C8) == 0x303C8) ? 1 : -1];
typedef char PlayerLifecycleOwnerAt30410[(offsetof(Player, ownerState) == 0x30410) ? 1 : -1];
typedef char PlayerLifecycleTailStatesAt30454[(offsetof(Player, tailStates) == 0x30454) ? 1 : -1];

typedef char PlayerShotCollisionCountAt30354[
    (offsetof(Player, shotCollisionCount) == 0x30354) ? 1 : -1];
typedef char PlayerLifecycleMovementDirectionAt30358[
    (offsetof(Player, movementDirection) == 0x30358) ? 1 : -1];
typedef char PlayerLifecycleHorizontalSpeedAt3035C[
    (offsetof(Player, horizontalSpeed) == 0x3035C) ? 1 : -1];
typedef char PlayerLifecycleVerticalSpeedAt30360[
    (offsetof(Player, verticalSpeed) == 0x30360) ? 1 : -1];
