#include "EclRunControl.inl"
#include "EclOperandIds.hpp"
#include "AsciiGameManagerView.hpp"
#include "AsciiManager.hpp"
#include "PlayerAngleView.hpp"

struct D3DXVECTOR3;
float __fastcall D3DXVec3Length(const D3DXVECTOR3 *value);

#include <stddef.h>

namespace
{

// The four exact ECL operand resolvers read the very same 0x22C
// interpreter context copied by RunEcl, not an invented context prefix.
typedef Th09EclContextView EclOperandContextView;
typedef char EclOperandContextInt1C[
    (offsetof(EclOperandContextView, intVariables1C) == 0x1C) ? 1 : -1];
typedef char EclOperandContextFloat3C[
    (offsetof(EclOperandContextView, floatVariables3C) == 0x3C) ? 1 : -1];
typedef char EclOperandContextInt5C[
    (offsetof(EclOperandContextView, intVariables5C) == 0x5C) ? 1 : -1];
typedef char EclOperandContextFloat6C[
    (offsetof(EclOperandContextView, floatVariables6C) == 0x6C) ? 1 : -1];
typedef char EclOperandContextInt74[
    (offsetof(EclOperandContextView, intVariables74) == 0x74) ? 1 : -1];
typedef char EclOperandContextFloat84[
    (offsetof(EclOperandContextView, floatVariables84) == 0x84) ? 1 : -1];

typedef Float3 EclOperandFloat3View;
typedef char EclOperandFloat3SizeIs0C[
    (sizeof(EclOperandFloat3View) == 0x0C) ? 1 : -1];

// One actual TH09 Player allocation supplies the main and opposing side;
// exact resolver inputs at +0xA0/+0xA4 were also observed in AddedState.
typedef EnemyRewardPlayerView EclOperandPlayerView;
typedef char EclOperandPlayerValueA0[
    (offsetof(EclOperandPlayerView, initialState) == 0x00A0) ? 1 : -1];
typedef char EclOperandPlayerPositionAt1B88[
    (offsetof(EclOperandPlayerView, position) == 0x1B88) ? 1 : -1];

// The exact operand resolver's +0x168/+0x178 values are the actual ECL
// timeline subobject of its native 0x2AC450 EnemyManager, not a second
// 0x328-byte manager prefix copied into this source translation unit.
typedef EnemyManagerView EclOperandManagerView;
typedef char EclOperandManagerSharedIntsAt168[
    (offsetof(EclOperandManagerView, primaryEclManager) +
     offsetof(EnemyEclManagerView, timelineState) +
     offsetof(EnemyEclTimelineStateView, sharedInts) == 0x0168) ? 1 : -1];
typedef char EclOperandManagerSharedFloatsAt178[
    (offsetof(EclOperandManagerView, primaryEclManager) +
     offsetof(EnemyEclManagerView, timelineState) +
     offsetof(EnemyEclTimelineStateView, sharedFloats) == 0x0178) ? 1 : -1];
typedef char EclOperandManagerSideAt320[
    (offsetof(EclOperandManagerView, sideState) == 0x0320) ? 1 : -1];

// All known operands in this source map to the actual EnemyView object.
// Do not maintain a competing +0x33C0 Enemy view in the resolver TU.
typedef EnemyView EclOperandEnemyView;
typedef char EclOperandEnemyActiveContextAt2CE0[
    (offsetof(EclOperandEnemyView, activeContext) == 0x2CE0) ? 1 : -1];
typedef char EclOperandEnemyIntsAt2CE8[
    (offsetof(EclOperandEnemyView, intVariables) == 0x2CE8) ? 1 : -1];
typedef char EclOperandEnemyFloatsAt2D08[
    (offsetof(EclOperandEnemyView, floatVariables) == 0x2D08) ? 1 : -1];
typedef char EclOperandEnemyPositionAt2D74[
    (offsetof(EclOperandEnemyView, position) == 0x2D74) ? 1 : -1];
typedef char EclOperandEnemyWorldAt2DD4[
    (offsetof(EclOperandEnemyView, worldPosition) == 0x2DD4) ? 1 : -1];
typedef char EclOperandEnemyMovementAt2DE0[
    (offsetof(EclOperandEnemyView, movementAngle) == 0x2DE0) ? 1 : -1];
typedef char EclOperandEnemyLifeAt2E48[
    (offsetof(EclOperandEnemyView, life) == 0x2E48) ? 1 : -1];
typedef char EclOperandEnemyTimerCurrentAt2E6C[
    (offsetof(EclOperandEnemyView, bossTimer) + offsetof(ZunTimer, current) == 0x2E6C) ? 1 : -1];
typedef char EclOperandEnemyBossSlotAt336B[
    (offsetof(EclOperandEnemyView, bossSlot) == 0x336B) ? 1 : -1];
typedef char EclOperandEnemyFlagsAt3380[
    (offsetof(EclOperandEnemyView, secondaryFlags) == 0x3380) ? 1 : -1];
typedef char EclOperandEnemyLastDamageAt33AC[
    (offsetof(EclOperandEnemyView, lastDamage) == 0x33AC) ? 1 : -1];
typedef char EclOperandEnemyLifeThresholdsAt33B0[
    (offsetof(EclOperandEnemyView, lifeCallbackThresholds) == 0x33B0) ? 1 : -1];

// The owner and both side Players are the same real ECL and Player
// allocations used by the interpreter; access their members directly.



// Opcode 0x2739 reads the native GameManager's +0xB4 signed word.
typedef char EclOperandNativeGameManagerB4[
    (offsetof(AsciiGameManagerView, rankLevel) == 0x00B4) ? 1 : -1];

} // namespace

