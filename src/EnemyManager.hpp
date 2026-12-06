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
struct EnemyTrailSampleView
{
    Float3 position00;
    Float3 velocity;
    float angle;
};
struct EnemyTrailVertexView
{
    Float3 position00;
    float rhw;
    unsigned long diffuse;
    float u;
    float v;
};
typedef char EnemyTrailSampleSizeIs1C[(sizeof(EnemyTrailSampleView) == 0x1C) ? 1 : -1];
typedef char EnemyTrailVertexSizeIs1C[(sizeof(EnemyTrailVertexView) == 0x1C) ? 1 : -1];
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
struct EnemyManagerView;
struct EnemyView;
struct PlayerLifecycleView;

// Enemy, ECL and GameManager all address the same native 0x38-byte side.
// Keep one storage authority and expose the Enemy reward-player projection
// as a separately named pointer rather than a conflicting +0x04 field type.
typedef AsciiGameManagerSideView EnemySideStateView;
typedef char EnemySideNativeFlagBitAt34[
    (offsetof(EnemySideStateView, flags) == 0x34 &&
     offsetof(EnemySideStateView, flagBits) == 0x34) ? 1 : -1];
typedef char EnemySideStatePlayerViewsAt04[
    (offsetof(EnemySideStateView, playerLifecycle) == 0x04 &&
     offsetof(EnemySideStateView, playerLifecycle) == 0x04 &&
     offsetof(EnemySideStateView, rewardPlayer) == 0x04) ? 1 : -1];
typedef char EnemySideStateSizeIs38[
    (sizeof(EnemySideStateView) == 0x38) ? 1 : -1];
typedef char EnemySideStateEtamaAt08[
    (offsetof(EnemySideStateView, etama) == 0x08) ? 1 : -1];
typedef char EnemySideStateBackgroundAt00[
    (offsetof(EnemySideStateView, background) == 0x00) ? 1 : -1];
typedef char EnemySideStateOwnerAt14[
    (offsetof(EnemySideStateView, cardAttack) == 0x14) ? 1 : -1];
typedef char EnemySideStateFlagsAt34[
    (offsetof(EnemySideStateView, flags) == 0x34) ? 1 : -1];
typedef char EnemySideStateCharacterAt20[
    (offsetof(EnemySideStateView, characterId) == 0x20) ? 1 : -1];

struct EnemyEclTimelineStateView
{
    // These words are shared by exact ECL operand resolvers and the
    // 0x20-byte RunEcl subroutine variable publication at +0x168.
    unsigned char storage[0x100];
    // The actual timeline subobject constructor at 0x40FCA0 invokes the
    // VC7.1 8-element / 0x0C-stride vector constructor here.
    Float3 constructedPositions[8];
    int sharedInts[4];
    float sharedFloats[4];

    EnemyEclTimelineStateView();
};
typedef char EnemyEclTimelineNativeVectorArrayAt100[
    (offsetof(EnemyEclTimelineStateView, constructedPositions) == 0x100 &&
     sizeof(((EnemyEclTimelineStateView *)0)->constructedPositions) == 8 * 0x0C &&
     sizeof(((EnemyEclTimelineStateView *)0)->constructedPositions[0]) == 0x0C)
    ? 1 : -1];
typedef char EnemyEclTimelineNativeSharedStorage[
    (offsetof(EnemyEclTimelineStateView, sharedInts) == 0x160 &&
     offsetof(EnemyEclTimelineStateView, sharedFloats) == 0x170) ? 1 : -1];
typedef char EnemyEclTimelineStateViewSizeIs180[
    (sizeof(EnemyEclTimelineStateView) == 0x180) ? 1 : -1];

struct Th09EclContextView;

struct EnemyEclManagerView
{
    EnemyEclRawFileView *rawFile;
    Th09EclRawInstructionHeaderView **subroutineTable;
    EnemyEclTimelineStateView timelineState;

