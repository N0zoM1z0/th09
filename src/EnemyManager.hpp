#pragma once

#include "EffectManager.hpp"
#include "BulletManager.hpp"
#include "EclOpcodes.hpp"
#include "EnemyEclRawFileView.hpp"
#include "EclEnemyPrimaryFlags.hpp"
#include "EnemyAttachedEffectStateView.hpp"
#include "PlayerEnemyTrackingStateView.hpp"
#include "ZunTimer.hpp"
#include "GameManagerSideState.hpp"

#include <stddef.h>

// Target-facing views for the TH09 enemy/ECL owner.  Names stop at behavior
// observed in th09.exe; opaque ranges deliberately do not import TH08 layout.

struct EnemyFloat3
{
    float x;
    float y;
    float z;
};
// Native 8-byte XY window shared by movement limits and hitbox dimensions.
struct EnemyFloat2
{
    float x;
    float y;
};
// Original 0x1C trail sample and the ANM texture-strip vertex are exactly
// sized; Enemy calc, ECL opcode 157 and draw all share their allocation.
struct EnemyTrailSample
{
    Float3 position00;
    Float3 velocity;
    float angle;
};
struct EnemyTrailVertex
{
    Float3 position00;
    float rhw;
    unsigned long diffuse;
    float u;
    float v;
};
typedef char EnemyTrailSampleSizeIs1C[(sizeof(EnemyTrailSample) == 0x1C) ? 1 : -1];
typedef char EnemyTrailVertexSizeIs1C[(sizeof(EnemyTrailVertex) == 0x1C) ? 1 : -1];
typedef char EnemyFloat3SizeIs0C[(sizeof(EnemyFloat3) == 0x0C) ? 1 : -1];
typedef char EnemyFloat2SizeIs08[(sizeof(EnemyFloat2) == 0x08) ? 1 : -1];

struct EnemyRewardAttackStateView
{
    unsigned char unknown00[0x38];
    int rewardLevel;
    unsigned char unknown3C[0x08];
};
typedef char EnemyRewardAttackStateSizeIs44[
    (sizeof(EnemyRewardAttackStateView) == 0x44) ? 1 : -1];

struct EnemyRewardPlayerView
{
    unsigned char unknown00000[0xA0];
    // PlayerAddedState initializes both words; the exact ECL operand
    // resolvers read the opposing Player's two native initial-state slots.
    int initialState[2];
    unsigned char unknown000A8[0x364 - 0xA8];
    Effect *focusEffect;
    unsigned char unknown00368[0x1B88 - 0x368];
    Float3 position;
    unsigned char unknown1B94[0x30364 - 0x1B94];
    PlayerEnemyTrackingStateView tracking;
    unsigned char unknown30380[0x30388 - 0x30380];
    float accumulatedDefeatValue;
    unsigned char unknown3038C[0x303C8 - 0x3038C];
    ZunTimer stateTimer;
    unsigned char unknown303D4[0x303F4 - 0x303D4];
    int tableValue303F4;
    unsigned char unknown303F8[0x30410 - 0x303F8];
    EnemyRewardAttackStateView rewardAttack;
};
typedef char EnemyRewardPlayerNativeInitialStateAtA0[
    (offsetof(EnemyRewardPlayerView, initialState) == 0xA0 &&
     sizeof(((EnemyRewardPlayerView *)0)->initialState) == 8) ? 1 : -1];
typedef char EnemyRewardPlayerFocusAt364[
    (offsetof(EnemyRewardPlayerView, focusEffect) == 0x364) ? 1 : -1];
typedef char EnemyRewardPlayerHomingAt3037C[
    (offsetof(EnemyRewardPlayerView, tracking) +
         offsetof(PlayerEnemyTrackingStateView, homingTarget) == 0x3037C) ? 1 : -1];
typedef char EnemyRewardPlayerStateTimerAt303C8[
    (offsetof(EnemyRewardPlayerView, stateTimer) == 0x303C8) ? 1 : -1];
typedef char EnemyRewardPlayerPositionAt1B88[
    (offsetof(EnemyRewardPlayerView, position) == 0x1B88) ? 1 : -1];
typedef char EnemyRewardPlayerSideTableAt303F4[
    (offsetof(EnemyRewardPlayerView, tableValue303F4) == 0x303F4) ? 1 : -1];
