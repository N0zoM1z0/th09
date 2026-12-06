#include "PlayerLifecycleView.hpp"
#include "PlayerDirection.hpp"
#include "Float3.hpp"
#include "EffectManager.hpp"
#include "EffectIds.hpp"
#include "GameConfiguration.hpp"
#include "AnmManager.hpp"
#include "AnmVmLifecycle.hpp"
#include "ZunTimer.hpp"
#include "Supervisor.hpp"
#include "GameManagerRuntimeView.hpp"
#include "ReplayInputState.hpp"

#include <stddef.h>

typedef unsigned short u16;

// The Player side-state +0x0C effect owner is the same 0x38-byte
// GameManager side slot used by the lifecycle and death controllers.
typedef char PlayerMovementSideEffectAt0C[
    (offsetof(PlayerSideStateView, effectManager) == 0x0C) ? 1 : -1];
typedef char PlayerMovementSideShotAt20[
    (offsetof(PlayerSideStateView, characterId) == 0x20) ? 1 : -1];

// Consume the actual Player option record at +0x1CEC; do not maintain a
// second unrelated 0x2F4-byte view for the movement interpreter.
typedef char PlayerMovementOptionSizeIs2F4[
    (sizeof(PlayerOptionStateCtorView) == 0x2F4) ? 1 : -1];
// Movement speed/velocity comes from the native Player object, not an
// independent scratch buffer or second layout projection.
typedef char PlayerMovementNativeFieldsAt1CCC[
    (offsetof(PlayerLifecycleView, movement) == 0x1CCC &&
     sizeof(PlayerMovementFields) == 0x20) ? 1 : -1];

typedef char PlayerMovementOptionTimerAt2E0[
    (offsetof(PlayerOptionStateCtorView, timer) == 0x2E0) ? 1 : -1];
typedef char PlayerMovementOptionCallbackAt2EC[
    (offsetof(PlayerOptionStateCtorView, updateCallback) == 0x2EC) ? 1 : -1];

// These existing Player vectors are three consecutive floats. Arithmetic
// uses the implemented Float3 providers without changing Player construction.
typedef char PlayerMovementNativeVectorStorage[
    (sizeof(PlayerPositionView) == sizeof(Float3) &&
     offsetof(PlayerPositionView, x) == offsetof(Float3, x) &&
     offsetof(PlayerPositionView, y) == offsetof(Float3, y) &&
     offsetof(PlayerPositionView, z) == offsetof(Float3, z)) ? 1 : -1];

// Native input bits are shared with the exact keyboard/controller pollers.
// Diagonal masks combine the same cardinal bits, not separate virtual keys.
enum PlayerMovementInputMask
{
    PLAYER_MOVE_FOCUS = 0x0004,
    PLAYER_MOVE_UP = 0x0010,
    PLAYER_MOVE_DOWN = 0x0020,
    PLAYER_MOVE_LEFT = 0x0040,
    PLAYER_MOVE_RIGHT = 0x0080,
    PLAYER_MOVE_UP_LEFT = PLAYER_MOVE_UP | PLAYER_MOVE_LEFT,
    PLAYER_MOVE_DOWN_LEFT = PLAYER_MOVE_DOWN | PLAYER_MOVE_LEFT,
    PLAYER_MOVE_UP_RIGHT = PLAYER_MOVE_UP | PLAYER_MOVE_RIGHT,
    PLAYER_MOVE_DOWN_RIGHT = PLAYER_MOVE_DOWN | PLAYER_MOVE_RIGHT
};

// Actual playfield bounds are four fields within the exact GameManager
// coordinate initializer owner, not four independent retail globals.
typedef char PlayerMovementPlayfieldMinXAt360[
    (offsetof(AsciiGameManagerView, playfieldMinX) == 0x360) ? 1 : -1];
typedef char PlayerMovementPlayfieldMinYAt364[
    (offsetof(AsciiGameManagerView, playfieldMinY) == 0x364) ? 1 : -1];
typedef char PlayerMovementPlayfieldWidthAt368[
    (offsetof(AsciiGameManagerView, playfieldClampWidth) == 0x368) ? 1 : -1];
typedef char PlayerMovementPlayfieldHeightAt36C[
    (offsetof(AsciiGameManagerView, playfieldClampHeight) == 0x36C) ? 1 : -1];
int g_PlayerFocusEffectIds[16] = {
    10, 16, 17, 18, 26, 24, 27, 25,
    28, 29, 30, 31, 32, 33, 36, 37
};
extern AnmManager *g_AnmManager;