    EnemyEclManagerView();
    int Load(char *path);
    int GetSubroutineCount();
    void *GetSubroutine(int index);
    int RunEcl(EnemyView *enemy);
    int InitializeSubroutine(Th09EclContextView *context, short subroutineId);
    void ReleaseRawFile();
};
typedef char EnemyEclManagerNativeInstructionTableAt04[
    (offsetof(EnemyEclManagerView, subroutineTable) == 0x04 &&
     sizeof(((EnemyEclManagerView *)0)->subroutineTable) == 4) ? 1 : -1];
typedef char EnemyEclManagerViewSizeIs188[
    (sizeof(EnemyEclManagerView) == 0x188) ? 1 : -1];
typedef char EnemyEclManagerNativeSharedAt168[
    (offsetof(EnemyEclManagerView, timelineState) +
         offsetof(EnemyEclTimelineStateView, sharedInts) == 0x168 &&
     offsetof(EnemyEclManagerView, timelineState) +
         offsetof(EnemyEclTimelineStateView, sharedFloats) == 0x178) ? 1 : -1];
typedef char EnemyEclManagerTimelineAt08[
    (offsetof(EnemyEclManagerView, timelineState) == 0x08) ? 1 : -1];

struct EnemyScheduleRuntimeView
{
    ZunTimer timer00;
    ZunTimer timer0C;

    EnemyScheduleRuntimeView();
    int Run();
};
typedef char EnemyScheduleRuntimeViewSizeIs18[
    (sizeof(EnemyScheduleRuntimeView) == 0x18) ? 1 : -1];
typedef char EnemyScheduleRuntimeTimer0C[
    (offsetof(EnemyScheduleRuntimeView, timer0C) == 0x0C) ? 1 : -1];

// Same 0x214 native descriptor storage as the already exact 0x40D500
// constructor. The subclass supplies the Enemy array with its own C++
// construction interface while preserving ordinary BulletSpawnDescriptor use.
struct EnemyBulletDescriptorView : BulletSpawnDescriptor
{
    EnemyBulletDescriptorView();
};
typedef char EnemyBulletDescriptorSizeIs214[
    (sizeof(EnemyBulletDescriptorView) == 0x214) ? 1 : -1];

struct EnemyView
{
    void AppendPlayerCollisionBox(const Float3 *position, const Float3 *size);
    EnemyManagerView *manager;
    // The original Enemy/ECL activation pointer lives inside the common
    // Enemy allocation, not in a separate late-opcode-only byte view.
    // Linked draw-group heads in the native manager point directly into the
    // same 129-element Enemy pool; +0x04 is its next-link field.
    union { unsigned char unknown0004[4]; EnemyView *nextInDrawGroup; };
    AnmVm primaryAnmVm;
    AnmVm secondaryVms[2];
    Th09EclContextView mainContext;
    Th09EclContextView mainCallStack[TH09_ECL_MAIN_CALL_STACK_CAPACITY];
    Th09EclContextView *activeContext;
    Th09EclContextView *activeCallStack;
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
    EnemyBulletDescriptorView bulletDescriptor;
    unsigned char pendingShotInstruction[0x2C];
    int shootIntervalFrames;
    ZunTimer shootIntervalTimer;
    EnemyBulletDescriptorView laserDescriptor;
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
    EnemyTrailSampleView trailSamples[96];
    // Full 194-entry native vertex allocation ends exactly at +0x53A0.
    EnemyTrailVertexView trailVertices[194];
    unsigned char trailFlags;
    unsigned char unknown53A1;
    short trailHistoryLength;
    short trailCollisionLength;
    short trailSampleStride;
    ZunTimer damageReductionTimer;
    EnemyAttachedEffectStateView attachedEffectState;
    unsigned char unknown541C[4];
    int phaseEndSeconds;
    ZunTimer specialAttackTimer;