typedef char EnemyRewardPlayerAttackAt30410[
    (offsetof(EnemyRewardPlayerView, rewardAttack) == 0x30410) ? 1 : -1];
typedef char EnemyRewardPlayerLevelAt30448[
    (offsetof(EnemyRewardPlayerView, rewardAttack) +
         offsetof(EnemyRewardAttackStateView, rewardLevel) ==
     0x30448) ? 1 : -1];

class ChainElem;
class AnmLoaded;
class EtamaController;
struct Laser;
class Background;
struct CardAttack;
struct EnemyManager;
struct Enemy;
struct Player;

// Enemy, ECL and GameManager all address the same native 0x38-byte side.
// Keep one storage authority and expose the Enemy reward-player projection
// as a separately named pointer rather than a conflicting +0x04 field type.
typedef char EnemySideNativeFlagBitAt34[
    (offsetof(GameManagerSide, flags) == 0x34 &&
     offsetof(GameManagerSide, flagBits) == 0x34) ? 1 : -1];
typedef char EnemySideStatePlayerViewsAt04[
    (offsetof(GameManagerSide, playerLifecycle) == 0x04 &&
     offsetof(GameManagerSide, playerLifecycle) == 0x04 &&
     offsetof(GameManagerSide, rewardPlayer) == 0x04) ? 1 : -1];
typedef char EnemySideStateSizeIs38[
    (sizeof(GameManagerSide) == 0x38) ? 1 : -1];
typedef char EnemySideStateEtamaAt08[
    (offsetof(GameManagerSide, etama) == 0x08) ? 1 : -1];
typedef char EnemySideStateBackgroundAt00[
    (offsetof(GameManagerSide, background) == 0x00) ? 1 : -1];
typedef char EnemySideStateOwnerAt14[
    (offsetof(GameManagerSide, cardAttack) == 0x14) ? 1 : -1];
typedef char EnemySideStateFlagsAt34[
    (offsetof(GameManagerSide, flags) == 0x34) ? 1 : -1];
typedef char EnemySideStateCharacterAt20[
    (offsetof(GameManagerSide, characterId) == 0x20) ? 1 : -1];

struct EclTimelineState
{
    // These words are shared by exact ECL operand resolvers and the
    // 0x20-byte RunEcl subroutine variable publication at +0x168.
    unsigned char storage[0x100];
    // The actual timeline subobject constructor at 0x40FCA0 invokes the
    // VC7.1 8-element / 0x0C-stride vector constructor here.
    Float3 constructedPositions[8];
    int sharedInts[4];
    float sharedFloats[4];

    EclTimelineState();
};
typedef char EnemyEclTimelineNativeVectorArrayAt100[
    (offsetof(EclTimelineState, constructedPositions) == 0x100 &&
     sizeof(((EclTimelineState *)0)->constructedPositions) == 8 * 0x0C &&
     sizeof(((EclTimelineState *)0)->constructedPositions[0]) == 0x0C)
    ? 1 : -1];
typedef char EnemyEclTimelineNativeSharedStorage[
    (offsetof(EclTimelineState, sharedInts) == 0x160 &&
     offsetof(EclTimelineState, sharedFloats) == 0x170) ? 1 : -1];
typedef char EnemyEclTimelineStateViewSizeIs180[
    (sizeof(EclTimelineState) == 0x180) ? 1 : -1];

struct EclContext;

struct EclManager
{
    EnemyEclRawFile *rawFile;
    EclInstruction **subroutineTable;
    EclTimelineState timelineState;

    EclManager();
    int Load(char *path);
    int GetSubroutineCount();
    void *GetSubroutine(int index);
    int RunEcl(Enemy *enemy);
    int InitializeSubroutine(EclContext *context, short subroutineId);
    void ReleaseRawFile();
};
typedef char EnemyEclManagerNativeInstructionTableAt04[
    (offsetof(EclManager, subroutineTable) == 0x04 &&
     sizeof(((EclManager *)0)->subroutineTable) == 4) ? 1 : -1];
typedef char EnemyEclManagerViewSizeIs188[
    (sizeof(EclManager) == 0x188) ? 1 : -1];
typedef char EnemyEclManagerNativeSharedAt168[
    (offsetof(EclManager, timelineState) +
         offsetof(EclTimelineState, sharedInts) == 0x168 &&
     offsetof(EclManager, timelineState) +
         offsetof(EclTimelineState, sharedFloats) == 0x178) ? 1 : -1];
