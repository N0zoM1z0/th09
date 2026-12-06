#include "EclManager.hpp"
#include "SoundIds.hpp"
#include "ExAttackType8GameManagerView.hpp"
#include "GameManagerRuntimeView.hpp"
#include <string.h>
#include <d3dx8math.h>

// --- Merged from src/EclManager.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Includes the Cirno-Labs/th09 d7653152-adapted Type14/22 draw owner;
// original MIT portions retain their grant in LICENSE. See THIRD_PARTY_NOTICES.md.
#include "EclRunLate.inl"


// The SDK coordinate conversion and native Enemy position share one storage ABI.
typedef char EclSdkPositionStorageMatchesNative[
    (sizeof(D3DXVECTOR3) == sizeof(EnemyFloat3) && sizeof(EnemyFloat3) == 12 &&
     offsetof(D3DXVECTOR3, x) == offsetof(EnemyFloat3, x) &&
     offsetof(D3DXVECTOR3, y) == offsetof(EnemyFloat3, y) &&
     offsetof(D3DXVECTOR3, z) == offsetof(EnemyFloat3, z)) ? 1 : -1];

static void EnemyPostEclUpdateMovement(Enemy *enemy);
static void EnemyPostEclUpdateShotAndAnm(Enemy *enemy);

// Maintained non-exact reconstruction of the complete TH09 v1.50a enemy ECL
// interpreter owner at 0x004086C0.  The six lexical fragments preserve the
// target's single 187-way switch and its shared control-flow labels.  Names
// below describe target-observed helper roles; their independent source and
// exact calling conventions remain separate reconstruction work.

namespace Th09EclRunControl
{

static int PopContext(Enemy *enemy)
{
    // The original DEC WORD wraps the native signed call-stack depth at 16 bits.
    enemy->activeCallDepth = static_cast<short>(
        static_cast<unsigned short>(enemy->activeCallDepth) - 1u);
    if (enemy->activeCallDepth < 0)
    {
        // Child ordinal subtraction is the original i386 native DWORD decrement.
        int childIndex = static_cast<int>(
            static_cast<unsigned int>(enemy->activeContext->contextOrdinal) - 1u);
        // Retail addresses child slots using the signed ordinal as a native
        // 32-bit 4-byte stride and rereads each original lvalue on demand.
        if (Th09EclRunState::ChildSlotRef(enemy, childIndex) != NULL)
            g_ZunMemory.Free(Th09EclRunState::ChildSlotRef(enemy, childIndex));
        Th09EclRunState::ChildSlotRef(enemy, childIndex) = NULL;
        enemy->activeCallStack = enemy->mainCallStack;
        enemy->activeContext = &enemy->mainContext;
        enemy->activeCallDepth = enemy->mainCallDepth;
        return 1;
    }
    // The active stack already points to native 0x22C-byte context records;
    // the signed depth selects one real element without a new range gate.
    *enemy->activeContext =
        enemy->activeCallStack[enemy->activeCallDepth];
    return 0;
}

} // namespace Th09EclRunControl