    EnemyView();
    float ResolveFloat(float rawValue);
    void IntegrateMotion();
    void HandleDeathRewards(int hitKind);
    void ResetBulletRankInfluence();
    void ClampPositionToMovementBounds();
    void CleanupAfterDeactivation();
};
typedef char EnemyViewSizeIs5430[(sizeof(EnemyView) == 0x5430) ? 1 : -1];
typedef char EnemyViewNativeDrawLinkAt004[
    (offsetof(EnemyView, nextInDrawGroup) == 0x04) ? 1 : -1];
typedef char EnemyViewPrimaryAnmVmAt008[
    (offsetof(EnemyView, primaryAnmVm) == 0x0008 &&
     sizeof(((EnemyView *)0)->primaryAnmVm) == 0x2A4) ? 1 : -1];
typedef char EnemyViewSecondaryAnmVmsAt2AC[
    (offsetof(EnemyView, secondaryVms) == 0x2AC &&
     sizeof(((EnemyView *)0)->secondaryVms) == 0x548) ? 1 : -1];
typedef char EnemyViewMainContextAndStackAt07F4[
    (offsetof(EnemyView, mainContext) == 0x07F4 &&
     offsetof(EnemyView, mainCallStack) == 0x0A20 &&
     offsetof(EnemyView, activeContext) == 0x2CE0 &&
     sizeof(((EnemyView *)0)->mainCallStack) == 0x22C0) ? 1 : -1];
typedef char EnemyViewActiveContextAt2CE0[
    (offsetof(EnemyView, activeContext) == 0x2CE0) ? 1 : -1];
typedef char EnemyViewNativeOperandBanks[
    (offsetof(EnemyView, activeCallStack) == 0x2CE4 &&
     offsetof(EnemyView, intVariables) == 0x2CE8 &&
     offsetof(EnemyView, floatVariables) == 0x2D08 &&
     sizeof(((EnemyView *)0)->intVariables) == 0x20 &&
     sizeof(((EnemyView *)0)->floatVariables) == 0x20) ? 1 : -1];
typedef char EnemyViewNativeEclCallDepthAndSubroutines[
    (offsetof(EnemyView, mainCallDepth) == 0x2D28 &&
     offsetof(EnemyView, activeCallDepth) == 0x2D2A &&
     offsetof(EnemyView, deathCallbackSubId) == 0x2D2E &&
     offsetof(EnemyView, subroutineSlots) == 0x2D30 &&
     sizeof(((EnemyView *)0)->subroutineSlots) == 0x40 &&
     offsetof(EnemyView, pendingSubroutineId) == 0x2D70) ? 1 : -1];
typedef char EnemyViewPendingSubroutineAt2D70[
    (offsetof(EnemyView, pendingSubroutineId) == 0x2D70) ? 1 : -1];
// ECL rank, life and reward fields have independently observable 0x10,
// 0x18 and 0x08 byte extents; the timer's unknown first two dwords remain
// separate from the exact resolver's +0x2E6C current-frame member.
typedef char EnemyViewNativeEclLifeRankAndDrops[
    (offsetof(EnemyView, bulletRankSpeedLow) == 0x2E38 &&
     offsetof(EnemyView, bulletRankCount1Low) == 0x2E40 &&
     offsetof(EnemyView, bulletRankCount2High) == 0x2E46 &&
     offsetof(EnemyView, maxLife) == 0x2E4C &&
     offsetof(EnemyView, phaseStartingLife) == 0x2E50 &&
     offsetof(EnemyView, primaryDamageAccumulator) == 0x2E5C &&
     offsetof(EnemyView, secondaryDamageAccumulator) == 0x2E60 &&
     offsetof(EnemyView, itemDropCount) == 0x3360 &&
     offsetof(EnemyView, itemDropExtraCount) == 0x3364) ? 1 : -1];
// The original exact ECL operand @0x2741 reads the current dword of the
// same target-observed 0x0C ZunTimer updated by the ECL/Enemy boss.
typedef char EnemyViewNativeBossTimerAt2E64[
    (offsetof(EnemyView, bossTimer) == 0x2E64 &&
     offsetof(EnemyView, bossTimer) + offsetof(ZunTimer, current) == 0x2E6C &&
     sizeof(((EnemyView *)0)->bossTimer) == 0x0C) ? 1 : -1];