typedef char EnemyEclManagerTimelineAt08[
    (offsetof(EclManager, timelineState) == 0x08) ? 1 : -1];

struct EnemyScheduleRuntime
{
    ZunTimer timer00;
    ZunTimer timer0C;

    EnemyScheduleRuntime();
    int Run();
};
typedef char EnemyScheduleRuntimeViewSizeIs18[
    (sizeof(EnemyScheduleRuntime) == 0x18) ? 1 : -1];
typedef char EnemyScheduleRuntimeTimer0C[
    (offsetof(EnemyScheduleRuntime, timer0C) == 0x0C) ? 1 : -1];

// Same 0x214 native descriptor storage as the already exact 0x40D500
// constructor. The subclass supplies the Enemy array with its own C++
// construction interface while preserving ordinary BulletSpawnDescriptor use.
struct EnemyBulletDescriptor : BulletSpawnDescriptor
{
    EnemyBulletDescriptor();
};
typedef char EnemyBulletDescriptorSizeIs214[
    (sizeof(EnemyBulletDescriptor) == 0x214) ? 1 : -1];

struct Enemy
{
    void AppendPlayerCollisionBox(const Float3 *position, const Float3 *size);
    EnemyManager *manager;
    // The original Enemy/ECL activation pointer lives inside the common
    // Enemy allocation, not in a separate late-opcode-only byte view.
    // Linked draw-group heads in the native manager point directly into the
    // same 129-element Enemy pool; +0x04 is its next-link field.
    union { unsigned char unknown0004[4]; Enemy *nextInDrawGroup; };
    AnmVm primaryAnmVm;
    AnmVm secondaryVms[2];
    EclContext mainContext;
    EclContext mainCallStack[TH09_ECL_MAIN_CALL_STACK_CAPACITY];
    EclContext *activeContext;
    EclContext *activeCallStack;
    // The genuine per-Enemy operand banks are read and written by four
    // exact ECL resolvers at +0x2CE8 and +0x2D08.
    int intVariables[8];
    float floatVariables[8];
    short mainCallDepth;
    short activeCallDepth;
    unsigned char unknown2D2C[0x2D2E - 0x2D2C];
    short deathCallbackSubId;
    short subroutineSlots[32];
    short pendingSubroutineId;
    unsigned char unknown2D72[0x02];
    EnemyFloat3 position;
    EnemyFloat3 positionOffset;
    EnemyFloat3 velocity;
    EnemyFloat3 alternateVelocity;
    EnemyFloat3 previousPosition;
    union
    {
        float displacementFloats[3];
        EnemyFloat3 displacement;
    };
    // Player damage and trail collision both consume the primary hitbox as
    // a full XYZ vector; its third component occupies the former +0x2DC4 gap.
    EnemyFloat3 hitboxDimensions;
    EnemyFloat2 secondaryHitboxDimensions;
    unsigned char unknown2DD0[0x2DD4 - 0x2DD0];
    EnemyFloat3 worldPosition;
    float movementAngle;
    float angularVelocity;
    float orbitAngle;
    float orbitAngularVelocity;
    unsigned char unknown2DF0[0x2DF4 - 0x2DF0];
    float speed;
    float acceleration;
    float orbitRadius;
    float radialVelocity;
    EnemyFloat3 shootOffset;
    union
    {
        float movementDeltaFloats[3];
        EnemyFloat3 movementDelta;
    };
    EnemyFloat3 movementOrigin;
    ZunTimer movementTimer;
    int movementDuration;
    float bulletRankSpeedLow;
    float bulletRankSpeedHigh;
    short bulletRankCount1Low;
    short bulletRankCount1High;
    short bulletRankCount2Low;
    short bulletRankCount2High;
    int life;
    int maxLife;
    int phaseStartingLife;
    int score;
    int sequenceIndex;
    int primaryDamageAccumulator;
    int secondaryDamageAccumulator;
    ZunTimer bossTimer;
    unsigned int displayColor;
    // Original 0x214-byte bullet and laser descriptors are contiguous with
    // the 44-byte pending instruction, interval and timer region.
    EnemyBulletDescriptor bulletDescriptor;
    unsigned char pendingShotInstruction[0x2C];
    int shootIntervalFrames;
    ZunTimer shootIntervalTimer;
    EnemyBulletDescriptor laserDescriptor;
    Laser *laserSlots[32];
    int selectedLaserSlot;
    // ECL reads the signed item-drop code; reward processing writes the
    // same 32-bit field through the original unsigned token API.
    union {
        unsigned int defeatTokenType;
        int itemDropType;
    };
    int itemDropCount;
    int itemDropExtraCount;
    signed char deathEffectVariant0;
    unsigned char deathEffectVariant1;
    unsigned char deathEffectVariant2;
    unsigned char bossSlot;
    unsigned char damageFlashTimer;
    unsigned char unknown336D[0x3370 - 0x336D];
    // The native Enemy constructor invokes a third timer ctor at +0x3370.
    ZunTimer frameTimer;
    union
    {
        unsigned int primaryFlags;
        Th09EclEnemyPrimaryFlagBits primaryFlagBits;
    };
    union {
        unsigned int secondaryFlags;
        Th09EclEnemySecondaryFlagBits secondaryFlagBits;
    };
    unsigned char unknown3384[0x3386 - 0x3384];
    signed char anmDirection;
    unsigned char drawGroup;
    unsigned char difficultyOverride;
    unsigned char unknown3389[0x338A - 0x3389];
    // ECL movement installs these five script slots; the exact post-ECL
    // animation selector interprets the same words as idle/left/right.
    short idleInitialAnm;
    short idleFromLeftAnm;
    short idleFromRightAnm;
    short moveLeftAnm;
    short moveRightAnm;
    short specialAnmScript;
    unsigned char unknown3396[0x3398 - 0x3396];
    EnemyFloat2 movementLowerBounds;
    EnemyFloat2 movementUpperBounds;
    float minimumPlayerDistanceSquared;
    int lastDamage;
    int lifeCallbackThresholds[4];
    int lifeCallbackSubIds[4];
    int timerCallbackThreshold;
    int timerCallbackSubId;
    void *childEclBlocks[4];
    EnemyTrailSample trailSamples[96];
    // Full 194-entry native vertex allocation ends exactly at +0x53A0.
    EnemyTrailVertex trailVertices[194];
    unsigned char trailFlags;
    unsigned char unknown53A1;
    short trailHistoryLength;
    short trailCollisionLength;
    short trailSampleStride;
    ZunTimer damageReductionTimer;
    EnemyAttachedEffectState attachedEffectState;
    unsigned char unknown541C[4];
    int phaseEndSeconds;
    ZunTimer specialAttackTimer;