namespace Th09EclRunMovement
{
// Movement opcodes read the instruction's trailing four-byte wire words.
// The encoded instruction length, not a fabricated fixed array extent,
// determines which operands each opcode actually uses.
static void SetPrimaryAnmScripts(
    Enemy *enemy,
    EclInstruction *,
    int script0,
    int script1,
    int script2,
    int script3,
    int script4,
    int specialScript)
{
    EnemyMovementView *view = View(enemy);
    view->idleInitialAnm = static_cast<short>(script0);
    view->moveLeftAnm = static_cast<short>(script1);
    view->moveRightAnm = static_cast<short>(script2);
    view->idleFromLeftAnm = static_cast<short>(script3);
    view->idleFromRightAnm = static_cast<short>(script4);
    view->specialAnmScript = static_cast<short>(specialScript);
    view->anmDirection = -1;
}

static void ConfigurePolarMotion(
    Enemy *enemy,
    EclInstruction *instruction)
{
    EnemyMovementView *view = View(enemy);
    float angle = Th09EclRunControl::AddNormalizeAngle(
        Th09EclRunControl::ReadFloat(enemy, instruction, 2), 0.0f);

    view->movementDelta.x =
        Th09EclRunControl::Cos(angle) *
        Th09EclRunControl::ReadFloat(enemy, instruction, 3) *
        Th09EclRunControl::ReadInt(enemy, instruction, 0);
    view->movementDelta.y =
        Th09EclRunControl::Sin(angle) *
        Th09EclRunControl::ReadFloat(enemy, instruction, 3) *
        Th09EclRunControl::ReadInt(enemy, instruction, 0);
    view->movementDelta.z = 0.0f;
    view->movementOrigin = view->worldPosition;

    int duration = Th09EclRunControl::ReadInt(enemy, instruction, 0);
    view->movementDuration = duration;
    view->movementTimer = duration;
    const int easing = Th09EclRunControl::ReadInt(enemy, instruction, 1);
    view->primaryFlagBits.movementEasing11_13 = easing;
    view->primaryFlagBits.movementMode09_10 = 2;
    if (view->primaryFlagBits.mirrorMovementX15 != 0)
        view->movementDelta.x = -view->movementDelta.x;
}

static void ConfigureRelativeMotion(
    Enemy *enemy,
    EclInstruction *instruction)
{
    EnemyMovementView *view = View(enemy);
    EnemyFloat3 target;
    target.x = Th09EclRunControl::ReadFloat(enemy, instruction, 2);
    target.y = Th09EclRunControl::ReadFloat(enemy, instruction, 3);
    target.z = 0.0f;

    *reinterpret_cast<Float3 *>(&view->movementDelta) =
        *reinterpret_cast<Float3 *>(&target) -
        *reinterpret_cast<Float3 *>(&view->worldPosition);
    view->movementOrigin = view->position;

    int duration = Th09EclRunControl::ReadInt(enemy, instruction, 0);
    view->movementDuration = duration;
    view->movementTimer = duration;
    const int easing = Th09EclRunControl::ReadInt(enemy, instruction, 1);
    view->primaryFlagBits.movementEasing11_13 = easing;
    view->primaryFlagBits.movementMode09_10 = 2;

    *reinterpret_cast<Float3 *>(&view->velocity) =
        Float3(0.0f, 0.0f, 0.0f);
    if (view->primaryFlagBits.mirrorMovementX15 != 0)
        view->movementDelta.x = -view->movementDelta.x;
}

static void StartTimedPolarDisplacement(
    Enemy *enemy,
    EclInstruction *instruction,
    float angle)
{
    EnemyMovementView *view = enemy;
    // These operands belong to the variable-length instruction wire tail.
    const Th09EclWireArgument *const wireArgs = instruction->arguments;
    float (*cosineOperation)(float) = ::cosf;
    float (*sineOperation)(float) = ::sinf;

    view->movementDelta.x =
        cosineOperation(angle) *
        ((instruction->parameterMask & 4U)
             ? enemy->ResolveFloat(wireArgs[2].real)
             : wireArgs[2].real) *
        ((instruction->parameterMask & 1U)
             ? Th09EclRunControl::ResolveInt(enemy, wireArgs[0].integer)
             : wireArgs[0].integer);
    view->movementDelta.y =
        sineOperation(angle) *
        ((instruction->parameterMask & 4U)
             ? enemy->ResolveFloat(wireArgs[2].real)
             : wireArgs[2].real) *
        ((instruction->parameterMask & 1U)
             ? Th09EclRunControl::ResolveInt(enemy, wireArgs[0].integer)
             : wireArgs[0].integer);
    view->movementDelta.z = 0.0f;
    view->movementOrigin = view->worldPosition;

    int duration = ((instruction->parameterMask & 1U)
             ? Th09EclRunControl::ResolveInt(enemy, wireArgs[0].integer)
             : wireArgs[0].integer);
    view->movementDuration = duration;
    view->movementTimer = duration;
    const int easing = ((instruction->parameterMask & 2U)
             ? Th09EclRunControl::ResolveInt(enemy, wireArgs[1].integer)
             : wireArgs[1].integer);
    view->primaryFlagBits.movementEasing11_13 = easing;
    view->primaryFlagBits.movementMode09_10 = 2;
}

static void BeginBoundaryAwareMove(
    Enemy *enemy,
    EclInstruction *instruction)
{
    EnemyMovementView *view = View(enemy);
    EnemyRewardPlayerView *player = Player(enemy);
    float angle;
    if (player->position.x < view->position.x)
        angle = Th09EclRunControl::AddNormalizeAngle(
            Th09EclRunControl::g_ReplayRng.GetRandomF32InRange(1.5707964f) +
                2.3561945f,
            0.0f);
    else
        angle = Th09EclRunControl::g_ReplayRng.GetRandomF32InRange(1.5707964f) -
                0.78539819f;

    // Retain the original independent Float3::operator float*() call.
    // The result addresses the genuine 12-byte Enemy position, whose
    // x/y members must be read as one Float3, not as a guessed float array
    // extending beyond the first member subobject.
    float *positionWords =
        reinterpret_cast<Float3 *>(&view->position)->operator float *();
    const Float3 &position = *reinterpret_cast<const Float3 *>(positionWords);

    if (position.x < view->movementLowerBounds.x + 96.0f)
    {
        if (angle > 1.5707964f)
            angle = 3.1415927f - angle;
        else if (angle < -1.5707964f)
            angle = -3.1415927f - angle;
    }
    if (position.x > view->movementUpperBounds.x - 96.0f)
    {
        if (angle < 1.5707964f && angle >= 0.0f)
            angle = 3.1415927f - view->movementAngle;
        else if (angle > -1.5707964f && angle <= 0.0f)
            angle = -3.1415927f - angle;
    }
    if (position.y < view->movementLowerBounds.y + 48.0f &&
        angle < 0.0f)
        angle = -angle;
    if (position.y > view->movementUpperBounds.y - 48.0f &&
        angle > 0.0f)
        angle = -angle;

    if (Th09EclRunControl::ReadInt(enemy, instruction, 0) <= 0)
    {
        view->movementAngle = angle;
        view->speed =
            Th09EclRunControl::ReadFloat(enemy, instruction, 2);
        view->primaryFlagBits.movementMode09_10 = 1;
        view->movementDuration = 0;
        view->movementTimer = 0;
    }
    else
    {
        StartTimedPolarDisplacement(enemy, instruction, angle);
    }
}

} // namespace Th09EclRunMovement