typedef char EnemyViewLifeAt2E48[
    (offsetof(EnemyView, life) == 0x2E48) ? 1 : -1];
typedef char EnemyViewPositionAt2D74[
    (offsetof(EnemyView, position) == 0x2D74) ? 1 : -1];
typedef char EnemyViewWorldPositionAt2DD4[
    (offsetof(EnemyView, worldPosition) == 0x2DD4) ? 1 : -1];
// Exact 188-byte IntegrateMotion leaf and the ECL operand resolvers share
// this entire physical velocity/history/delta region. The three float
// operands remain an alias of the displacement vector at +0x2DB0.
typedef char EnemyViewNativePreviousMotionAt2D98[
    (offsetof(EnemyView, alternateVelocity) == 0x2D98 &&
     offsetof(EnemyView, previousPosition) == 0x2DA4 &&
     offsetof(EnemyView, displacement) == 0x2DB0 &&
     offsetof(EnemyView, displacementFloats) == 0x2DB0 &&
     sizeof(((EnemyView *)0)->displacement) == 0x0C) ? 1 : -1];
typedef char EnemyViewNativeMovementOperands[
    (offsetof(EnemyView, displacementFloats) == 0x2DB0 &&
     offsetof(EnemyView, movementAngle) == 0x2DE0 &&
     offsetof(EnemyView, speed) == 0x2DF4 &&
     offsetof(EnemyView, movementDeltaFloats) == 0x2E10 &&
     offsetof(EnemyView, movementOrigin) == 0x2E1C &&
     offsetof(EnemyView, score) == 0x2E54 &&
     offsetof(EnemyView, bossTimer) + offsetof(ZunTimer, current) == 0x2E6C) ? 1 : -1];
// Full movement/ANM opcode geometry now uses this same native Enemy allocation.
// The 0x0C movement timer is the native ZunTimer read by the post-ECL
// movement tick and assigned by all ECL movement opcode families.
typedef char EnemyViewMovementTimerIsNativeZunTimer[
    (offsetof(EnemyView, movementTimer) == 0x2E28 &&
     sizeof(((EnemyView *)0)->movementTimer) == sizeof(ZunTimer) &&
     offsetof(EnemyView, movementDuration) == 0x2E34) ? 1 : -1];
typedef char EnemyViewMovementGeometryAt2DBC[
    (offsetof(EnemyView, velocity) == 0x2D8C &&
     offsetof(EnemyView, hitboxDimensions) == 0x2DBC &&
     sizeof(((EnemyView *)0)->hitboxDimensions) == 0x0C &&
     offsetof(EnemyView, secondaryHitboxDimensions) == 0x2DC8 &&
     offsetof(EnemyView, radialVelocity) == 0x2E00 &&
     offsetof(EnemyView, shootOffset) == 0x2E04 &&
     offsetof(EnemyView, movementDelta) == 0x2E10 &&
     offsetof(EnemyView, movementTimer) == 0x2E28 &&
     offsetof(EnemyView, movementDuration) == 0x2E34) ? 1 : -1];
typedef char EnemyViewNativePrimaryFlagBitsAt337C[
    (offsetof(EnemyView, primaryFlags) == 0x337C &&
     offsetof(EnemyView, primaryFlagBits) == 0x337C &&
     sizeof(((EnemyView *)0)->primaryFlagBits) == 4) ? 1 : -1];
typedef char EnemyViewMovementScriptsAndBoundsAt3386[
    (offsetof(EnemyView, primaryFlags) == 0x337C &&
     offsetof(EnemyView, anmDirection) == 0x3386 &&
     offsetof(EnemyView, specialAnmScript) == 0x3394 &&
     offsetof(EnemyView, movementLowerBounds) == 0x3398 &&
     offsetof(EnemyView, movementUpperBounds) == 0x33A0 &&
     offsetof(EnemyView, minimumPlayerDistanceSquared) == 0x33A8) ? 1 : -1];