    Enemy();
    float ResolveFloat(float rawValue);
    void IntegrateMotion();
    void HandleDeathRewards(int hitKind);
    void ResetBulletRankInfluence();
    void ClampPositionToMovementBounds();
    void CleanupAfterDeactivation();
};
typedef char EnemyViewSizeIs5430[(sizeof(Enemy) == 0x5430) ? 1 : -1];
typedef char EnemyViewNativeDrawLinkAt004[
    (offsetof(Enemy, nextInDrawGroup) == 0x04) ? 1 : -1];
typedef char EnemyViewPrimaryAnmVmAt008[
    (offsetof(Enemy, primaryAnmVm) == 0x0008 &&
     sizeof(((Enemy *)0)->primaryAnmVm) == 0x2A4) ? 1 : -1];
typedef char EnemyViewSecondaryAnmVmsAt2AC[
    (offsetof(Enemy, secondaryVms) == 0x2AC &&
     sizeof(((Enemy *)0)->secondaryVms) == 0x548) ? 1 : -1];
typedef char EnemyViewMainContextAndStackAt07F4[
    (offsetof(Enemy, mainContext) == 0x07F4 &&
     offsetof(Enemy, mainCallStack) == 0x0A20 &&
     offsetof(Enemy, activeContext) == 0x2CE0 &&
     sizeof(((Enemy *)0)->mainCallStack) == 0x22C0) ? 1 : -1];
typedef char EnemyViewActiveContextAt2CE0[
    (offsetof(Enemy, activeContext) == 0x2CE0) ? 1 : -1];
typedef char EnemyViewNativeOperandBanks[
    (offsetof(Enemy, activeCallStack) == 0x2CE4 &&
     offsetof(Enemy, intVariables) == 0x2CE8 &&
     offsetof(Enemy, floatVariables) == 0x2D08 &&
     sizeof(((Enemy *)0)->intVariables) == 0x20 &&
     sizeof(((Enemy *)0)->floatVariables) == 0x20) ? 1 : -1];
