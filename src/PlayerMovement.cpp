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
    (offsetof(PlayerLifecycleView, movementFields1CCC) == 0x1CCC &&
     sizeof(PlayerMovementFields) == 0x20) ? 1 : -1];

typedef char PlayerMovementOptionTimerAt2E0[
    (offsetof(PlayerOptionStateCtorView, timer2E0) == 0x2E0) ? 1 : -1];
typedef char PlayerMovementOptionCallbackAt2EC[
    (offsetof(PlayerOptionStateCtorView, updateCallback2EC) == 0x2EC) ? 1 : -1];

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
    PlayerMovementFields &runtime = player->movementFields1CCC;
    float horizontalSpeed = 0.0f;
    float verticalSpeed = 0.0f;

    if (player->header24.state84 == 0)
        return 0;

    const int inputSide = player->sideIndex;
    ReplayInputState *input = &g_ReplayInputStates[inputSide];

    if (input->IsHeld(PLAYER_MOVE_UP_LEFT) == PLAYER_MOVE_UP_LEFT)
        player->movementDirection30358 = 5;
    else if (input->IsHeld(PLAYER_MOVE_DOWN_LEFT) == PLAYER_MOVE_DOWN_LEFT)
        player->movementDirection30358 = 7;
    else if (input->IsHeld(PLAYER_MOVE_UP_RIGHT) == PLAYER_MOVE_UP_RIGHT)
        player->movementDirection30358 = 6;
    else if (input->IsHeld(PLAYER_MOVE_DOWN_RIGHT) == PLAYER_MOVE_DOWN_RIGHT)
        player->movementDirection30358 = 8;
    else if (input->IsHeld(PLAYER_MOVE_DOWN))
        player->movementDirection30358 = 2;
    else if (input->IsHeld(PLAYER_MOVE_UP))
        player->movementDirection30358 = 1;
    else if (input->IsHeld(PLAYER_MOVE_LEFT))
        player->movementDirection30358 = 3;
    else if (input->IsHeld(PLAYER_MOVE_RIGHT))
        player->movementDirection30358 = 4;
    else
        player->movementDirection30358 = 0;

    // Read the live configuration and side after the directional input calls.
    // The configuration pointer belongs to GameManager at +0xE8.
    int focused;
    if (g_GameManager.configuration->sideFocusMode[player->sideIndex] == 1)
        // Retail rereads the input record here instead of reusing input.
        focused = g_ReplayInputStates[inputSide].auxiliary2A >= 8;
    else
        focused = input->IsHeld(PLAYER_MOVE_FOCUS) != 0;

    player->flagBits1B80.focusState00_01 =
        static_cast<unsigned int>(focused);



    if (player->flagBits1B80.focusState00_01 != 0)
    {
        if (player->focusEffect364 == NULL)
        {
            EffectFloat3 *effectPosition =
                reinterpret_cast<EffectFloat3 *>(&player->position1B88);
            // Preserve the first call's side argument before evaluating its
            // manager receiver. The second call still reloads the side slot.
            int spawnSide = player->sideIndex;
            player->focusEffect364 =
                player->sideState->effectManager->SpawnEffectInFixedSlot(
                    TH09_EFFECT_PLAYER_FOCUS_RING,
                    effectPosition,
                    spawnSide,
                    static_cast<unsigned int>(-1));
            player->secondaryEffect368 =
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

        switch (player->movementDirection30358)
        {
        case PLAYER_DIR_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 0.0f;
            horizontalSpeed = sht->focusedAxisSpeed18;
            break;
        }
        case PLAYER_DIR_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 3.1415927f;
            horizontalSpeed = -sht->focusedAxisSpeed18;
            break;
        }
        case PLAYER_DIR_UP:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = -1.5707964f;
            verticalSpeed = -sht->focusedAxisSpeed18;
            break;
        }
        case PLAYER_DIR_DOWN:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 1.5707964f;
            verticalSpeed = sht->focusedAxisSpeed18;
            break;
        }
        case PLAYER_DIR_UP_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = -2.3561945f;
            horizontalSpeed = -sht->focusedDiagonalSpeed20;
            verticalSpeed = horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 2.3561945f;
            verticalSpeed = sht->focusedDiagonalSpeed20;
            horizontalSpeed = -verticalSpeed;
            break;
        }
        case PLAYER_DIR_UP_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = -0.7853982f;
            horizontalSpeed = sht->focusedDiagonalSpeed20;
            verticalSpeed = -horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 0.7853982f;
            horizontalSpeed = sht->focusedDiagonalSpeed20;
            verticalSpeed = horizontalSpeed;
            break;
        }
        default:
            break;
        }
    }
    else
    {
        if (player->focusEffect364 != NULL)
        {
            player->focusEffect364->vms->SetInterrupt(1);
            player->focusEffect364 = NULL;
            player->secondaryEffect368->active = 0;
            player->secondaryEffect368 = NULL;
        }

        switch (player->movementDirection30358)
        {
        case PLAYER_DIR_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 0.0f;
            horizontalSpeed = sht->normalAxisSpeed14;
            break;
        }
        case PLAYER_DIR_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 3.1415927f;
            horizontalSpeed = -sht->normalAxisSpeed14;
            break;
        }
        case PLAYER_DIR_UP:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = -1.5707964f;
            verticalSpeed = -sht->normalAxisSpeed14;
            break;
        }
        case PLAYER_DIR_DOWN:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 1.5707964f;
            verticalSpeed = sht->normalAxisSpeed14;
            break;
        }
        case PLAYER_DIR_UP_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = -2.3561945f;
            horizontalSpeed = -sht->normalDiagonalSpeed1C;
            verticalSpeed = horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_LEFT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 2.3561945f;
            verticalSpeed = sht->normalDiagonalSpeed1C;
            horizontalSpeed = -verticalSpeed;
            break;
        }
        case PLAYER_DIR_UP_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = -0.7853982f;
            horizontalSpeed = sht->normalDiagonalSpeed1C;
            verticalSpeed = -horizontalSpeed;
            break;
        }
        case PLAYER_DIR_DOWN_RIGHT:
        {
            PlayerShtFileView *sht = player->primaryShtFile;
            player->movementFields1CCC.movementAngle1CD8 = 0.7853982f;
            horizontalSpeed = sht->normalDiagonalSpeed1C;
            verticalSpeed = horizontalSpeed;
            break;
        }
        default:
            break;
        }
    }

    horizontalSpeed =
        player->movementFields1CCC.speedMultiplier1CE4 *
        player->movementFields1CCC.speedMultiplier1CDC *
        horizontalSpeed;
    verticalSpeed =
        player->movementFields1CCC.speedMultiplier1CE8 *
        player->movementFields1CCC.speedMultiplier1CE0 *
        verticalSpeed;

    // The second transition group reloads the ANM owner after the first call.
    if (horizontalSpeed < 0.0f && player->horizontalSpeed3035C >= 0.0f)
        player->header24.anmFile98->SetAndExecuteScriptIdx(
            &player->mainVm, 1);
    else if (horizontalSpeed == 0.0f && player->horizontalSpeed3035C < 0.0f)
        player->header24.anmFile98->SetAndExecuteScriptIdx(
            &player->mainVm, 2);

    if (horizontalSpeed > 0.0f && player->horizontalSpeed3035C <= 0.0f)
        player->header24.anmFile98->SetAndExecuteScriptIdx(
            &player->mainVm, 3);
    else if (horizontalSpeed == 0.0f && player->horizontalSpeed3035C > 0.0f)
        player->header24.anmFile98->SetAndExecuteScriptIdx(
            &player->mainVm, 4);

    player->horizontalSpeed3035C = horizontalSpeed;
    player->verticalSpeed30360 = verticalSpeed;

    player->movementFields1CCC.velocity1CCC.x =
        horizontalSpeed * g_Supervisor.framerateMultiplier;
    player->movementFields1CCC.velocity1CCC.y =
        verticalSpeed * g_Supervisor.framerateMultiplier;

    // Keep retail's separate exact operator float*() call at this site,
    // but name the genuine Player position's x/y members instead of
    // indexing past the first float subobject through that returned pointer.
    float *positionWords = player->position1B88;
    PlayerPositionView &position = *reinterpret_cast<PlayerPositionView *>(positionWords);
    position.x += player->movementFields1CCC.velocity1CCC.x;
    position.y += runtime.velocity1CCC.y;

    if (position.x < g_GameManager.playfieldMinX)
        position.x = g_GameManager.playfieldMinX;
    else if (position.x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
        position.x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;

    if (position.y < g_GameManager.playfieldMinY)
        position.y = g_GameManager.playfieldMinY;
    else if (position.y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
        position.y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;

    const Float3 &positionVector =
        reinterpret_cast<const Float3 &>(player->position1B88);

    reinterpret_cast<Float3 &>(player->collisionBoundsMin1C60) =
        positionVector - reinterpret_cast<const Float3 &>(player->hurtboxHalfSize);
    reinterpret_cast<Float3 &>(player->collisionBoundsMax1C6C) =
        positionVector + reinterpret_cast<const Float3 &>(player->hurtboxHalfSize);
    reinterpret_cast<Float3 &>(player->grazeBoundsMin1C78) =
        positionVector - reinterpret_cast<const Float3 &>(player->grazeHalfSize);
    reinterpret_cast<Float3 &>(player->grazeBoundsMax1C84) =
        positionVector + reinterpret_cast<const Float3 &>(player->grazeHalfSize);
    reinterpret_cast<Float3 &>(player->unknownBoundsMin1C90) =
        positionVector - reinterpret_cast<const Float3 &>(player->itemCollectionHalfSize);
    reinterpret_cast<Float3 &>(player->unknownBoundsMax1C9C) =
        positionVector + reinterpret_cast<const Float3 &>(player->itemCollectionHalfSize);

    enum
    {
        OptionCount = sizeof(player->optionStates) / sizeof(player->optionStates[0]),
        PositionHistoryLast = sizeof(player->positions1BA0) /
                              sizeof(player->positions1BA0[0]) - 1
    };
    PlayerOptionStateCtorView *option = player->optionStates;
    // Advance through the true 0x2F4-byte native option records.
    for (int optionCount = OptionCount; optionCount != 0; --optionCount,
         ++option)
    {
        if (option->updateCallback2EC != NULL)
        {
            option->updateCallback2EC(player, option);
            g_AnmManager->ExecuteScript(
                &option->vm00);
            option->timer2E0++;
        }
    }

    if (verticalSpeed != 0.0f || horizontalSpeed != 0.0f)
    {
        for (int historyIndex = PositionHistoryLast; historyIndex > 0; --historyIndex)
            player->positions1BA0[historyIndex] = player->positions1BA0[historyIndex - 1];
        player->positions1BA0[0] =
            *reinterpret_cast<PlayerConstructedVector3View *>(&player->position1B88);
    }

    return 0;
}