typedef char EnemyViewBulletAndLaserDescriptors[
    (offsetof(EnemyView, bulletDescriptor) == 0x2E74 &&
     offsetof(EnemyView, pendingShotInstruction) == 0x3088 &&
     offsetof(EnemyView, shootIntervalFrames) == 0x30B4 &&
     offsetof(EnemyView, shootIntervalTimer) == 0x30B8 &&
     offsetof(EnemyView, laserDescriptor) == 0x30C4 &&
     sizeof(((EnemyView *)0)->bulletDescriptor) == 0x214 &&
     sizeof(((EnemyView *)0)->laserDescriptor) == 0x214) ? 1 : -1];
typedef char EnemyViewSharedMovementAndPostAnmSlots[
    (offsetof(EnemyView, idleInitialAnm) == 0x338A &&
     offsetof(EnemyView, idleFromLeftAnm) == 0x338C &&
     offsetof(EnemyView, idleFromRightAnm) == 0x338E &&
     offsetof(EnemyView, moveLeftAnm) == 0x3390 &&
     offsetof(EnemyView, moveRightAnm) == 0x3392) ? 1 : -1];
typedef char EnemyViewLaserSlotsAt32D8[
    (offsetof(EnemyView, laserSlots) == 0x32D8 &&
     sizeof(((EnemyView *)0)->laserSlots) == 0x80) ? 1 : -1];
typedef char EnemyViewSelectedLaserAt3358[
    (offsetof(EnemyView, selectedLaserSlot) == 0x3358) ? 1 : -1];
typedef char EnemyViewNativeSpawnFields[
    (offsetof(EnemyView, primaryAnmVm) +
         offsetof(AnmVm, color1) == 0x1F8 &&
     offsetof(EnemyView, mainContext) == 0x7F4 &&
     offsetof(EnemyView, displayColor) == 0x2E70 &&
     offsetof(EnemyView, defeatTokenType) == 0x335C &&
     sizeof(EnemyView) == 0x5430) ? 1 : -1];
typedef char EnemyViewNativeInitializeFields[
    (offsetof(EnemyView, score) == 0x2E54 &&
     offsetof(EnemyView, bulletDescriptor) +
         offsetof(BulletSpawnDescriptor, spawnSound) == 0x3074 &&
     offsetof(EnemyView, bulletDescriptor) +
         offsetof(BulletSpawnDescriptor, transformSound) == 0x3078 &&
     offsetof(EnemyView, deathEffectVariant1) == 0x3369 &&
     offsetof(EnemyView, deathEffectVariant2) == 0x336A &&
     offsetof(EnemyView, damageFlashTimer) == 0x336C &&
     offsetof(EnemyView, attachedEffectState) +
         offsetof(EnemyAttachedEffectStateView, count) == 0x5414) ? 1 : -1];
typedef char EnemyViewNativeEclRewardAndDamageFields[
    (offsetof(EnemyView, itemDropType) == 0x335C &&
     offsetof(EnemyView, bossSlot) == 0x336B &&
     offsetof(EnemyView, secondaryFlags) == 0x3380 &&
     offsetof(EnemyView, lastDamage) == 0x33AC &&
     offsetof(EnemyView, lifeCallbackThresholds) == 0x33B0) ? 1 : -1];
typedef char EnemyViewNativeEclCallbacksAndChildren[
    (offsetof(EnemyView, lifeCallbackSubIds) == 0x33C0 &&
     offsetof(EnemyView, timerCallbackThreshold) == 0x33D0 &&
     offsetof(EnemyView, timerCallbackSubId) == 0x33D4 &&
     offsetof(EnemyView, childEclBlocks) == 0x33D8 &&
     sizeof(((EnemyView *)0)->childEclBlocks) == 0x10) ? 1 : -1];