typedef char EnemyViewNativeEclCallDepthAndSubroutines[
    (offsetof(Enemy, mainCallDepth) == 0x2D28 &&
     offsetof(Enemy, activeCallDepth) == 0x2D2A &&
     offsetof(Enemy, deathCallbackSubId) == 0x2D2E &&
     offsetof(Enemy, subroutineSlots) == 0x2D30 &&
     sizeof(((Enemy *)0)->subroutineSlots) == 0x40 &&
     offsetof(Enemy, pendingSubroutineId) == 0x2D70) ? 1 : -1];
typedef char EnemyViewPendingSubroutineAt2D70[
    (offsetof(Enemy, pendingSubroutineId) == 0x2D70) ? 1 : -1];
// ECL rank, life and reward fields have independently observable 0x10,
// 0x18 and 0x08 byte extents; the timer's unknown first two dwords remain
// separate from the exact resolver's +0x2E6C current-frame member.
typedef char EnemyViewNativeEclLifeRankAndDrops[
    (offsetof(Enemy, bulletRankSpeedLow) == 0x2E38 &&
     offsetof(Enemy, bulletRankCount1Low) == 0x2E40 &&
     offsetof(Enemy, bulletRankCount2High) == 0x2E46 &&
     offsetof(Enemy, maxLife) == 0x2E4C &&
     offsetof(Enemy, phaseStartingLife) == 0x2E50 &&
     offsetof(Enemy, primaryDamageAccumulator) == 0x2E5C &&
     offsetof(Enemy, secondaryDamageAccumulator) == 0x2E60 &&
     offsetof(Enemy, itemDropCount) == 0x3360 &&
     offsetof(Enemy, itemDropExtraCount) == 0x3364) ? 1 : -1];
// The original exact ECL operand @0x2741 reads the current dword of the
// same target-observed 0x0C ZunTimer updated by the ECL/Enemy boss.
typedef char EnemyViewNativeBossTimerAt2E64[
    (offsetof(Enemy, bossTimer) == 0x2E64 &&
     offsetof(Enemy, bossTimer) + offsetof(ZunTimer, current) == 0x2E6C &&
     sizeof(((Enemy *)0)->bossTimer) == 0x0C) ? 1 : -1];
typedef char EnemyViewLifeAt2E48[
    (offsetof(Enemy, life) == 0x2E48) ? 1 : -1];
typedef char EnemyViewPositionAt2D74[
    (offsetof(Enemy, position) == 0x2D74) ? 1 : -1];
typedef char EnemyViewWorldPositionAt2DD4[
    (offsetof(Enemy, worldPosition) == 0x2DD4) ? 1 : -1];
// Exact 188-byte IntegrateMotion leaf and the ECL operand resolvers share
// this entire physical velocity/history/delta region. The three float
// operands remain an alias of the displacement vector at +0x2DB0.
typedef char EnemyViewNativePreviousMotionAt2D98[
    (offsetof(Enemy, alternateVelocity) == 0x2D98 &&
     offsetof(Enemy, previousPosition) == 0x2DA4 &&
     offsetof(Enemy, displacement) == 0x2DB0 &&
     offsetof(Enemy, displacementFloats) == 0x2DB0 &&
     sizeof(((Enemy *)0)->displacement) == 0x0C) ? 1 : -1];
typedef char EnemyViewNativeMovementOperands[
    (offsetof(Enemy, displacementFloats) == 0x2DB0 &&
     offsetof(Enemy, movementAngle) == 0x2DE0 &&
     offsetof(Enemy, speed) == 0x2DF4 &&
     offsetof(Enemy, movementDeltaFloats) == 0x2E10 &&
     offsetof(Enemy, movementOrigin) == 0x2E1C &&
     offsetof(Enemy, score) == 0x2E54 &&
     offsetof(Enemy, bossTimer) + offsetof(ZunTimer, current) == 0x2E6C) ? 1 : -1];
// Full movement/ANM opcode geometry now uses this same native Enemy allocation.
// The 0x0C movement timer is the native ZunTimer read by the post-ECL
// movement tick and assigned by all ECL movement opcode families.
typedef char EnemyViewMovementTimerIsNativeZunTimer[
    (offsetof(Enemy, movementTimer) == 0x2E28 &&
     sizeof(((Enemy *)0)->movementTimer) == sizeof(ZunTimer) &&
     offsetof(Enemy, movementDuration) == 0x2E34) ? 1 : -1];