namespace Th09EclRunLate
{

// Preserve the out-of-line calls while sharing this carrier with RunEcl.
#pragma inline_depth(0)
static void MoveRandomBiased(
    Enemy *enemy,
    EclInstruction *instruction)
{
    Th09EclRunMovement::EnemyMovementView *view =
        enemy;
    // These operands belong to the variable-length instruction wire tail.
    const Th09EclWireArgument *const wireArgs = instruction->arguments;
    float angle;

    if (Th09EclRunControl::g_ReplayRng.GetRandomU32InRange(4) != 0)
    {
        if (enemy->manager->sideState->rewardPlayer->position.x < view->position.x)
        {
            if (view->position.x -
                    enemy->manager->sideState->rewardPlayer->position.x <
                enemy->manager->sideState->rewardPlayer->position.x +
                    384.0f - view->position.x)
            {
                angle = Th09EclRunControl::AddNormalizeAngle(
                    Th09EclRunControl::g_ReplayRng.GetRandomF32InRange(1.5707964f) +
                        2.3561945f,
                    0.0f);
            }
            else
            {
                angle = Th09EclRunControl::AddNormalizeAngle(
                    Th09EclRunControl::g_ReplayRng.GetRandomF32InRange(1.5707964f) -
                        0.78539819f,
                    0.0f);
            }
        }
        else
        {
            if (enemy->manager->sideState->rewardPlayer->position.x -
                    view->position.x <
                view->position.x -
                    (enemy->manager->sideState->rewardPlayer->position.x -
                     384.0f))
            {
                angle =
                    Th09EclRunControl::g_ReplayRng.GetRandomF32InRange(1.5707964f) -
                    0.78539819f;
            }
            else
            {
                angle = Th09EclRunControl::AddNormalizeAngle(
                    Th09EclRunControl::g_ReplayRng.GetRandomF32InRange(1.5707964f) +
                        2.3561945f,
                    0.0f);
            }
        }
    }
    else
    {
        angle =
            Th09EclRunControl::g_ReplayRng.GetRandomF32SignedInRange(3.1415927f);
    }

    if (reinterpret_cast<D3DXVECTOR3 &>(view->position)[1] <
            view->movementLowerBounds.y + 48.0f && angle < 0.0f)
        angle = -angle;
    if (reinterpret_cast<D3DXVECTOR3 &>(view->position)[1] >
            view->movementUpperBounds.y - 48.0f && angle > 0.0f)
        angle = -angle;

    if (((instruction->parameterMask & 1U)
             ? Th09EclRunControl::ResolveInt(enemy, wireArgs[0].integer)
             : wireArgs[0].integer) <= 0)
    {
        view->movementAngle = angle;
        view->speed =
            ((instruction->parameterMask & 4U)
             ? enemy->ResolveFloat(wireArgs[2].real)
             : wireArgs[2].real);
        view->primaryFlagBits.movementMode09_10 = 1;
        view->movementDuration = 0;
        view->movementTimer = 0;
    }
    else
    {
        Th09EclRunMovement::StartTimedPolarDisplacement(
            enemy, instruction, angle);
    }
}
#pragma inline_depth()


} // namespace Th09EclRunLate