typedef char EnemyViewNativeTrailAndAttachedEffectOwnership[
    (offsetof(EnemyView, trailSamples) == 0x33E8 &&
     sizeof(((EnemyView *)0)->trailSamples) == 0x0A80 &&
     offsetof(EnemyView, trailVertices) == 0x3E68 &&
     sizeof(((EnemyView *)0)->trailVertices) == 0x1538 &&
     offsetof(EnemyView, trailFlags) == 0x53A0 &&
     offsetof(EnemyView, trailHistoryLength) == 0x53A2 &&
     offsetof(EnemyView, trailCollisionLength) == 0x53A4 &&
     offsetof(EnemyView, trailSampleStride) == 0x53A6 &&
     offsetof(EnemyView, damageReductionTimer) == 0x53A8 &&
     offsetof(EnemyView, attachedEffectState) == 0x53B4 &&
     offsetof(EnemyView, phaseEndSeconds) == 0x5420 &&
     offsetof(EnemyView, specialAttackTimer) == 0x5424) ? 1 : -1];
typedef char EnemyViewSecondaryFlagBitsAt3380[
    (offsetof(EnemyView, secondaryFlags) == 0x3380 &&
     offsetof(EnemyView, secondaryFlagBits) == 0x3380 &&
     sizeof(((EnemyView *)0)->secondaryFlagBits) == 4) ? 1 : -1];
typedef char EnemyViewRewardFlagsAt3380[
    (offsetof(EnemyView, secondaryFlags) == 0x3380) ? 1 : -1];

struct EnemyManagerView
{
    EnemyEclManagerView primaryEclManager;
    EnemyEclManagerView opposingEclManager;
    ChainElem *calcChain;
    ChainElem *drawHighChain;
    ChainElem *drawLowChain;
    int sideIndex;
    EnemySideStateView *sideState;
    EnemySideStateView *opposingSideState;
    EnemyView spawnTemplate;
    // Construction covers 129 records; update/spawn scan only the first 128.
    // A full spawn pool returns &enemies[128] (manager + 0x2A6F58).
    // The failure flag at +0x2AC42C also covers initial ECL failure, which can
    // return an earlier record. Original nominal array ownership is unproven.
    EnemyView enemies[129];
    EnemyView *remoteSlots[9];
    int activeEnemyCount;
    int normalEnemyCount;
    int specialEnemyCount;
    int rewardEnemyCount;
    unsigned char unknown2AC3BC[0x0C];
    ZunTimer sideTimer;
    unsigned char scheduleIndex;
    unsigned char unknown2AC3D5[0x2AC3DC - 0x2AC3D5];
    int protocolValue;
    EnemyScheduleRuntimeView scheduleRuntime;
    // Schedule high-bit published by the original Enemy calc callback;
    // preserve the previous unknown-word spelling for other ECL owners.
    union { int scheduleHighBit; int unknown2AC3F8; };
    EnemyManagerView *selfPointer;
    void *scheduledSubroutine;
    ZunTimer frameTimer;
    EnemyView *drawGroupHeads[4];
    AnmLoaded *enemyAnm;
    AnmLoaded *opposingEnemyAnm;
    unsigned char unknown2AC428[0x04];
    int spawnFailure;
    int timelineEventSlots[4];
    int timelineSpawnsSuppressed;
    EnemyView *priorityEnemy;
    EnemyView *firstActiveEnemy;
    int specialAttackThreshold;

    void ResetForGameplayCleanup();

    EnemyManagerView();
    void Initialize();
    EnemyView *FindActiveEnemyBySideCategory(int sideCategory);
    static EnemyManagerView *__fastcall Create(int sideIndex);
    static int __fastcall AddedCallback(EnemyManagerView *enemyManager);
    static int __fastcall OnDrawHighPrio(EnemyManagerView *enemyManager);
    static int __fastcall OnDrawLowPrio(EnemyManagerView *enemyManager);