typedef char EnemyViewMovementGeometryAt2DBC[
    (offsetof(Enemy, velocity) == 0x2D8C &&
     offsetof(Enemy, hitboxDimensions) == 0x2DBC &&
     sizeof(((Enemy *)0)->hitboxDimensions) == 0x0C &&
     offsetof(Enemy, secondaryHitboxDimensions) == 0x2DC8 &&
     offsetof(Enemy, radialVelocity) == 0x2E00 &&
     offsetof(Enemy, shootOffset) == 0x2E04 &&
     offsetof(Enemy, movementDelta) == 0x2E10 &&
     offsetof(Enemy, movementTimer) == 0x2E28 &&
     offsetof(Enemy, movementDuration) == 0x2E34) ? 1 : -1];
typedef char EnemyViewNativePrimaryFlagBitsAt337C[
    (offsetof(Enemy, primaryFlags) == 0x337C &&
     offsetof(Enemy, primaryFlagBits) == 0x337C &&
     sizeof(((Enemy *)0)->primaryFlagBits) == 4) ? 1 : -1];
typedef char EnemyViewMovementScriptsAndBoundsAt3386[
    (offsetof(Enemy, primaryFlags) == 0x337C &&
     offsetof(Enemy, anmDirection) == 0x3386 &&
     offsetof(Enemy, specialAnmScript) == 0x3394 &&
     offsetof(Enemy, movementLowerBounds) == 0x3398 &&
     offsetof(Enemy, movementUpperBounds) == 0x33A0 &&
     offsetof(Enemy, minimumPlayerDistanceSquared) == 0x33A8) ? 1 : -1];
typedef char EnemyViewBulletAndLaserDescriptors[
    (offsetof(Enemy, bulletDescriptor) == 0x2E74 &&
     offsetof(Enemy, pendingShotInstruction) == 0x3088 &&
     offsetof(Enemy, shootIntervalFrames) == 0x30B4 &&
     offsetof(Enemy, shootIntervalTimer) == 0x30B8 &&
     offsetof(Enemy, laserDescriptor) == 0x30C4 &&
     sizeof(((Enemy *)0)->bulletDescriptor) == 0x214 &&
     sizeof(((Enemy *)0)->laserDescriptor) == 0x214) ? 1 : -1];
typedef char EnemyViewSharedMovementAndPostAnmSlots[
    (offsetof(Enemy, idleInitialAnm) == 0x338A &&
     offsetof(Enemy, idleFromLeftAnm) == 0x338C &&
     offsetof(Enemy, idleFromRightAnm) == 0x338E &&
     offsetof(Enemy, moveLeftAnm) == 0x3390 &&
     offsetof(Enemy, moveRightAnm) == 0x3392) ? 1 : -1];
typedef char EnemyViewLaserSlotsAt32D8[
    (offsetof(Enemy, laserSlots) == 0x32D8 &&
     sizeof(((Enemy *)0)->laserSlots) == 0x80) ? 1 : -1];
typedef char EnemyViewSelectedLaserAt3358[
    (offsetof(Enemy, selectedLaserSlot) == 0x3358) ? 1 : -1];
typedef char EnemyViewNativeSpawnFields[
    (offsetof(Enemy, primaryAnmVm) +
         offsetof(AnmVm, color1) == 0x1F8 &&
     offsetof(Enemy, mainContext) == 0x7F4 &&
     offsetof(Enemy, displayColor) == 0x2E70 &&
     offsetof(Enemy, defeatTokenType) == 0x335C &&
     sizeof(Enemy) == 0x5430) ? 1 : -1];
typedef char EnemyViewNativeInitializeFields[
    (offsetof(Enemy, score) == 0x2E54 &&
     offsetof(Enemy, bulletDescriptor) +
         offsetof(BulletSpawnDescriptor, spawnSound) == 0x3074 &&
     offsetof(Enemy, bulletDescriptor) +
         offsetof(BulletSpawnDescriptor, transformSound) == 0x3078 &&
     offsetof(Enemy, deathEffectVariant1) == 0x3369 &&
     offsetof(Enemy, deathEffectVariant2) == 0x336A &&
     offsetof(Enemy, damageFlashTimer) == 0x336C &&
     offsetof(Enemy, attachedEffectState) +
         offsetof(EnemyAttachedEffectState, count) == 0x5414) ? 1 : -1];