int PlayerLifecycleView::UpdateMovementAndOptions()
{
    PlayerLifecycleView *player = this;
    // Keep the native reference for the vertical X87 add only: VC7.1's
    // operand schedule there changes if this is rewritten as a direct member.
    PlayerMovementFields &runtime = player->movement;
    float horizontalSpeed = 0.0f;
    float verticalSpeed = 0.0f;

    if (player->header.state84 == 0)
        return 0;

    const int inputSide = player->sideIndex;
    ReplayInputState *input = &g_ReplayInputStates[inputSide];

    if (input->IsHeld(PLAYER_MOVE_UP_LEFT) == PLAYER_MOVE_UP_LEFT)
        player->movementDirection = 5;
    else if (input->IsHeld(PLAYER_MOVE_DOWN_LEFT) == PLAYER_MOVE_DOWN_LEFT)
        player->movementDirection = 7;
    else if (input->IsHeld(PLAYER_MOVE_UP_RIGHT) == PLAYER_MOVE_UP_RIGHT)
        player->movementDirection = 6;
    else if (input->IsHeld(PLAYER_MOVE_DOWN_RIGHT) == PLAYER_MOVE_DOWN_RIGHT)
        player->movementDirection = 8;
    else if (input->IsHeld(PLAYER_MOVE_DOWN))
        player->movementDirection = 2;
    else if (input->IsHeld(PLAYER_MOVE_UP))
        player->movementDirection = 1;
    else if (input->IsHeld(PLAYER_MOVE_LEFT))
        player->movementDirection = 3;
    else if (input->IsHeld(PLAYER_MOVE_RIGHT))
        player->movementDirection = 4;
    else
        player->movementDirection = 0;

    // Read the live configuration and side after the directional input calls.
    // The configuration pointer belongs to GameManager at +0xE8.
    int focused;
    if (g_GameManager.configuration->sideFocusMode[player->sideIndex] == 1)
        // Retail rereads the input record here instead of reusing input.
        focused = g_ReplayInputStates[inputSide].auxiliary2A >= 8;
    else
        focused = input->IsHeld(PLAYER_MOVE_FOCUS) != 0;

    player->flagBits.focusState =
        static_cast<unsigned int>(focused);



    if (player->flagBits.focusState != 0)
    {
        if (player->focusEffect == NULL)
        {
            EffectFloat3 *effectPosition =
                reinterpret_cast<EffectFloat3 *>(&player->position);
            // Preserve the first call's side argument before evaluating its
            // manager receiver. The second call still reloads the side slot.
            int spawnSide = player->sideIndex;
            player->focusEffect =
                player->sideState->effectManager->SpawnEffectInFixedSlot(
                    TH09_EFFECT_PLAYER_FOCUS_RING,
                    effectPosition,
                    spawnSide,
                    static_cast<unsigned int>(-1));
            player->secondaryEffect =
                player->sideState->effectManager->SpawnEffectInFixedSlot(
                    // Index the native focus-effect table with the live
                    // shot type, without adding a new range clamp.
                    g_PlayerFocusEffectIds[static_cast<unsigned int>(
                        player->sideState->characterId)],
                    effectPosition,
                    static_cast<int>(
                        static_cast<unsigned int>(player->sideIndex) + 2u),
                    static_cast<unsigned int>(-1));
        }

        switch (player->movementDirection)
        {
        case PLAYER_DIR_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 0.0f;
            horizontalSpeed = sht->focusedAxisSpeed;
            break;
        }
        case PLAYER_DIR_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 3.1415927f;
            horizontalSpeed = -sht->focusedAxisSpeed;
            break;
        }
        case PLAYER_DIR_UP:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = -1.5707964f;
            verticalSpeed = -sht->focusedAxisSpeed;
            break;
        }
        case PLAYER_DIR_DOWN:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 1.5707964f;
            verticalSpeed = sht->focusedAxisSpeed;
            break;
        }
        case PLAYER_DIR_UP_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = -2.3561945f;
            horizontalSpeed = -sht->focusedDiagonalSpeed;
            verticalSpeed = horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 2.3561945f;
            verticalSpeed = sht->focusedDiagonalSpeed;
            horizontalSpeed = -verticalSpeed;
            break;
        }
        case PLAYER_DIR_UP_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = -0.7853982f;
            horizontalSpeed = sht->focusedDiagonalSpeed;
            verticalSpeed = -horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 0.7853982f;
            horizontalSpeed = sht->focusedDiagonalSpeed;
            verticalSpeed = horizontalSpeed;
            break;
        }
        default:
            break;
        }
    }
    else
    {
        if (player->focusEffect != NULL)
        {
            player->focusEffect->vms->SetInterrupt(1);
            player->focusEffect = NULL;
            player->secondaryEffect->active = 0;
            player->secondaryEffect = NULL;
        }

        switch (player->movementDirection)
        {
        case PLAYER_DIR_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 0.0f;
            horizontalSpeed = sht->normalAxisSpeed;
            break;
        }
        case PLAYER_DIR_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 3.1415927f;
            horizontalSpeed = -sht->normalAxisSpeed;
            break;
        }
        case PLAYER_DIR_UP:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = -1.5707964f;
            verticalSpeed = -sht->normalAxisSpeed;
            break;
        }
        case PLAYER_DIR_DOWN:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 1.5707964f;
            verticalSpeed = sht->normalAxisSpeed;
            break;
        }
        case PLAYER_DIR_UP_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = -2.3561945f;
            horizontalSpeed = -sht->normalDiagonalSpeed;
            verticalSpeed = horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 2.3561945f;
            verticalSpeed = sht->normalDiagonalSpeed;
            horizontalSpeed = -verticalSpeed;
            break;
        }
        case PLAYER_DIR_UP_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = -0.7853982f;
            horizontalSpeed = sht->normalDiagonalSpeed;
            verticalSpeed = -horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movement.movementAngle = 0.7853982f;
            horizontalSpeed = sht->normalDiagonalSpeed;
            verticalSpeed = horizontalSpeed;
            break;
        }
        default:
            break;
        }
    }

    horizontalSpeed =
        player->movement.speedMultiplier2 *
        player->movement.speedMultiplier0 *
        horizontalSpeed;
    verticalSpeed =
        player->movement.speedMultiplier3 *
        player->movement.speedMultiplier1 *
        verticalSpeed;

    // The second transition group reloads the ANM owner after the first call.
    if (horizontalSpeed < 0.0f && player->horizontalSpeed >= 0.0f)
        player->header.anmFile->SetAndExecuteScriptIdx(
            &player->mainVm, 1);
    else if (horizontalSpeed == 0.0f && player->horizontalSpeed < 0.0f)
        player->header.anmFile->SetAndExecuteScriptIdx(
            &player->mainVm, 2);

    if (horizontalSpeed > 0.0f && player->horizontalSpeed <= 0.0f)
        player->header.anmFile->SetAndExecuteScriptIdx(
            &player->mainVm, 3);
    else if (horizontalSpeed == 0.0f && player->horizontalSpeed > 0.0f)
        player->header.anmFile->SetAndExecuteScriptIdx(
            &player->mainVm, 4);

    player->horizontalSpeed = horizontalSpeed;
    player->verticalSpeed = verticalSpeed;

    player->movement.velocity.x =
        horizontalSpeed * g_Supervisor.framerateMultiplier;
    player->movement.velocity.y =
        verticalSpeed * g_Supervisor.framerateMultiplier;

    // Keep retail's separate exact operator float*() call at this site,
    // but name the genuine Player position's x/y members instead of
    // indexing past the first float subobject through that returned pointer.
    float *positionWords = player->position;
    PlayerPositionView &position = *reinterpret_cast<PlayerPositionView *>(positionWords);
    position.x += player->movement.velocity.x;
    position.y += runtime.velocity.y;

    if (position.x < g_GameManager.playfieldMinX)
        position.x = g_GameManager.playfieldMinX;
    else if (position.x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
        position.x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;

    if (position.y < g_GameManager.playfieldMinY)
        position.y = g_GameManager.playfieldMinY;
    else if (position.y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
        position.y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;

    const Float3 &positionVector =
        reinterpret_cast<const Float3 &>(player->position);

    reinterpret_cast<Float3 &>(player->collisionBoundsMin) =
        positionVector - reinterpret_cast<const Float3 &>(player->hurtboxHalfSize);
    reinterpret_cast<Float3 &>(player->collisionBoundsMax) =
        positionVector + reinterpret_cast<const Float3 &>(player->hurtboxHalfSize);
    reinterpret_cast<Float3 &>(player->grazeBoundsMin) =
        positionVector - reinterpret_cast<const Float3 &>(player->grazeHalfSize);
    reinterpret_cast<Float3 &>(player->grazeBoundsMax) =
        positionVector + reinterpret_cast<const Float3 &>(player->grazeHalfSize);
    reinterpret_cast<Float3 &>(player->itemBoundsMin) =
        positionVector - reinterpret_cast<const Float3 &>(player->itemCollectionHalfSize);
    reinterpret_cast<Float3 &>(player->itemBoundsMax) =
        positionVector + reinterpret_cast<const Float3 &>(player->itemCollectionHalfSize);

    enum
    {
        OptionCount = sizeof(player->optionStates) / sizeof(player->optionStates[0]),
        PositionHistoryLast = sizeof(player->positionHistory) /
                              sizeof(player->positionHistory[0]) - 1
    };
    PlayerOptionStateCtorView *option = player->optionStates;
    // Advance through the true 0x2F4-byte native option records.
    for (int optionCount = OptionCount; optionCount != 0; --optionCount,
         ++option)
    {
        if (option->updateCallback != NULL)
        {
            option->updateCallback(player, option);
            g_AnmManager->ExecuteScript(
                &option->vm);
            option->timer++;
        }
    }

    if (verticalSpeed != 0.0f || horizontalSpeed != 0.0f)
    {
        for (int historyIndex = PositionHistoryLast; historyIndex > 0; --historyIndex)
            player->positionHistory[historyIndex] = player->positionHistory[historyIndex - 1];
        player->positionHistory[0] =
            *reinterpret_cast<PlayerConstructedVector3View *>(&player->position);
    }

    return 0;
}