    EnemyView *SpawnEnemy(
        short eclSubroutineId,
        EnemyFloat3 *position,
        int life,
        signed char defeatTokenType,
        int score,
        int *initialVariables,
        int useOpposingEclManager);
    EnemyView *SpawnEnemyUsingOpposingEcl(
        int eclSubroutineId,
        EnemyFloat3 *position,
        int life,
        int defeatTokenType,
        int score,
        int *initialVariables);
    static int __fastcall OnUpdate(EnemyManagerView *enemyManager);
};
typedef char EnemyManagerViewSizeIs2AC450[
    (sizeof(EnemyManagerView) == 0x2AC450) ? 1 : -1];
typedef char EnemyManagerNativeSpawnFailureAt2AC42C[
    (offsetof(EnemyManagerView, spawnTemplate) == 0x328 &&
     offsetof(EnemyManagerView, enemies) == 0x5758 &&
     offsetof(EnemyManagerView, spawnFailure) == 0x2AC42C) ? 1 : -1];
typedef char EnemyManagerRemoteSlotsAt2AC388[
    (offsetof(EnemyManagerView, remoteSlots) == 0x2AC388) ? 1 : -1];
typedef char EnemyManagerPrimaryEclAt000[
    (offsetof(EnemyManagerView, primaryEclManager) == 0x000) ? 1 : -1];
typedef char EnemyManagerOpposingEclAt188[
    (offsetof(EnemyManagerView, opposingEclManager) == 0x188) ? 1 : -1];
typedef char EnemyManagerScheduleIndexAt2AC3D4[
    (offsetof(EnemyManagerView, scheduleIndex) == 0x2AC3D4) ? 1 : -1];
typedef char EnemyManagerScheduleRuntimeAt2AC3E0[
    (offsetof(EnemyManagerView, scheduleRuntime) == 0x2AC3E0) ? 1 : -1];
typedef char EnemyManagerScheduleTimerAt2AC3EC[
    (offsetof(EnemyManagerView, scheduleRuntime) +
         offsetof(EnemyScheduleRuntimeView, timer0C) ==
     0x2AC3EC) ? 1 : -1];
typedef char EnemyManagerEnemyAnmAt2AC420[
    (offsetof(EnemyManagerView, enemyAnm) == 0x2AC420) ? 1 : -1];
typedef char EnemyManagerTimelineSlotsAt2AC430[
    (offsetof(EnemyManagerView, timelineEventSlots) == 0x2AC430) ? 1 : -1];
typedef char EnemyManagerSpecialThresholdAt2AC44C[
    (offsetof(EnemyManagerView, specialAttackThreshold) == 0x2AC44C) ? 1 : -1];
typedef char EnemyManagerCalcChainAt310[
    (offsetof(EnemyManagerView, calcChain) == 0x310) ? 1 : -1];
typedef char EnemyManagerDrawHighChainAt314[
    (offsetof(EnemyManagerView, drawHighChain) == 0x314) ? 1 : -1];
typedef char EnemyManagerDrawLowChainAt318[
    (offsetof(EnemyManagerView, drawLowChain) == 0x318) ? 1 : -1];
typedef char EnemyManagerSideAt31C[
    (offsetof(EnemyManagerView, sideIndex) == 0x31C) ? 1 : -1];
typedef char EnemyManagerTemplateAt328[
    (offsetof(EnemyManagerView, spawnTemplate) == 0x328) ? 1 : -1];
typedef char EnemyManagerEnemiesAt5758[
    (offsetof(EnemyManagerView, enemies) == 0x5758) ? 1 : -1];
typedef char EnemyManagerProtocolAt2AC3DC[
    (offsetof(EnemyManagerView, protocolValue) == 0x2AC3DC) ? 1 : -1];
typedef char EnemyManagerTimelineAt2AC440[
    (offsetof(EnemyManagerView, timelineSpawnsSuppressed) == 0x2AC440) ? 1 : -1];
typedef char EnemyManagerRewardCountAt2AC3B8[
    (offsetof(EnemyManagerView, rewardEnemyCount) == 0x2AC3B8) ? 1 : -1];