typedef char EnemyViewNativeEclRewardAndDamageFields[
    (offsetof(Enemy, itemDropType) == 0x335C &&
     offsetof(Enemy, bossSlot) == 0x336B &&
     offsetof(Enemy, secondaryFlags) == 0x3380 &&
     offsetof(Enemy, lastDamage) == 0x33AC &&
     offsetof(Enemy, lifeCallbackThresholds) == 0x33B0) ? 1 : -1];
typedef char EnemyViewNativeEclCallbacksAndChildren[
    (offsetof(Enemy, lifeCallbackSubIds) == 0x33C0 &&
     offsetof(Enemy, timerCallbackThreshold) == 0x33D0 &&
     offsetof(Enemy, timerCallbackSubId) == 0x33D4 &&
     offsetof(Enemy, childEclBlocks) == 0x33D8 &&
     sizeof(((Enemy *)0)->childEclBlocks) == 0x10) ? 1 : -1];
typedef char EnemyViewNativeTrailAndAttachedEffectOwnership[
    (offsetof(Enemy, trailSamples) == 0x33E8 &&
     sizeof(((Enemy *)0)->trailSamples) == 0x0A80 &&
     offsetof(Enemy, trailVertices) == 0x3E68 &&
     sizeof(((Enemy *)0)->trailVertices) == 0x1538 &&
     offsetof(Enemy, trailFlags) == 0x53A0 &&
     offsetof(Enemy, trailHistoryLength) == 0x53A2 &&
     offsetof(Enemy, trailCollisionLength) == 0x53A4 &&
     offsetof(Enemy, trailSampleStride) == 0x53A6 &&
     offsetof(Enemy, damageReductionTimer) == 0x53A8 &&
     offsetof(Enemy, attachedEffectState) == 0x53B4 &&
     offsetof(Enemy, phaseEndSeconds) == 0x5420 &&
     offsetof(Enemy, specialAttackTimer) == 0x5424) ? 1 : -1];
typedef char EnemyViewSecondaryFlagBitsAt3380[
    (offsetof(Enemy, secondaryFlags) == 0x3380 &&
     offsetof(Enemy, secondaryFlagBits) == 0x3380 &&
     sizeof(((Enemy *)0)->secondaryFlagBits) == 4) ? 1 : -1];
typedef char EnemyViewRewardFlagsAt3380[
    (offsetof(Enemy, secondaryFlags) == 0x3380) ? 1 : -1];

struct EnemyManager
{
    EclManager primaryEclManager;
    EclManager opposingEclManager;
    ChainElem *calcChain;
    ChainElem *drawHighChain;
    ChainElem *drawLowChain;
    int sideIndex;
    GameManagerSide *sideState;
    GameManagerSide *opposingSideState;
    Enemy spawnTemplate;
    // Construction covers 129 records; update/spawn scan only the first 128.
    // A full spawn pool returns &enemies[128] (manager + 0x2A6F58).
    // The failure flag at +0x2AC42C also covers initial ECL failure, which can
    // return an earlier record. Original nominal array ownership is unproven.
    Enemy enemies[129];
    Enemy *remoteSlots[9];
    int activeEnemyCount;
    int normalEnemyCount;
    int specialEnemyCount;
    int rewardEnemyCount;
    unsigned char unknown2AC3BC[0x0C];
    ZunTimer sideTimer;
    unsigned char scheduleIndex;
    unsigned char unknown2AC3D5[0x2AC3DC - 0x2AC3D5];
    int protocolValue;
    EnemyScheduleRuntime scheduleRuntime;
    // Schedule high-bit published by the original Enemy calc callback;
    // preserve the previous unknown-word spelling for other ECL owners.
    union { int scheduleHighBit; int unknown2AC3F8; };
    EnemyManager *selfPointer;
    void *scheduledSubroutine;
    ZunTimer frameTimer;
    Enemy *drawGroupHeads[4];
    AnmLoaded *enemyAnm;
    AnmLoaded *opposingEnemyAnm;
    unsigned char unknown2AC428[0x04];
    int spawnFailure;
    int timelineEventSlots[4];
    int timelineSpawnsSuppressed;
    Enemy *priorityEnemy;
    Enemy *firstActiveEnemy;
    int specialAttackThreshold;

    void ResetForGameplayCleanup();