namespace Th09EclRunControl
{

int __fastcall ResolveInt(EnemyView *enemy, int rawValue)
{
    switch (rawValue)
    {
    case TH09_ECL_OPERAND_LOCAL_INT_0: return enemy->activeContext->intVariables1C[0];
    case TH09_ECL_OPERAND_LOCAL_INT_1: return enemy->activeContext->intVariables1C[1];
    case TH09_ECL_OPERAND_LOCAL_INT_2: return enemy->activeContext->intVariables1C[2];
    case TH09_ECL_OPERAND_LOCAL_INT_3: return enemy->activeContext->intVariables1C[3];
    case TH09_ECL_OPERAND_LOCAL_INT_4: return enemy->activeContext->intVariables1C[4];
    case TH09_ECL_OPERAND_LOCAL_INT_5: return enemy->activeContext->intVariables1C[5];
    case TH09_ECL_OPERAND_LOCAL_INT_6: return enemy->activeContext->intVariables1C[6];
    case TH09_ECL_OPERAND_LOCAL_INT_7: return enemy->activeContext->intVariables1C[7];

    case TH09_ECL_OPERAND_ENEMY_INT_0: return enemy->intVariables[0];
    case TH09_ECL_OPERAND_ENEMY_INT_1: return enemy->intVariables[1];
    case TH09_ECL_OPERAND_ENEMY_INT_2: return enemy->intVariables[2];
    case TH09_ECL_OPERAND_ENEMY_INT_3: return enemy->intVariables[3];
    case TH09_ECL_OPERAND_ENEMY_INT_4: return enemy->intVariables[4];
    case TH09_ECL_OPERAND_ENEMY_INT_5: return enemy->intVariables[5];
    case TH09_ECL_OPERAND_ENEMY_INT_6: return enemy->intVariables[6];
    case TH09_ECL_OPERAND_ENEMY_INT_7: return enemy->intVariables[7];

    case TH09_ECL_OPERAND_CALL_INT_0: return enemy->activeContext->intVariables74[0];
    case TH09_ECL_OPERAND_CALL_INT_1: return enemy->activeContext->intVariables74[1];
    case TH09_ECL_OPERAND_CALL_INT_2: return enemy->activeContext->intVariables74[2];
    case TH09_ECL_OPERAND_CALL_INT_3: return enemy->activeContext->intVariables74[3];

    case TH09_ECL_OPERAND_EXTRA_INT_0: return enemy->activeContext->intVariables5C[0];
    case TH09_ECL_OPERAND_EXTRA_INT_1: return enemy->activeContext->intVariables5C[1];
    case TH09_ECL_OPERAND_EXTRA_INT_2: return enemy->activeContext->intVariables5C[2];
    case TH09_ECL_OPERAND_EXTRA_INT_3: return enemy->activeContext->intVariables5C[3];

    case TH09_ECL_OPERAND_RANDOM_NONNEGATIVE_INT: return static_cast<int>(g_ReplayRng.GetRandomU32() & 0x7FFFFFFF);
    case TH09_ECL_OPERAND_RANDOM_UNIT_FLOAT: return static_cast<int>(g_ReplayRng.GetRandomF32());
    case TH09_ECL_OPERAND_RANDOM_RAW_INT: return static_cast<int>(g_ReplayRng.GetRandomU32());
    case TH09_ECL_OPERAND_RANDOM_SIGNED_UNIT_FLOAT: return static_cast<int>(g_ReplayRng.GetRandomF32Signed());

    case TH09_ECL_OPERAND_DIFFICULTY: return g_GameManager.difficulty;
    case TH09_ECL_OPERAND_GAME_MANAGER_VALUE_B4: return g_GameManager.rankLevel;
    case TH09_ECL_OPERAND_BOSS_TIMER: return enemy->bossTimer.current;
    case TH09_ECL_OPERAND_LIFE: return enemy->life;
    case TH09_ECL_OPERAND_CHARACTER_INDEX: return enemy->manager->sideState->characterId;

    case TH09_ECL_OPERAND_EXTRA_FLOAT_0: return static_cast<int>(enemy->activeContext->floatVariables6C[0]);
    case TH09_ECL_OPERAND_EXTRA_FLOAT_1: return static_cast<int>(enemy->activeContext->floatVariables6C[1]);

    case TH09_ECL_OPERAND_LOCAL_FLOAT_0: return static_cast<int>(enemy->activeContext->floatVariables3C[0]);
    case TH09_ECL_OPERAND_LOCAL_FLOAT_1: return static_cast<int>(enemy->activeContext->floatVariables3C[1]);
    case TH09_ECL_OPERAND_LOCAL_FLOAT_2: return static_cast<int>(enemy->activeContext->floatVariables3C[2]);
    case TH09_ECL_OPERAND_LOCAL_FLOAT_3: return static_cast<int>(enemy->activeContext->floatVariables3C[3]);
    case TH09_ECL_OPERAND_LOCAL_FLOAT_4: return static_cast<int>(enemy->activeContext->floatVariables3C[4]);
    case TH09_ECL_OPERAND_LOCAL_FLOAT_5: return static_cast<int>(enemy->activeContext->floatVariables3C[5]);
    case TH09_ECL_OPERAND_LOCAL_FLOAT_6: return static_cast<int>(enemy->activeContext->floatVariables3C[6]);
    case TH09_ECL_OPERAND_LOCAL_FLOAT_7: return static_cast<int>(enemy->activeContext->floatVariables3C[7]);

    case TH09_ECL_OPERAND_ENEMY_FLOAT_0: return static_cast<int>(enemy->floatVariables[0]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_1: return static_cast<int>(enemy->floatVariables[1]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2: return static_cast<int>(enemy->floatVariables[2]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_3: return static_cast<int>(enemy->floatVariables[3]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_4: return static_cast<int>(enemy->floatVariables[4]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_5: return static_cast<int>(enemy->floatVariables[5]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_6: return static_cast<int>(enemy->floatVariables[6]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_7: return static_cast<int>(enemy->floatVariables[7]);

    case TH09_ECL_OPERAND_CALL_FLOAT_0: return static_cast<int>(enemy->activeContext->floatVariables84[0]);
    case TH09_ECL_OPERAND_CALL_FLOAT_1: return static_cast<int>(enemy->activeContext->floatVariables84[1]);
    case TH09_ECL_OPERAND_CALL_FLOAT_2: return static_cast<int>(enemy->activeContext->floatVariables84[2]);
    case TH09_ECL_OPERAND_CALL_FLOAT_3: return static_cast<int>(enemy->activeContext->floatVariables84[3]);

    case TH09_ECL_OPERAND_SHARED_INT_0: return enemy->manager->primaryEclManager.timelineState.sharedInts[0];
    case TH09_ECL_OPERAND_SHARED_INT_1: return enemy->manager->primaryEclManager.timelineState.sharedInts[1];
    case TH09_ECL_OPERAND_SHARED_INT_2: return enemy->manager->primaryEclManager.timelineState.sharedInts[2];
    case TH09_ECL_OPERAND_SHARED_INT_3: return enemy->manager->primaryEclManager.timelineState.sharedInts[3];
    case TH09_ECL_OPERAND_SHARED_FLOAT_0: return static_cast<int>(enemy->manager->primaryEclManager.timelineState.sharedFloats[0]);
    case TH09_ECL_OPERAND_SHARED_FLOAT_1: return static_cast<int>(enemy->manager->primaryEclManager.timelineState.sharedFloats[1]);
    case TH09_ECL_OPERAND_SHARED_FLOAT_2: return static_cast<int>(enemy->manager->primaryEclManager.timelineState.sharedFloats[2]);
    case TH09_ECL_OPERAND_SHARED_FLOAT_3: return static_cast<int>(enemy->manager->primaryEclManager.timelineState.sharedFloats[3]);

    case TH09_ECL_OPERAND_ENEMY_POSITION_X: return static_cast<int>(enemy->worldPosition.x);
    case TH09_ECL_OPERAND_ENEMY_POSITION_Y: return static_cast<int>(enemy->worldPosition.y);
    case TH09_ECL_OPERAND_ENEMY_POSITION_Z: return static_cast<int>(enemy->worldPosition.z);
    case TH09_ECL_OPERAND_PLAYER_POSITION_X: return static_cast<int>(enemy->manager->sideState->rewardPlayer->position.x);
    case TH09_ECL_OPERAND_PLAYER_POSITION_Y: return static_cast<int>(enemy->manager->sideState->rewardPlayer->position.y);
    case TH09_ECL_OPERAND_PLAYER_POSITION_Z: return static_cast<int>(enemy->manager->sideState->rewardPlayer->position.z);

    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_X: return static_cast<int>(enemy->movementOrigin.x);
    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_Y: return static_cast<int>(enemy->movementOrigin.y);
    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_Z: return static_cast<int>(enemy->movementOrigin.z);

    case TH09_ECL_OPERAND_ENEMY_FLOAT_2DB0_0: return static_cast<int>(enemy->displacementFloats[0]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2DB0_1: return static_cast<int>(enemy->displacementFloats[1]);
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2DB0_2: return static_cast<int>(enemy->displacementFloats[2]);

    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_0: return enemy->lifeCallbackThresholds[0];
    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_1: return enemy->lifeCallbackThresholds[1];
    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_2: return enemy->lifeCallbackThresholds[2];
    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_3: return enemy->lifeCallbackThresholds[3];

    case TH09_ECL_OPERAND_MOVEMENT_ANGLE: return static_cast<int>(enemy->movementAngle);
    case TH09_ECL_OPERAND_ANGULAR_VELOCITY: return static_cast<int>(enemy->angularVelocity);
    case TH09_ECL_OPERAND_SPEED: return static_cast<int>(enemy->speed);
    case TH09_ECL_OPERAND_ACCELERATION: return static_cast<int>(enemy->acceleration);
    case TH09_ECL_OPERAND_ORBIT_RADIUS: return static_cast<int>(enemy->orbitRadius);
    case TH09_ECL_OPERAND_ORBIT_ANGLE: return static_cast<int>(enemy->orbitAngle);
    case TH09_ECL_OPERAND_ORBIT_ANGULAR_VELOCITY: return static_cast<int>(enemy->orbitAngularVelocity);

    case TH09_ECL_OPERAND_LAST_DAMAGE: return enemy->lastDamage;
    case TH09_ECL_OPERAND_BOSS_SLOT: return enemy->bossSlot;
    case TH09_ECL_OPERAND_ITEM_DROP_TYPE: return enemy->itemDropType;
    case TH09_ECL_OPERAND_ENEMY_VALUE_2E54: return enemy->score;

    case TH09_ECL_OPERAND_OPPOSING_PLAYER_INITIAL_STATE:
        return enemy->secondaryFlagBits.category.sideCategory10_11 < 3
                   ? enemy->manager->opposingSideState->rewardPlayer->initialState[0]
                   : enemy->manager->opposingSideState->rewardPlayer->initialState[1];

    case TH09_ECL_OPERAND_ANGLE_TO_PLAYER:
        return static_cast<int>(reinterpret_cast<PlayerAngleView *>(enemy->manager->sideState->rewardPlayer)->AngleToPoint(
            reinterpret_cast<PlayerAngleFloat3View *>(&enemy->worldPosition)));

    case TH09_ECL_OPERAND_DISTANCE_TO_PLAYER:
    {
        EclOperandFloat3View delta = enemy->manager->sideState->rewardPlayer->position - reinterpret_cast<const EclOperandFloat3View &>(enemy->worldPosition);
        return static_cast<int>(D3DXVec3Length(reinterpret_cast<const D3DXVECTOR3 *>(&delta)));
    }

    default: return rawValue;
    }
}

int *__fastcall ResolveIntLValue(
    EnemyView *enemy,
    int *rawValue,
    unsigned short parameterMask,
    int operandIndex)
{
    if (operandIndex >= 0 && !(parameterMask & (1U << operandIndex)))
        return rawValue;

    switch (*rawValue)
    {
    case TH09_ECL_OPERAND_LOCAL_INT_0: return &enemy->activeContext->intVariables1C[0];
    case TH09_ECL_OPERAND_LOCAL_INT_1: return &enemy->activeContext->intVariables1C[1];
    case TH09_ECL_OPERAND_LOCAL_INT_2: return &enemy->activeContext->intVariables1C[2];
    case TH09_ECL_OPERAND_LOCAL_INT_3: return &enemy->activeContext->intVariables1C[3];
    case TH09_ECL_OPERAND_LOCAL_INT_4: return &enemy->activeContext->intVariables1C[4];
    case TH09_ECL_OPERAND_LOCAL_INT_5: return &enemy->activeContext->intVariables1C[5];
    case TH09_ECL_OPERAND_LOCAL_INT_6: return &enemy->activeContext->intVariables1C[6];
    case TH09_ECL_OPERAND_LOCAL_INT_7: return &enemy->activeContext->intVariables1C[7];

    case TH09_ECL_OPERAND_ENEMY_INT_0: return &enemy->intVariables[0];
    case TH09_ECL_OPERAND_ENEMY_INT_1: return &enemy->intVariables[1];
    case TH09_ECL_OPERAND_ENEMY_INT_2: return &enemy->intVariables[2];
    case TH09_ECL_OPERAND_ENEMY_INT_3: return &enemy->intVariables[3];
    case TH09_ECL_OPERAND_ENEMY_INT_4: return &enemy->intVariables[4];
    case TH09_ECL_OPERAND_ENEMY_INT_5: return &enemy->intVariables[5];
    case TH09_ECL_OPERAND_ENEMY_INT_6: return &enemy->intVariables[6];
    case TH09_ECL_OPERAND_ENEMY_INT_7: return &enemy->intVariables[7];

    case TH09_ECL_OPERAND_CALL_INT_0: return &enemy->activeContext->intVariables74[0];
    case TH09_ECL_OPERAND_CALL_INT_1: return &enemy->activeContext->intVariables74[1];
    case TH09_ECL_OPERAND_CALL_INT_2: return &enemy->activeContext->intVariables74[2];
    case TH09_ECL_OPERAND_CALL_INT_3: return &enemy->activeContext->intVariables74[3];

    case TH09_ECL_OPERAND_EXTRA_INT_0: return &enemy->activeContext->intVariables5C[0];
    case TH09_ECL_OPERAND_EXTRA_INT_1: return &enemy->activeContext->intVariables5C[1];
    case TH09_ECL_OPERAND_EXTRA_INT_2: return &enemy->activeContext->intVariables5C[2];
    case TH09_ECL_OPERAND_EXTRA_INT_3: return &enemy->activeContext->intVariables5C[3];

    case TH09_ECL_OPERAND_DIFFICULTY: return &g_GameManager.difficulty;
    case TH09_ECL_OPERAND_GAME_MANAGER_VALUE_B4: return &g_GameManager.rankLevel;
    case TH09_ECL_OPERAND_BOSS_TIMER: return &enemy->bossTimer.current;
    case TH09_ECL_OPERAND_LIFE: return &enemy->life;
    case TH09_ECL_OPERAND_ITEM_DROP_TYPE: return &enemy->itemDropType;
    case TH09_ECL_OPERAND_ENEMY_VALUE_2E54: return &enemy->score;

    case TH09_ECL_OPERAND_SHARED_INT_0: return &enemy->manager->primaryEclManager.timelineState.sharedInts[0];
    case TH09_ECL_OPERAND_SHARED_INT_1: return &enemy->manager->primaryEclManager.timelineState.sharedInts[1];
    case TH09_ECL_OPERAND_SHARED_INT_2: return &enemy->manager->primaryEclManager.timelineState.sharedInts[2];
    case TH09_ECL_OPERAND_SHARED_INT_3: return &enemy->manager->primaryEclManager.timelineState.sharedInts[3];

    default: return rawValue;
    }
}

float *__fastcall ResolveFloatLValue(
    EnemyView *enemy,
    float *rawValue,
    unsigned short parameterMask,
    int operandIndex)
{
    if (operandIndex >= 0 && !(parameterMask & (1U << operandIndex)))
        return rawValue;

    switch (static_cast<int>(*rawValue))
    {
    case TH09_ECL_OPERAND_LOCAL_FLOAT_0: return &enemy->activeContext->floatVariables3C[0];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_1: return &enemy->activeContext->floatVariables3C[1];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_2: return &enemy->activeContext->floatVariables3C[2];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_3: return &enemy->activeContext->floatVariables3C[3];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_4: return &enemy->activeContext->floatVariables3C[4];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_5: return &enemy->activeContext->floatVariables3C[5];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_6: return &enemy->activeContext->floatVariables3C[6];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_7: return &enemy->activeContext->floatVariables3C[7];

    case TH09_ECL_OPERAND_ENEMY_FLOAT_0: return &enemy->floatVariables[0];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_1: return &enemy->floatVariables[1];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2: return &enemy->floatVariables[2];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_3: return &enemy->floatVariables[3];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_4: return &enemy->floatVariables[4];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_5: return &enemy->floatVariables[5];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_6: return &enemy->floatVariables[6];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_7: return &enemy->floatVariables[7];

    case TH09_ECL_OPERAND_CALL_FLOAT_0: return &enemy->activeContext->floatVariables84[0];
    case TH09_ECL_OPERAND_CALL_FLOAT_1: return &enemy->activeContext->floatVariables84[1];
    case TH09_ECL_OPERAND_CALL_FLOAT_2: return &enemy->activeContext->floatVariables84[2];
    case TH09_ECL_OPERAND_CALL_FLOAT_3: return &enemy->activeContext->floatVariables84[3];

    case TH09_ECL_OPERAND_ENEMY_POSITION_X: return &enemy->position.x;
    case TH09_ECL_OPERAND_ENEMY_POSITION_Y: return &enemy->position.y;
    case TH09_ECL_OPERAND_ENEMY_POSITION_Z: return &enemy->position.z;
    case TH09_ECL_OPERAND_PLAYER_POSITION_X: return &enemy->manager->sideState->rewardPlayer->position.x;
    case TH09_ECL_OPERAND_PLAYER_POSITION_Y: return &enemy->manager->sideState->rewardPlayer->position.y;
    case TH09_ECL_OPERAND_PLAYER_POSITION_Z: return &enemy->manager->sideState->rewardPlayer->position.z;

    case TH09_ECL_OPERAND_EXTRA_FLOAT_0: return &enemy->activeContext->floatVariables6C[0];
    case TH09_ECL_OPERAND_EXTRA_FLOAT_1: return &enemy->activeContext->floatVariables6C[1];

    case TH09_ECL_OPERAND_SHARED_FLOAT_0: return &enemy->manager->primaryEclManager.timelineState.sharedFloats[0];
    case TH09_ECL_OPERAND_SHARED_FLOAT_1: return &enemy->manager->primaryEclManager.timelineState.sharedFloats[1];
    case TH09_ECL_OPERAND_SHARED_FLOAT_2: return &enemy->manager->primaryEclManager.timelineState.sharedFloats[2];
    case TH09_ECL_OPERAND_SHARED_FLOAT_3: return &enemy->manager->primaryEclManager.timelineState.sharedFloats[3];

    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_X: return &enemy->movementOrigin.x;
    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_Y: return &enemy->movementOrigin.y;
    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_Z: return &enemy->movementOrigin.z;

    case TH09_ECL_OPERAND_ENEMY_FLOAT_2E10_0: return &enemy->movementDeltaFloats[0];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2E10_1: return &enemy->movementDeltaFloats[1];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2E10_2: return &enemy->movementDeltaFloats[2];

    case TH09_ECL_OPERAND_MOVEMENT_ANGLE: return &enemy->movementAngle;
    case TH09_ECL_OPERAND_ANGULAR_VELOCITY: return &enemy->angularVelocity;
    case TH09_ECL_OPERAND_SPEED: return &enemy->speed;
    case TH09_ECL_OPERAND_ACCELERATION: return &enemy->acceleration;
    case TH09_ECL_OPERAND_ORBIT_RADIUS: return &enemy->orbitRadius;

    case TH09_ECL_OPERAND_ORBIT_ANGLE: return &enemy->orbitAngle;
    case TH09_ECL_OPERAND_ORBIT_ANGULAR_VELOCITY: return &enemy->orbitAngularVelocity;

    default: return rawValue;
    }
}

} // namespace Th09EclRunControl

float EnemyView::ResolveFloat(float rawValue)
{
    switch (static_cast<int>(rawValue))
    {
    case TH09_ECL_OPERAND_LOCAL_INT_0: return static_cast<float>(this->activeContext->intVariables1C[0]);
    case TH09_ECL_OPERAND_LOCAL_INT_1: return static_cast<float>(this->activeContext->intVariables1C[1]);
    case TH09_ECL_OPERAND_LOCAL_INT_2: return static_cast<float>(this->activeContext->intVariables1C[2]);
    case TH09_ECL_OPERAND_LOCAL_INT_3: return static_cast<float>(this->activeContext->intVariables1C[3]);
    case TH09_ECL_OPERAND_LOCAL_INT_4: return static_cast<float>(this->activeContext->intVariables1C[4]);
    case TH09_ECL_OPERAND_LOCAL_INT_5: return static_cast<float>(this->activeContext->intVariables1C[5]);
    case TH09_ECL_OPERAND_LOCAL_INT_6: return static_cast<float>(this->activeContext->intVariables1C[6]);
    case TH09_ECL_OPERAND_LOCAL_INT_7: return static_cast<float>(this->activeContext->intVariables1C[7]);

    case TH09_ECL_OPERAND_ENEMY_INT_0: return static_cast<float>(this->intVariables[0]);
    case TH09_ECL_OPERAND_ENEMY_INT_1: return static_cast<float>(this->intVariables[1]);
    case TH09_ECL_OPERAND_ENEMY_INT_2: return static_cast<float>(this->intVariables[2]);
    case TH09_ECL_OPERAND_ENEMY_INT_3: return static_cast<float>(this->intVariables[3]);
    case TH09_ECL_OPERAND_ENEMY_INT_4: return static_cast<float>(this->intVariables[4]);
    case TH09_ECL_OPERAND_ENEMY_INT_5: return static_cast<float>(this->intVariables[5]);
    case TH09_ECL_OPERAND_ENEMY_INT_6: return static_cast<float>(this->intVariables[6]);
    case TH09_ECL_OPERAND_ENEMY_INT_7: return static_cast<float>(this->intVariables[7]);

    case TH09_ECL_OPERAND_CALL_INT_0: return static_cast<float>(this->activeContext->intVariables74[0]);
    case TH09_ECL_OPERAND_CALL_INT_1: return static_cast<float>(this->activeContext->intVariables74[1]);
    case TH09_ECL_OPERAND_CALL_INT_2: return static_cast<float>(this->activeContext->intVariables74[2]);
    case TH09_ECL_OPERAND_CALL_INT_3: return static_cast<float>(this->activeContext->intVariables74[3]);

    case TH09_ECL_OPERAND_EXTRA_INT_0: return static_cast<float>(this->activeContext->intVariables5C[0]);
    case TH09_ECL_OPERAND_EXTRA_INT_1: return static_cast<float>(this->activeContext->intVariables5C[1]);
    case TH09_ECL_OPERAND_EXTRA_INT_2: return static_cast<float>(this->activeContext->intVariables5C[2]);
    case TH09_ECL_OPERAND_EXTRA_INT_3: return static_cast<float>(this->activeContext->intVariables5C[3]);

    case TH09_ECL_OPERAND_RANDOM_NONNEGATIVE_INT: return static_cast<float>(Th09EclRunControl::g_ReplayRng.GetRandomU32() & 0x7FFFFFFF);
    case TH09_ECL_OPERAND_RANDOM_UNIT_FLOAT: return Th09EclRunControl::g_ReplayRng.GetRandomF32();
    case TH09_ECL_OPERAND_RANDOM_RAW_INT: return static_cast<float>(static_cast<int>(Th09EclRunControl::g_ReplayRng.GetRandomU32()));
    case TH09_ECL_OPERAND_RANDOM_SIGNED_UNIT_FLOAT: return Th09EclRunControl::g_ReplayRng.GetRandomF32Signed();
    case TH09_ECL_OPERAND_RANDOM_ANGLE: return Th09EclRunControl::g_ReplayRng.GetRandomF32InRange(6.2831855f) - 3.1415927f;

    case TH09_ECL_OPERAND_DIFFICULTY: return static_cast<float>(g_GameManager.difficulty);
    case TH09_ECL_OPERAND_GAME_MANAGER_VALUE_B4: return static_cast<float>(g_GameManager.rankLevel);
    case TH09_ECL_OPERAND_BOSS_TIMER: return static_cast<float>(this->bossTimer.current);
    case TH09_ECL_OPERAND_LIFE: return static_cast<float>(this->life);
    case TH09_ECL_OPERAND_CHARACTER_INDEX: return static_cast<float>(this->manager->sideState->characterId);
    case TH09_ECL_OPERAND_ITEM_DROP_TYPE: return static_cast<float>(this->itemDropType);
    case TH09_ECL_OPERAND_ENEMY_VALUE_2E54: return static_cast<float>(this->score);

    case TH09_ECL_OPERAND_SHARED_INT_0: return static_cast<float>(this->manager->primaryEclManager.timelineState.sharedInts[0]);
    case TH09_ECL_OPERAND_SHARED_INT_1: return static_cast<float>(this->manager->primaryEclManager.timelineState.sharedInts[1]);
    case TH09_ECL_OPERAND_SHARED_INT_2: return static_cast<float>(this->manager->primaryEclManager.timelineState.sharedInts[2]);
    case TH09_ECL_OPERAND_SHARED_INT_3: return static_cast<float>(this->manager->primaryEclManager.timelineState.sharedInts[3]);
    case TH09_ECL_OPERAND_SHARED_FLOAT_0: return this->manager->primaryEclManager.timelineState.sharedFloats[0];
    case TH09_ECL_OPERAND_SHARED_FLOAT_1: return this->manager->primaryEclManager.timelineState.sharedFloats[1];
    case TH09_ECL_OPERAND_SHARED_FLOAT_2: return this->manager->primaryEclManager.timelineState.sharedFloats[2];
    case TH09_ECL_OPERAND_SHARED_FLOAT_3: return this->manager->primaryEclManager.timelineState.sharedFloats[3];

    case TH09_ECL_OPERAND_LOCAL_FLOAT_0: return this->activeContext->floatVariables3C[0];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_1: return this->activeContext->floatVariables3C[1];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_2: return this->activeContext->floatVariables3C[2];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_3: return this->activeContext->floatVariables3C[3];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_4: return this->activeContext->floatVariables3C[4];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_5: return this->activeContext->floatVariables3C[5];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_6: return this->activeContext->floatVariables3C[6];
    case TH09_ECL_OPERAND_LOCAL_FLOAT_7: return this->activeContext->floatVariables3C[7];

    case TH09_ECL_OPERAND_ENEMY_FLOAT_0: return this->floatVariables[0];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_1: return this->floatVariables[1];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2: return this->floatVariables[2];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_3: return this->floatVariables[3];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_4: return this->floatVariables[4];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_5: return this->floatVariables[5];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_6: return this->floatVariables[6];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_7: return this->floatVariables[7];

    case TH09_ECL_OPERAND_CALL_FLOAT_0: return this->activeContext->floatVariables84[0];
    case TH09_ECL_OPERAND_CALL_FLOAT_1: return this->activeContext->floatVariables84[1];
    case TH09_ECL_OPERAND_CALL_FLOAT_2: return this->activeContext->floatVariables84[2];
    case TH09_ECL_OPERAND_CALL_FLOAT_3: return this->activeContext->floatVariables84[3];

    case TH09_ECL_OPERAND_ENEMY_POSITION_X: return this->worldPosition.x;
    case TH09_ECL_OPERAND_ENEMY_POSITION_Y: return this->worldPosition.y;
    case TH09_ECL_OPERAND_ENEMY_POSITION_Z: return this->worldPosition.z;
    case TH09_ECL_OPERAND_PLAYER_POSITION_X: return this->manager->sideState->rewardPlayer->position.x;
    case TH09_ECL_OPERAND_PLAYER_POSITION_Y: return this->manager->sideState->rewardPlayer->position.y;
    case TH09_ECL_OPERAND_PLAYER_POSITION_Z: return this->manager->sideState->rewardPlayer->position.z;

    case TH09_ECL_OPERAND_EXTRA_FLOAT_0: return this->activeContext->floatVariables6C[0];
    case TH09_ECL_OPERAND_EXTRA_FLOAT_1: return this->activeContext->floatVariables6C[1];

    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_X: return this->movementOrigin.x;
    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_Y: return this->movementOrigin.y;
    case TH09_ECL_OPERAND_MOVEMENT_ORIGIN_Z: return this->movementOrigin.z;

    case TH09_ECL_OPERAND_ENEMY_FLOAT_2E10_0: return this->movementDeltaFloats[0];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2E10_1: return this->movementDeltaFloats[1];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2E10_2: return this->movementDeltaFloats[2];

    case TH09_ECL_OPERAND_ENEMY_FLOAT_2DB0_0: return this->displacementFloats[0];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2DB0_1: return this->displacementFloats[1];
    case TH09_ECL_OPERAND_ENEMY_FLOAT_2DB0_2: return this->displacementFloats[2];

    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_0: return static_cast<float>(this->lifeCallbackThresholds[0]);
    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_1: return static_cast<float>(this->lifeCallbackThresholds[1]);
    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_2: return static_cast<float>(this->lifeCallbackThresholds[2]);
    case TH09_ECL_OPERAND_LIFE_CALLBACK_THRESHOLD_3: return static_cast<float>(this->lifeCallbackThresholds[3]);

    case TH09_ECL_OPERAND_ANGLE_TO_PLAYER:
        return reinterpret_cast<PlayerAngleView *>(this->manager->sideState->rewardPlayer)->AngleToPoint(
            reinterpret_cast<PlayerAngleFloat3View *>(&this->worldPosition));

    case TH09_ECL_OPERAND_MOVEMENT_ANGLE: return this->movementAngle;
    case TH09_ECL_OPERAND_ANGULAR_VELOCITY: return this->angularVelocity;
    case TH09_ECL_OPERAND_SPEED: return this->speed;
    case TH09_ECL_OPERAND_ACCELERATION: return this->acceleration;
    case TH09_ECL_OPERAND_ORBIT_RADIUS: return this->orbitRadius;
    case TH09_ECL_OPERAND_ORBIT_ANGLE: return this->orbitAngle;
    case TH09_ECL_OPERAND_ORBIT_ANGULAR_VELOCITY: return this->orbitAngularVelocity;

    case TH09_ECL_OPERAND_OPPOSING_PLAYER_INITIAL_STATE:
    {
        if (this->secondaryFlagBits.category.sideCategory10_11 < 3)
        {
            return static_cast<float>(
                this->manager->opposingSideState->rewardPlayer->initialState[0]);
        }
        return static_cast<float>(
            this->manager->opposingSideState->rewardPlayer->initialState[1]);
    }

    case TH09_ECL_OPERAND_BOSS_SLOT: return static_cast<float>(this->bossSlot);
    case TH09_ECL_OPERAND_LAST_DAMAGE: return static_cast<float>(this->lastDamage);

    case TH09_ECL_OPERAND_DISTANCE_TO_PLAYER:
    {
        EclOperandFloat3View delta = this->manager->sideState->rewardPlayer->position - reinterpret_cast<const EclOperandFloat3View &>(this->worldPosition);
        return D3DXVec3Length(reinterpret_cast<const D3DXVECTOR3 *>(&delta));
    }

    default: return rawValue;
    }
}

#undef TH09_ECL_OPERAND_OPPOSING_PLAYER
#undef TH09_ECL_OPERAND_PLAYER
#undef TH09_ECL_OPERAND_CONTEXT