namespace Th09EclRunMovement
{

static void SetExtraAnmScript(
    Enemy *enemy,
    EclInstruction *instruction)
{
    // Retail ECL takes the signed VM slot word without a bounds check and
    // scales it as a native DWORD from the actual secondary-VM storage.
    int unusedIndex = Th09EclRunControl::ReadInt(enemy, instruction, 0);
    int script = Th09EclRunControl::ReadInt(enemy, instruction, 1);

    if (script >= 0)
    {
        if (enemy->primaryFlagBits.alternateAnmBank31 != 0)
        {
            reinterpret_cast<AnmLoaded *>(AlternateAnm(enemy))->
                SetAndExecuteScriptIdx(
                    &Th09EclRunState::SecondaryVm(
                        enemy, Th09EclRunControl::ReadInt(enemy, instruction, 0)),
                    Th09EclRunControl::ReadInt(enemy, instruction, 1));
        }
        else
        {
            reinterpret_cast<AnmLoaded *>(PrimaryAnm(enemy))->
                SetAndExecuteScriptIdx(
                    &Th09EclRunState::SecondaryVm(
                        enemy, Th09EclRunControl::ReadInt(enemy, instruction, 0)),
                    Th09EclRunControl::ReadInt(enemy, instruction, 1));
        }
    }
    else
    {
        Th09EclRunState::SecondaryVm(
            enemy, Th09EclRunControl::ReadInt(enemy, instruction, 0)).scriptIndex = -1;
    }
    (void)unusedIndex;
}

} // namespace Th09EclRunMovement