    EnemyManager();
    void Initialize();
    Enemy *FindActiveEnemyBySideCategory(int sideCategory);
    static EnemyManager *__fastcall Create(int sideIndex);
    static int __fastcall AddedCallback(EnemyManager *enemyManager);
    static int __fastcall OnDrawHighPrio(EnemyManager *enemyManager);
    static int __fastcall OnDrawLowPrio(EnemyManager *enemyManager);

    Enemy *SpawnEnemy(
        short eclSubroutineId,
        EnemyFloat3 *position,
        int life,
        signed char defeatTokenType,
        int score,
        int *initialVariables,
        int useOpposingEclManager);
    Enemy *SpawnEnemyUsingOpposingEcl(
        int eclSubroutineId,
        EnemyFloat3 *position,
        int life,
        int defeatTokenType,
        int score,
        int *initialVariables);
    static int __fastcall OnUpdate(EnemyManager *enemyManager);
};
typedef char EnemyManagerViewSizeIs2AC450[
    (sizeof(EnemyManager) == 0x2AC450) ? 1 : -1];
typedef char EnemyManagerNativeSpawnFailureAt2AC42C[
    (offsetof(EnemyManager, spawnTemplate) == 0x328 &&
     offsetof(EnemyManager, enemies) == 0x5758 &&
     offsetof(EnemyManager, spawnFailure) == 0x2AC42C) ? 1 : -1];
typedef char EnemyManagerRemoteSlotsAt2AC388[
    (offsetof(EnemyManager, remoteSlots) == 0x2AC388) ? 1 : -1];
typedef char EnemyManagerPrimaryEclAt000[
    (offsetof(EnemyManager, primaryEclManager) == 0x000) ? 1 : -1];
typedef char EnemyManagerOpposingEclAt188[
    (offsetof(EnemyManager, opposingEclManager) == 0x188) ? 1 : -1];
typedef char EnemyManagerScheduleIndexAt2AC3D4[
    (offsetof(EnemyManager, scheduleIndex) == 0x2AC3D4) ? 1 : -1];
typedef char EnemyManagerScheduleRuntimeAt2AC3E0[
    (offsetof(EnemyManager, scheduleRuntime) == 0x2AC3E0) ? 1 : -1];
typedef char EnemyManagerScheduleTimerAt2AC3EC[
    (offsetof(EnemyManager, scheduleRuntime) +
         offsetof(EnemyScheduleRuntime, timer0C) ==
     0x2AC3EC) ? 1 : -1];
typedef char EnemyManagerEnemyAnmAt2AC420[
    (offsetof(EnemyManager, enemyAnm) == 0x2AC420) ? 1 : -1];
typedef char EnemyManagerTimelineSlotsAt2AC430[
    (offsetof(EnemyManager, timelineEventSlots) == 0x2AC430) ? 1 : -1];
typedef char EnemyManagerSpecialThresholdAt2AC44C[
    (offsetof(EnemyManager, specialAttackThreshold) == 0x2AC44C) ? 1 : -1];
typedef char EnemyManagerCalcChainAt310[
    (offsetof(EnemyManager, calcChain) == 0x310) ? 1 : -1];
typedef char EnemyManagerDrawHighChainAt314[
    (offsetof(EnemyManager, drawHighChain) == 0x314) ? 1 : -1];
typedef char EnemyManagerDrawLowChainAt318[
    (offsetof(EnemyManager, drawLowChain) == 0x318) ? 1 : -1];
typedef char EnemyManagerSideAt31C[
    (offsetof(EnemyManager, sideIndex) == 0x31C) ? 1 : -1];
typedef char EnemyManagerTemplateAt328[
    (offsetof(EnemyManager, spawnTemplate) == 0x328) ? 1 : -1];
typedef char EnemyManagerEnemiesAt5758[
    (offsetof(EnemyManager, enemies) == 0x5758) ? 1 : -1];
typedef char EnemyManagerProtocolAt2AC3DC[
    (offsetof(EnemyManager, protocolValue) == 0x2AC3DC) ? 1 : -1];
typedef char EnemyManagerTimelineAt2AC440[
    (offsetof(EnemyManager, timelineSpawnsSuppressed) == 0x2AC440) ? 1 : -1];
typedef char EnemyManagerRewardCountAt2AC3B8[
    (offsetof(EnemyManager, rewardEnemyCount) == 0x2AC3B8) ? 1 : -1];