namespace Th09EclRunControl
{

static EclInstruction *CompareOperands(
    Enemy *enemy,
    EclInstruction *instruction)
{
    short opcode = static_cast<short>(instruction->opcode);
    switch (opcode)
    {
    case TH09_ECL_OPCODE_JUMP_IF_INT_EQUAL:
        if (ReadInt(enemy, instruction, 0) == ReadInt(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_FLOAT_EQUAL:
        if (ReadFloat(enemy, instruction, 0) == ReadFloat(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_INT_NOT_EQUAL:
        if (ReadInt(enemy, instruction, 0) != ReadInt(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_FLOAT_NOT_EQUAL:
        if (ReadFloat(enemy, instruction, 0) != ReadFloat(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_INT_LESS:
        if (ReadInt(enemy, instruction, 0) < ReadInt(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_FLOAT_LESS:
        if (ReadFloat(enemy, instruction, 0) < ReadFloat(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_INT_LESS_EQUAL:
        if (ReadInt(enemy, instruction, 0) <= ReadInt(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_FLOAT_LESS_EQUAL:
        if (ReadFloat(enemy, instruction, 0) <= ReadFloat(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_INT_GREATER:
        if (ReadInt(enemy, instruction, 0) > ReadInt(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_FLOAT_GREATER:
        if (ReadFloat(enemy, instruction, 0) > ReadFloat(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_INT_GREATER_EQUAL:
        if (ReadInt(enemy, instruction, 0) >= ReadInt(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    case TH09_ECL_OPCODE_JUMP_IF_FLOAT_GREATER_EQUAL:
        if (ReadFloat(enemy, instruction, 0) >= ReadFloat(enemy, instruction, 1))
            goto comparison_succeeded;
        return NULL;
    default:
        return NULL;
    }

comparison_succeeded:
    enemy->activeContext->time.current =
        RawInt(instruction, 2);
    // The ECL jump displacement is signed, but the target i386 ADD wraps
    // the instruction address as a native 32-bit word (including back-jumps).
    return reinterpret_cast<EclInstruction *>(
        reinterpret_cast<unsigned char *>(instruction) +
        static_cast<unsigned int>(RawInt(instruction, 3)));
}

static void ApplyInterpolationOperation(
    Enemy *enemy,
    EclInstruction *instruction)
{
    float delta = ReadFloat(enemy, instruction, 1) -
                  ReadFloat(enemy, instruction, 2);
    *WriteFloat(enemy, instruction, 0) =
        delta * ReadFloat(enemy, instruction, 3) +
        ReadFloat(enemy, instruction, 2);
}

// The ECL context owns eight native 0x30-byte interpolation records;
// insertion and RunEcl walk the same actual contiguous slot array.
static void InstallInterpolationSlot(
    Enemy *enemy,
    EclInstruction *instruction)
{
    EclInterpolationSlot *slot =
        enemy->activeContext->interpolationSlots;
    for (int index = 0; index < TH09_ECL_INTERPOLATION_SLOT_COUNT;
         ++index, ++slot)
    {
        if (slot->callback != NULL &&
            slot->affectedVariable != RawFloat(instruction, 0))
            continue;

        slot->timer = 0;
        slot->affectedVariable = RawFloat(instruction, 0);
        slot->duration = ReadInt(enemy, instruction, 1);
        slot->callbackIndex = ReadInt(enemy, instruction, 2);
        slot->easing = ReadInt(enemy, instruction, 3);
        // The native eight-element EX interpolation callback table is
        // indexed by the live callback index, with no new bounds gate.
        slot->callback =
            g_EclInterpolationCallbacks[static_cast<unsigned int>(slot->callbackIndex)];
        slot->parameters[0] =
            ReadFloat(enemy, instruction, 4);
        slot->parameters[1] =
            ReadFloat(enemy, instruction, 5);
        slot->parameters[2] =
            ReadFloat(enemy, instruction, 6);
        slot->parameters[3] =
            ReadFloat(enemy, instruction, 7);
        break;
    }
}

static void CallSubroutine(
    Enemy *enemy,
    EclInstruction *instruction,
    int rawSubroutineId)
{
    enemy->activeContext->currentInstruction =
        reinterpret_cast<EclInstruction *>(
            reinterpret_cast<unsigned char *>(instruction) +
            static_cast<unsigned int>(static_cast<short>(instruction->nextOffset)));

    if (enemy->primaryFlagBits.callStackDisabled23 == 0)
        enemy->activeCallStack[enemy->activeCallDepth] =
            *enemy->activeContext;

    enemy->activeContext->selectedManager->InitializeSubroutine(
            enemy->activeContext,
            static_cast<short>(rawSubroutineId));

    memcpy(&enemy->activeContext->intVariables74[0],
           &enemy->activeContext->selectedManager->timelineState.sharedInts[0],
           0x20);

    if (enemy->primaryFlagBits.callStackDisabled23 == 0 &&
        enemy->activeCallDepth < TH09_ECL_MAIN_CALL_STACK_CAPACITY - 1)
        enemy->activeCallDepth = static_cast<short>(
            static_cast<unsigned short>(enemy->activeCallDepth) + 1u);
}

} // namespace Th09EclRunControl

int EclManager::RunEcl(Enemy *enemy)
{
    EclContext *savedMainContext;
    EclContext *savedMainCallStack;
    EclInstruction *instruction;
    Th09EclRunState::ChildEclBlock *child;
    EclInterpolationSlot *slot;
    Float3 *position;
    Float3 *positionOffset;
    EnemyEclExInstruction perFrameCallback;
    Th09EclInterpolationCallback interpolationCallback;
    unsigned int executionMask;
    unsigned int affectedVariableBits;
    int childIndex;
    int interpolationIndex;
    int positionInterpolated;
    int lhsInt;
    float progress;
    float inverseProgress;
    float deltaX;
    float deltaY;

    savedMainCallStack = enemy->mainCallStack;
    enemy->activeCallStack = savedMainCallStack;
    savedMainContext = &enemy->mainContext;
    enemy->activeContext = savedMainContext;
    childIndex = -1;
    enemy->activeCallDepth = enemy->mainCallDepth;

th09_ecl_restart_context:
    instruction = enemy->activeContext->currentInstruction;
    if (enemy->pendingSubroutineId >= 0)
        goto th09_ecl_enter_pending_subroutine;
    positionOffset = reinterpret_cast<Float3 *>(&enemy->positionOffset);
    position = reinterpret_cast<Float3 *>(&enemy->position);
    goto th09_ecl_instruction_loop;

th09_ecl_enter_pending_subroutine:
    enemy->activeContext->currentInstruction =
        reinterpret_cast<EclInstruction *>(
            reinterpret_cast<unsigned char *>(instruction) +
            static_cast<unsigned int>(static_cast<short>(instruction->nextOffset)));

    if (enemy->primaryFlagBits.callStackDisabled23 == 0)
    {
        memcpy(
            &enemy->activeCallStack[enemy->activeCallDepth],
            savedMainContext,
            sizeof(EclContext));
    }

    enemy->manager->primaryEclManager.InitializeSubroutine(
        savedMainContext,
        // Read the signed pending slot as a native 0x02-byte stride from the
        // actual Enemy subroutine table, without an array-bounds guard.
        Th09EclRunState::SubroutineSlot(
            enemy, enemy->pendingSubroutineId));
    if (enemy->activeCallDepth <
        TH09_ECL_MAIN_CALL_STACK_CAPACITY - 1)
    {
        enemy->activeCallDepth = static_cast<short>(
            static_cast<unsigned short>(enemy->activeCallDepth) + 1u);
    }
    enemy->pendingSubroutineId = -1;
    goto th09_ecl_restart_context;

th09_ecl_instruction_loop:
    reinterpret_cast<Float3 &>(enemy->worldPosition) = *position + *positionOffset;

    for (;;)
    {
        Th09EclTimerStorageView *secondaryTimer =
            &enemy->activeContext->secondaryTime;
        if (static_cast<int>(*secondaryTimer) > 0)
        {
            (*secondaryTimer)--;
            enemy->activeContext->time--;
            break;
        }

        // Bind the time field for the immediate by-value comparison.
        const int &instructionTime = instruction->time;
        EclContext *comparisonContext =
            enemy->activeContext;
        if (comparisonContext->time == instructionTime)
        {
            executionMask = g_GameManager.instructionMask |
                            enemy->difficultyOverride;
            if ((instruction->difficultyMask & executionMask) != executionMask)
                goto th09_ecl_advance_instruction;

#define TH09_ECL_RUN_SHARED_SWITCH
            switch (instruction->opcode)
            {
#define context (enemy->activeContext)
#define TH09_ECL_RUN_CONTROL_BODY
#include "EclRunControl.inl"
#undef TH09_ECL_RUN_CONTROL_BODY
#undef context
#define TH09_ECL_RUN_MOVEMENT_BODY
#include "EclRunMovement.inl"
#undef TH09_ECL_RUN_MOVEMENT_BODY
#define TH09_ECL_RUN_REMOTE_BODY
#include "EclRunRemote.inl"
#undef TH09_ECL_RUN_REMOTE_BODY
#define TH09_ECL_RUN_BULLET_BODY
#include "EclRunBullet.inl"
#undef TH09_ECL_RUN_BULLET_BODY
#define TH09_ECL_RUN_STATE_BODY
#include "EclRunState.inl"
#undef TH09_ECL_RUN_STATE_BODY
#define TH09_ECL_RUN_LATE_BODY
#include "EclRunLate.inl"
#undef TH09_ECL_RUN_LATE_BODY
            default:
                break;
            }
#undef TH09_ECL_RUN_SHARED_SWITCH

th09_ecl_advance_instruction:
            instruction = reinterpret_cast<EclInstruction *>(
                reinterpret_cast<unsigned char *>(instruction) +
                static_cast<unsigned int>(static_cast<short>(instruction->nextOffset)));

th09_ecl_redispatch_instruction:
            goto th09_ecl_instruction_loop;
        }

        break;
    }

th09_ecl_after_dispatch:
    if (enemy->life > 0)
    {
        perFrameCallback =
            reinterpret_cast<EnemyEclCallbackContextView *>(
                enemy->activeContext)->callback014;
        slot = &enemy->activeContext->interpolationSlots[0];

        positionInterpolated = false;
        Float3 positionBeforeCallbacks = *position;

        if (perFrameCallback != NULL)
        {
            perFrameCallback(
                enemy,
                reinterpret_cast<EnemyEclCallbackContextView *>(
                    enemy->activeContext)->instruction018);
        }

        for (interpolationIndex = TH09_ECL_INTERPOLATION_SLOT_COUNT;
             interpolationIndex > 0;
             --interpolationIndex, ++slot)
        {
            if (slot->callback == NULL)
                continue;

            slot->timer += g_GameManager.speed;
            if (slot->timer >= slot->duration)
                slot->timer = slot->duration;

            progress = static_cast<float>(slot->timer) / slot->duration;
            switch (slot->easing)
            {
            case 1:
                progress = progress * progress;
                break;
            case 2:
                progress = progress * progress * progress;
                break;
            case 3:
                progress = progress * progress * progress * progress;
                break;
            case 4:
                inverseProgress = 1.0f - progress;
                progress = 1.0f - inverseProgress * inverseProgress;
                break;
            case 5:
                inverseProgress = 1.0f - progress;
                progress = 1.0f -
                    inverseProgress * inverseProgress * inverseProgress;
                break;
            case 6:
                inverseProgress = 1.0f - progress;
                progress = 1.0f -
                    inverseProgress * inverseProgress *
                    inverseProgress * inverseProgress;
                break;
            default:
                break;
            }
            interpolationCallback = slot->callback;
            interpolationCallback(enemy, slot, progress);

            if (slot->timer >= slot->duration)
                slot->callback = NULL;

            affectedVariableBits =
                *reinterpret_cast<unsigned int *>(&slot->affectedVariable);
            if (affectedVariableBits == 0x461CE800U ||
                affectedVariableBits == 0x461CEC00U ||
                affectedVariableBits == 0x461CF000U)
            {
                positionInterpolated = true;
            }
        }

        if (positionInterpolated)
        {
            deltaX = position->x - positionBeforeCallbacks.x;
            enemy->velocity.x = deltaX;
            deltaY =
                enemy->position.y - positionBeforeCallbacks.y;
            enemy->velocity.y = deltaY;
            enemy->movementAngle =
                Th09EclRunControl::VectorAngle(deltaY, deltaX);
            position->x = positionBeforeCallbacks.x;
            position->y = positionBeforeCallbacks.y;
            position->z = positionBeforeCallbacks.z;
        }
    }

    if (childIndex == -1)
    {
        enemy->mainCallDepth = enemy->activeCallDepth;
    }
    else
    {
        child = reinterpret_cast<Th09EclRunState::ChildEclBlock *>(
            Th09EclRunState::ChildSlotRef(enemy, childIndex));
        child->callStackDepth06 = enemy->activeCallDepth;
    }

    enemy->activeContext->currentInstruction = instruction;
    enemy->activeContext->time += g_GameManager.speed;

th09_ecl_select_next_context:
    // The child iterator starts from an original DWORD increment; all child
    // block reads use the same live Enemy allocation as PopContext.
    for (int next = static_cast<int>(static_cast<unsigned int>(childIndex) + 1u);
         next < TH09_ECL_CHILD_CONTEXT_COUNT;
         ++next)
    {
        if (Th09EclRunState::ChildSlotRef(enemy, next) != NULL)
        {
            child = reinterpret_cast<Th09EclRunState::ChildEclBlock *>(
                Th09EclRunState::ChildSlotRef(enemy, next));
            enemy->activeCallStack = child->callStack0234;
            enemy->activeContext = &child->context08;
            instruction = enemy->activeContext->currentInstruction;
            enemy->activeContext->contextOrdinal = static_cast<int>(static_cast<unsigned int>(next) + 1u);
            enemy->activeCallDepth = child->callStackDepth06;
            childIndex = next;
            goto th09_ecl_instruction_loop;
        }
    }

    enemy->activeCallStack = savedMainCallStack;
    enemy->activeContext = savedMainContext;
    EnemyPostEclUpdateMovement(enemy);
    EnemyPostEclUpdateShotAndAnm(enemy);
    return 0;
}

// These lexical groups preserve the reviewed VC7.1 compiler context;
// their unique original translation-unit partition remains unknown.
#include "EclPostRuntime.inl"
#include "ExAttackInitType8.inl"
#include "ExAttackUpdateType8Type9.inl"
#include "ExAttackUpdateType11Type12.inl"

#include "ExAttackUpdateType7.inl"

#include "ExAttackUpdateType21.inl"

#include "ExAttackInitType19.inl"
#include "ExAttackInitType21.inl"
#include "ExAttackUpdateType19.inl"

// Genuine co-visible consumers preserve each reviewed original owner.
// The unique original TU partition remains unknown. Keep operator+= in its
// independent Float3 TU: exposing it here changes the exact trail owners.
#include "Float3Core.inl"
#include "ZunTimerHasTickedEvery.inl"
#include "EnemyManagerCore.inl"
#include "PlayerPositionCallback30404Type11.inl"
#include "PlayerPositionCallback30404Type4Type8.inl"
#include "EffectType34Family.inl"

#include "EffectPolarScale.inl"
#include "EffectRingFamily.inl"
#include "EffectInitializeOrientedOffset.inl"
#include "EffectRadialFanFamily.inl"
#include "EffectType16Family.inl"

#include "EffectDoubleFanFamily.inl"

#include "EffectFanVariants.inl"
#include "EffectFanFinalCallbacks.inl"

#include "EffectDrawType29.inl"

#include "ExAttackDrawType14Type22.inl"

// --- Merged from src/EclInitializeSubroutine.cpp ---

#include "EclRunState.inl"

// The relocated runtime subroutine table uses native 32-bit pointer
// addresses even when a script supplies an extreme signed short index.
int EclManager::InitializeSubroutine(
    EclContext *context, short subroutineId)
{
    if (subroutineId >= 0)
    {
        context->currentInstruction =
            *reinterpret_cast<EclInstruction *const *>(
                reinterpret_cast<unsigned int>(subroutineTable) +
                static_cast<unsigned int>(static_cast<int>(subroutineId)) *
                sizeof(subroutineTable[0]));
        context->time = 0;
        context->secondaryTime = 0;
        context->subroutineId = subroutineId;
        context->selectedManager = this;
    }
    return 0;
}
