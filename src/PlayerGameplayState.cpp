#include "GameManagerRuntimeView.hpp"
#include "PlayerLifecycleView.hpp"
#include "PlayerPatternConfig.hpp"
#include "PlayerDirection.hpp"
#include "FrontSide.hpp"
#include "RngRuntimeLeaves.hpp"
#include "ReplayInputState.hpp"
#include "FrontFactoryConstructView.hpp"
#include "ZunTimer.hpp"

#include <stddef.h>
#include <string.h>

// The selector uses the same physical 0x4ACE0C RNG allocation as the
// other Player and replay owners, not a private game-pattern RNG record.
extern RngRuntimeView g_ReplayRng;
// This 0x4A7E4C word is published here and consumed by Player::EnterDeathState.

// Maintained natural reconstruction of the Player gameplay-pattern owner at
// 0x004049A0.  Exact identifier spelling remains unknown; the exact OnUpdate
// caller already names this receiver seam PlayerUpdateSelectorState and passes
// Player +0x24 in ECX.  Private views below preserve only target-observed
// geometry and leave the small leaf owners independent.

namespace
{

// The gameplay selector's mutable pattern state occupies the real
// PlayerHeaderStateView::unknown0C[0x50] window, not a second header object.
struct PlayerGameplayStateFields
{
    int crossedThreshold0C;
    int recentPatterns10[8];
    int recentPatternFlags30[8];
    int retryCooldown50;
    int currentPattern54;
    float distanceThreshold58;
};
typedef char PlayerGameplayStateNativeWindow[
    (sizeof(PlayerGameplayStateFields) == 0x50 &&
     offsetof(PlayerHeaderStateView, unknown0C) == 0x0C &&
     offsetof(PlayerGameplayStateFields, crossedThreshold0C) == 0x00 &&
     offsetof(PlayerGameplayStateFields, recentPatterns10) == 0x04 &&
     offsetof(PlayerGameplayStateFields, recentPatternFlags30) == 0x24 &&
     offsetof(PlayerGameplayStateFields, retryCooldown50) == 0x44 &&
     offsetof(PlayerGameplayStateFields, currentPattern54) == 0x48 &&
     offsetof(PlayerGameplayStateFields, distanceThreshold58) == 0x4C &&
     offsetof(PlayerHeaderStateView, timer5C) == 0x5C &&
     offsetof(PlayerHeaderStateView, timer68) == 0x68 &&
     offsetof(PlayerHeaderStateView, flags74) == 0x74 &&
     offsetof(PlayerHeaderStateView, selfLink78) == 0x78)
        ? 1 : -1];

// The original global at 0x4ACE18 is the actual three-slot ReplayInputState
// array, not a second Player protocol allocation. These native history
// words are the same +0x2C/+0x32/+0x34 words the selector manipulates.
typedef char PlayerSelectorNativeReplayProtocolOffsets[
    (sizeof(ReplayInputState) == 0x8E &&
     offsetof(ReplayInputState, historyCurrent) == 0x2C &&
     offsetof(ReplayInputState, historyPressed) == 0x32 &&
     offsetof(ReplayInputState, historyReleased) == 0x34) ? 1 : -1];

// The exact direction-offset resolver at 0x404710 belongs to the
// existing native PlayerLifecycleView, without an added wrapper allocation
// or a zero-offset derived class. Its nonvirtual thiscall ABI is unchanged.

// The exact Player selector and 1,900-byte Player movement use identical
// native +0x360..+0x36C GameManager playfield words. A separate ResetView
// projection is not needed for the selector's original 38 global call sites.
typedef char PlayerSelectorNativePlayfieldBounds[
    (sizeof(AsciiGameManagerView) == 0x390 &&
     offsetof(AsciiGameManagerView, playfieldMinX) == 0x360 &&
     offsetof(AsciiGameManagerView, playfieldMinY) == 0x364 &&
     offsetof(AsciiGameManagerView, playfieldClampWidth) == 0x368 &&
     offsetof(AsciiGameManagerView, playfieldClampHeight) == 0x36C) ? 1 : -1];

// The original Player selector's offset resolver traverses the same native
// PlayerLifecycleView as the 1,900-byte movement boss.  Its scale dwords and
// SHT receiver are independently pinned by both source consumers.
typedef char PlayerPatternNativeMovementAndShtOffsets[
    (offsetof(PlayerLifecycleView, movementFields1CCC) +
         offsetof(PlayerMovementFields, speedMultiplier1CDC) == 0x1CDC &&
     offsetof(PlayerLifecycleView, movementFields1CCC) +
         offsetof(PlayerMovementFields, speedMultiplier1CE8) == 0x1CE8 &&
     offsetof(PlayerLifecycleView, primaryShtFile) == 0x30338) ? 1 : -1];

} // namespace

float *PlayerLifecycleView::ResolvePatternOffset(
    int pattern,
    int alternate,
    float *offsetX,
    float *offsetY)
{
    PlayerLifecycleView *player =
        static_cast<PlayerLifecycleView *>(this);

    *offsetY = 0.0f;
    *offsetX = 0.0f;

    if (alternate)
    {
        switch (pattern)
        {
        case PLAYER_DIR_RIGHT:
            *offsetX = player->primaryShtFile->focusedAxisSpeed18;
            break;
        case PLAYER_DIR_LEFT:
            *offsetX = -player->primaryShtFile->focusedAxisSpeed18;
            break;
        case PLAYER_DIR_UP:
            *offsetY = -player->primaryShtFile->focusedAxisSpeed18;
            break;
        case PLAYER_DIR_DOWN:
            *offsetY = player->primaryShtFile->focusedAxisSpeed18;
            break;
        case PLAYER_DIR_UP_LEFT:
            *offsetX = -player->primaryShtFile->focusedDiagonalSpeed20;
            *offsetY = *offsetX;
            break;
        case PLAYER_DIR_DOWN_LEFT:
            *offsetY = player->primaryShtFile->focusedDiagonalSpeed20;
            *offsetX = -*offsetY;
            break;
        case PLAYER_DIR_UP_RIGHT:
            *offsetX = player->primaryShtFile->focusedDiagonalSpeed20;
            *offsetY = -*offsetX;
            break;
        case PLAYER_DIR_DOWN_RIGHT:
            *offsetX = player->primaryShtFile->focusedDiagonalSpeed20;
            *offsetY = *offsetX;
            break;
        default:
            break;
        }
    }
    else
    {
        switch (pattern)
        {
        case PLAYER_DIR_RIGHT:
            *offsetX = player->primaryShtFile->normalAxisSpeed14;
            break;
        case PLAYER_DIR_LEFT:
            *offsetX = -player->primaryShtFile->normalAxisSpeed14;
            break;
        case PLAYER_DIR_UP:
            *offsetY = -player->primaryShtFile->normalAxisSpeed14;
            break;
        case PLAYER_DIR_DOWN:
            *offsetY = player->primaryShtFile->normalAxisSpeed14;
            break;
        case PLAYER_DIR_UP_LEFT:
            *offsetX = -player->primaryShtFile->normalDiagonalSpeed1C;
            *offsetY = *offsetX;
            break;
        case PLAYER_DIR_DOWN_LEFT:
            *offsetY = player->primaryShtFile->normalDiagonalSpeed1C;
            *offsetX = -*offsetY;
            break;
        case PLAYER_DIR_UP_RIGHT:
            *offsetX = player->primaryShtFile->normalDiagonalSpeed1C;
            *offsetY = -*offsetX;
            break;
        case PLAYER_DIR_DOWN_RIGHT:
            *offsetX = player->primaryShtFile->normalDiagonalSpeed1C;
            *offsetY = *offsetX;
            break;
        default:
            break;
        }
    }

    *offsetX =
        player->movementFields1CCC.speedMultiplier1CE4 *
        player->movementFields1CCC.speedMultiplier1CDC *
        *offsetX;
    *offsetY =
        player->movementFields1CCC.speedMultiplier1CE8 *
        player->movementFields1CCC.speedMultiplier1CE0 *
        *offsetY;
    return offsetY;
}

PlayerPatternConfig g_PlayerPatternConfigs[71] = {
    {   0,   0,   0,   0,   5,  10,   3 },
    {   0,   0,   0,   0,   6,  10,   3 },
    {   0,   0,   0,   0,   7,  15,   3 },
    {   0,   0,   0,   0,   8,  15,   3 },
    {   0,   0,   0,   0,   9,  15,   3 },
    {   0,   0,  10,   0,  10,  10,   3 },
    {   0,   0,  10,   0,  10,  10,   3 },
    {   0,   0,  10,   0,  10,  15,   3 },
    {   0,   0,  10,   0,  15,  15,   3 },
    {   0,   0,  10,   0,  15,  20,   3 },
    {  10,   5,  10,   5,  10,  10,   2 },
    {  10,   5,  10,   5,  10,  10,   2 },
    {  10,   5,  10,   5,  10,  15,   2 },
    {  10,   5,  10,   5,  15,  15,   2 },
    {  10,   5,  10,   5,  15,  20,   2 },
    {  10,   5,  15,   5,  10,  10,   2 },
    {  10,   5,  15,   5,  10,  10,   2 },
    {  10,   5,  15,   5,  10,  15,   2 },
    {  10,   5,  15,   5,  15,  15,   2 },
    {  10,   5,  15,   5,  15,  20,   2 },
    {  15,  10,  20,  25,  10,  20,   1 },
    {  15,  10,  20,  30,  10,  20,   1 },
    {  15,  10,  20,  30,  10,  25,   1 },
    {  15,  10,  20,  30,  15,  25,   1 },
    {  15,  10,  20,  30,  15,  30,   1 },
    {  20,  10,  20,  25,  10,  20,   1 },
    {  20,  10,  20,  30,  10,  20,   1 },
    {  20,  10,  20,  30,  10,  25,   1 },
    {  20,  10,  20,  30,  15,  25,   1 },
    {  20,  10,  20,  30,  15,  30,   1 },
    {  20,  15,  30,  25,  10,  20,   0 },
    {  20,  15,  30,  30,  10,  20,   0 },
    {  20,  15,  30,  30,  10,  25,   0 },
    {  20,  15,  30,  30,  15,  25,   0 },
    {  20,  15,  30,  30,  15,  30,   0 },
    {  20,  15,  30,  25,  20,  20,   0 },
    {  20,  15,  30,  30,  20,  20,   0 },
    {  20,  15,  30,  30,  20,  25,   0 },
    {  20,  15,  30,  30,  25,  25,   0 },
    {  20,  15,  30,  30,  25,  30,   0 },
    {  30,  20,  50,  25,  10,  20,   0 },
    {  30,  20,  50,  30,  10,  20,   0 },
    {  30,  20,  50,  30,  10,  25,   0 },
    {  30,  20,  50,  30,  10,  25,   0 },
    {  30,  20,  50,  30,  10,  30,   0 },
    {  30,  20,  60,  25,  10,  20,   0 },
    {  30,  20,  60,  30,  10,  20,   0 },
    {  30,  20,  60,  30,  10,  25,   0 },
    {  30,  20,  60,  30,  10,  25,   0 },
    {  30,  20,  60,  30,  10,  30,   0 },
    {  40,  20,  60,  25,  10,  20,   0 },
    {  40,  20,  60,  30,  10,  20,   0 },
    {  40,  20,  70,  30,  10,  20,   0 },
    {  40,  20,  70,  30,  10,  20,   0 },
    {  40,  20,  70,  30,  10,  20,   0 },
    {  50,  20,  80,  25,  10,  20,   0 },
    {  50,  20,  90,  30,  10,  20,   0 },
    {  50,  20, 100,  30,  10,  20,   0 },
    {  50,  20, 110,  30,  10,  20,   0 },
    {  50,  20, 120,  30,  10,  20,   0 },
    { 9999999, 9999999, 9999999, 9999999, 9999999, 9999999, 0 },
    {  20,  30,  20,  20,  20,   0,   0 },
    {  20,  30,  22,  20,  20,   0,   0 },
    {  20,  30,  24,  23,  20,   0,   0 },
    {  25,  30,  26,  23,  25,   0,   0 },
    {  40,  30,  28,  25,  25,   0,   0 },
    {  45,  30,  40,  25,  10,   0,   0 },
    {  50,  30,  45,  10,  10,   0,   0 },
    {  60,  30,  50,  10,  10,   0,   0 },
    {  70,  30,  55,  10,  15,   0,   0 },
    {  70,  30, 120,  10,  15,   0,   0 },
};

namespace {

int g_PlayerPatternGrid[12][10] = {
    { 0, 0, 4, 6, 8, 1, 5, 3, 7, 2 },
    { 0, 0, 1, 6, 5, 4, 3, 8, 7, 2 },
    { 0, 0, 1, 5, 6, 3, 4, 7, 8, 2 },
    { 0, 0, 3, 5, 7, 1, 6, 4, 8, 2 },
    { 0, 0, 4, 8, 6, 2, 7, 3, 5, 1 },
    { 0, 0, 4, 3, 2, 8, 7, 6, 5, 1 },
    { 0, 0, 3, 4, 2, 7, 8, 5, 6, 1 },
    { 0, 0, 3, 7, 5, 2, 8, 4, 6, 1 },
    { 0, 0, 4, 8, 8, 2, 7, 3, 7, 2 },
    { 0, 0, 4, 3, 2, 8, 7, 8, 7, 2 },
    { 0, 0, 3, 4, 2, 7, 8, 7, 8, 2 },
    { 0, 0, 3, 7, 7, 2, 8, 4, 8, 2 },
};
int g_PlayerPatternFlags[10] = {
    0x00, 0x10, 0x20, 0x40, 0x80, 0x50, 0x90, 0x60, 0xA0, 0x00,
};
int g_PlayerPatternAlternates[18] = {
    0, 3, 4, 2, 2, 6, 5, 8, 7,
    0, 4, 3, 1, 1, 7, 8, 5, 6,
};






} // namespace

#include "EnemyManager.hpp"
#include "PlayerCollisionRegionCreate.hpp"

// The selector, Enemy calc, and ECL interpreter consume the same allocation.
// Native side +0x10 is already a typed EnemyManager pointer, and each enemy
// pointer is an element of that manager's real enemy pool.  This is not a
// new Player-facing copy of the 0x2AC450-byte manager.
typedef char PlayerSelectorNativeEnemyOwnerFields[
    (offsetof(PlayerSideStateView, enemyManager) == 0x10 &&
     offsetof(EnemyManagerView, activeEnemyCount2AC3AC) == 0x2AC3AC &&
     offsetof(EnemyManagerView, rewardEnemyCount2AC3B8) == 0x2AC3B8 &&
     offsetof(EnemyManagerView, priorityEnemy2AC444) == 0x2AC444 &&
     offsetof(EnemyManagerView, firstActiveEnemy2AC448) == 0x2AC448 &&
     offsetof(EnemyView, position2D74) == 0x2D74 &&
     offsetof(EnemyView, secondaryFlags3380) == 0x3380 &&
     offsetof(PlayerLifecycleView, targetOverride30F64) == 0x30F64) ? 1 : -1];
// EnemyFloat3 and PlayerPositionView are separate C++ types with the same
// proven 0x0C XYZ layout. Copy the physical vector bytes without type-punning.
typedef char PlayerSelectorNativeEnemyXYZWindow[
    (sizeof(EnemyFloat3) == sizeof(PlayerPositionView) &&
     sizeof(PlayerPositionView) == 0x0C &&
     offsetof(EnemyFloat3, x) == offsetof(PlayerPositionView, x) &&
     offsetof(EnemyFloat3, y) == offsetof(PlayerPositionView, y) &&
     offsetof(EnemyFloat3, z) == offsetof(PlayerPositionView, z)) ? 1 : -1];

// The opposing Player's published reward timer is the native Player owner
// at +0x30410 + 0x3C. The +0xC110 collision count is the same active region
// pool used by the separately recovered collision-region producer.
typedef char PlayerSelectorNativeOpponentAndCollisionCounters[
    (offsetof(PlayerLifecycleView, ownerState30410) +
         offsetof(PlayerOwnerStateView, activeFrameCounter3C) == 0x3044C &&
     offsetof(PlayerCollisionRegionCreateView, activeCountC110) == 0xC110) ? 1 : -1];

// Retail pattern, input and history indices are native Win32 DWORD byte
// addresses over the actual globals / 0x8E-byte replay input records.
// These are lvalues, not copies or bounded shadow tables.
// Original pattern data and replay input are the shared native arrays
// already declared above. Their original slot and row widths are retained.

// The three constructed collision half-size records and the three radius
// words belong to the actual local arrays below. Each is indexed directly.

void __fastcall PlayerUpdateSelectorState(void *state)
{
    PlayerHeaderStateView *header =
        static_cast<PlayerHeaderStateView *>(state);
    PlayerGameplayStateFields &patternState =
        *reinterpret_cast<PlayerGameplayStateFields *>(&header->unknown0C[0]);
    int selectedPattern = 0;
    int alternate = 0;
    PlayerConstructedVector3View constructedHalfSizes[3];
    memset(
        &g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex],
        0,
        0x58);
    PlayerPositionView *halfSizes =
        reinterpret_cast<PlayerPositionView *>(constructedHalfSizes);
    // The third collision radius is implicitly zero-initialized.
    float radii[3] = {48.0f, 16.0f};
    int halfSizeIndex = 0;
    // All collision probes reuse these genuine output workspaces.
    float offsetX;
    float offsetY;
    PlayerPositionView candidate;

    if (g_GameManager.frontFactory->transitionVmCount1095C != 0 ||
        g_GameManager.frontFactory->IsBlocked())
        return;

    // Preserve the initial receiver across the mode and timer calls.
    PlayerLifecycleView *initialPlayer = static_cast<PlayerLifecycleView *>(header->selfLink78);
    PlayerPatternConfig *config =
        &g_PlayerPatternConfigs[initialPlayer->sideState->selectedParameter];
    if (g_GameManager.IsGameMode1())
    {
        // Configured interval frames are a live signed DWORD; original
        // gameplay uses native i386 multiply/subtract wrap before sending
        // its signed remaining-frame value to the front display.
        int openingTime = static_cast<int>(header->timer5C);
        initialPlayer->opponentState->frontSide->SetTimingDigits(
            static_cast<int>(
                static_cast<unsigned int>(config->openingShort08) * 60u -
                static_cast<unsigned int>(openingTime)));
    }

    if ((header->flags74 & 1U) == 0)
    {
        if ((static_cast<PlayerLifecycleView *>(header->selfLink78)->sideState->flags & 1U) == 0 &&
            static_cast<PlayerLifecycleView *>(header->selfLink78)->opponentState->playerLifecycle->ownerState30410.activeFrameCounter3C <= 360)
            header->timer5C++;

        PlayerLifecycleView *phasePlayer = static_cast<PlayerLifecycleView *>(header->selfLink78);
        int phase = phasePlayer->header24.state84;
        int threshold = phase >= 10
            ? config->openingLong00
            : (phase >= 2 ? config->openingMedium04
                          : config->openingShort08);
        if (g_GameManager.IsGameMode1() &&
            phasePlayer->GetUpdateState() != 1)
        {
            phasePlayer->SetUpdateState(3);
            static_cast<PlayerLifecycleView *>(header->selfLink78)->timer303C8 = 2;
        }
        if (static_cast<int>(header->timer5C) / 60 >= threshold)
        {
            header->flags74 |= 1U;
            if (g_GameManager.IsGameMode1())
            {
                static_cast<PlayerLifecycleView *>(header->selfLink78)->opponentState->frontSide->ResetPatternTiming();
                static_cast<PlayerLifecycleView *>(header->selfLink78)->opponentState->frontSide->SetTimingDigits(-1);
            }
        }
    }
    else if ((header->flags74 & 2U) == 0)
    {
        header->timer68++;
        int phase = static_cast<PlayerLifecycleView *>(header->selfLink78)->header24.state84;
        int threshold = phase >= 10
            ? config->secondaryLong0C
            : (phase >= 2 ? config->secondaryMedium10
                          : config->secondaryShort14);
        if (static_cast<int>(header->timer68) / 60 >= threshold)
            header->flags74 |= 2U;
    }

    g_GameManager.valueBC = config->protocolValue18;

    if (static_cast<PlayerLifecycleView *>(header->selfLink78)->scalar30388 >= patternState.distanceThreshold58)
    {
        patternState.crossedThreshold0C = 1;
    }
    else
    {
        if (patternState.crossedThreshold0C != 0)
        {
            g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyReleased |= 1U;
            patternState.crossedThreshold0C = 0;
        }
    }
    int cell = static_cast<PlayerLifecycleView *>(header->selfLink78)->position1B88.x < -96.0f
                   ? 0
                   : (static_cast<PlayerLifecycleView *>(header->selfLink78)->position1B88.x < 0.0f
                          ? 1
                          : (static_cast<PlayerLifecycleView *>(header->selfLink78)->position1B88.x < 96.0f ? 2 : 3));
    if (static_cast<PlayerLifecycleView *>(header->selfLink78)->position1B88.y < 288.0f)
        cell += 4;
    if (static_cast<PlayerLifecycleView *>(header->selfLink78)->position1B88.y < 192.0f)
        cell += 4;

    // These three constructor-initialized collision vectors share the exact
    // native XYZ storage with the existing PlayerPositionView* workspace.
    halfSizes[0].x = 28.0f;
    halfSizes[0].y = 28.0f;
    halfSizes[1].x = 10.0f;
    halfSizes[1].y = 10.0f;
    halfSizes[2] = static_cast<PlayerLifecycleView *>(header->selfLink78)->hurtboxHalfSize;

    {
        EnemyManagerView *manager = static_cast<PlayerLifecycleView *>(header->selfLink78)->sideState->enemyManager;
        if (manager->rewardEnemyCount2AC3B8 >= 4)
        {
            g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |= 4U;
            alternate = 1;
        }
    }

    g_PlayerPatternGrid[cell][1] = patternState.currentPattern54;

    if ((header->flags74 & 2U) == 0 ||
        static_cast<PlayerLifecycleView *>(header->selfLink78)->opponentState->playerLifecycle->ownerState30410.activeFrameCounter3C > 300)
    {
        if (patternState.retryCooldown50 != 0)
        {
            // Retail decrements the live retry timer as a wrapping DWORD.
            --patternState.retryCooldown50;
            for (halfSizeIndex = 0; halfSizeIndex < 2; ++halfSizeIndex)
            {
                selectedPattern = patternState.currentPattern54;
                PlayerLifecycleView *candidatePlayer = static_cast<PlayerLifecycleView *>(header->selfLink78);

                {
                    candidatePlayer->ResolvePatternOffset(
                        selectedPattern, alternate, &offsetX, &offsetY);
                    candidate = candidatePlayer->position1B88;
                    candidate.x += offsetX;
                    candidate.y += offsetY;
                    if (candidate.x < g_GameManager.playfieldMinX)
                        candidate.x = g_GameManager.playfieldMinX;
                    else if (candidate.x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
                        candidate.x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;
                    if (candidate.y < g_GameManager.playfieldMinY)
                        candidate.y = g_GameManager.playfieldMinY;
                    else if (candidate.y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
                        candidate.y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;
                }
                if (!((candidatePlayer)->collisionQuery36C.FindCollision(candidate, halfSizes[halfSizeIndex], radii[halfSizeIndex]) != NULL))
                    goto pattern_selected;
            }
        }

    retry_pattern_grid:
        {
            halfSizeIndex = 0;
            PlayerPositionView *gridHalfSize = halfSizes;
            float *gridRadius = radii;
            for (; halfSizeIndex < 3;
                ++halfSizeIndex,
                ++gridRadius,
                ++gridHalfSize)
            {
                for (int patternIndex = halfSizeIndex; patternIndex < 10; ++patternIndex)
                {
                    selectedPattern = g_PlayerPatternGrid[cell][patternIndex];
                    PlayerLifecycleView *candidatePlayer = static_cast<PlayerLifecycleView *>(header->selfLink78);

                    {
                        candidatePlayer->ResolvePatternOffset(
                            selectedPattern, alternate, &offsetX, &offsetY);
                        candidate = candidatePlayer->position1B88;
                        candidate.x += offsetX;
                        candidate.y += offsetY;
                        if (candidate.x < g_GameManager.playfieldMinX)
                            candidate.x = g_GameManager.playfieldMinX;
                        else if (candidate.x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
                            candidate.x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;
                        if (candidate.y < g_GameManager.playfieldMinY)
                            candidate.y = g_GameManager.playfieldMinY;
                        else if (candidate.y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
                            candidate.y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;
                    }
                    if (!((candidatePlayer)->collisionQuery36C.FindCollision(candidate, *gridHalfSize, *gridRadius) != NULL))
                        goto pattern_selected;
                }
            }
        }

        if ((g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent & 4U) != 0)
        {
            g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent &= ~4U;
            alternate = 0;
            goto retry_pattern_grid;
        }

        if ((header->flags74 & 1U) == 0)
        {
            PlayerLifecycleView *player = static_cast<PlayerLifecycleView *>(header->selfLink78);
            if (player->GetUpdateState() == 0 &&
                player->timer1B74.operator==(0))
            {
                if (patternState.crossedThreshold0C != 0 &&
                    player->scalar30384 >= 100.0f)
                {
                    g_ReplayInputStates[player->sideIndex].historyReleased |= 1U;
                    patternState.crossedThreshold0C = 0;
                    return;
                }
                g_ReplayInputStates[player->sideIndex].historyPressed |= 2U;
                g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |= 2U;
            }
        }
        patternState.currentPattern54 = selectedPattern;
        return;
    }

pattern_selected:
    {
        if (static_cast<PlayerLifecycleView *>(header->selfLink78)->scalar30384 >= patternState.distanceThreshold58)
        {
            g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyReleased |= 1U;
            patternState.crossedThreshold0C = 0;
            patternState.distanceThreshold58 =
                (static_cast<int>(g_ReplayRng.GetRandomU32InRange(4)) + 1.0f) * 100.0f;
            if (patternState.distanceThreshold58 >= 400.0f)
                patternState.distanceThreshold58 = 400.0f;
        }
        else
        {
            if (patternState.crossedThreshold0C != 0)
                g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |= 1U;
        }

        int patternFlag = g_PlayerPatternFlags[selectedPattern];
        if (patternFlag != 0 && (header->flags74 & 2U) == 0)
        {
            if (patternState.retryCooldown50 == 0 &&
                patternState.recentPatternFlags30[0] == patternState.recentPatternFlags30[1] &&
                patternState.recentPatternFlags30[1] == patternState.recentPatternFlags30[2] &&
                patternState.recentPatternFlags30[2] == patternState.recentPatternFlags30[3] &&
                patternState.recentPatternFlags30[3] == patternState.recentPatternFlags30[4] &&
                patternState.recentPatternFlags30[4] == patternState.recentPatternFlags30[5])
            {
                int candidatePattern = g_PlayerPatternAlternates[static_cast<int>(
                    static_cast<unsigned int>(g_ReplayRng.GetRandomU16InRange(2)) * 9u +
                    static_cast<unsigned int>(selectedPattern))];
                PlayerLifecycleView *candidatePlayer = static_cast<PlayerLifecycleView *>(header->selfLink78);

                {
                    candidatePlayer->ResolvePatternOffset(
                        candidatePattern, alternate, &offsetX, &offsetY);
                    candidate = candidatePlayer->position1B88;
                    candidate.x += offsetX;
                    candidate.y += offsetY;
                    if (candidate.x < g_GameManager.playfieldMinX)
                        candidate.x = g_GameManager.playfieldMinX;
                    else if (candidate.x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
                        candidate.x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;
                    if (candidate.y < g_GameManager.playfieldMinY)
                        candidate.y = g_GameManager.playfieldMinY;
                    else if (candidate.y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
                        candidate.y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;
                }
                int testHalfSize = halfSizeIndex < 2
                ? halfSizeIndex + 1
                    : halfSizeIndex;
                if (!((candidatePlayer)->collisionQuery36C.FindCollision(candidate, halfSizes[testHalfSize], radii[testHalfSize]) != NULL))
                {
                    selectedPattern = candidatePattern;
                    patternState.retryCooldown50 = 8;
                    patternFlag = g_PlayerPatternFlags[selectedPattern];
                }
            }

            g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |=
                static_cast<unsigned short>(g_PlayerPatternFlags[selectedPattern]);
            if (patternState.retryCooldown50 == 0)
            {
                int *history = patternState.recentPatternFlags30;
                for (int historyIndex = 7; historyIndex > 0; --historyIndex)
                    history[historyIndex] =
                        history[historyIndex - 1];
            }
            // Cooldown suppresses shifting, not the current flag refresh.
            patternState.recentPatternFlags30[0] = g_PlayerPatternFlags[selectedPattern];
        }
        else
        {
            {
                PlayerPositionView target;
                {
                    PlayerLifecycleView *player = static_cast<PlayerLifecycleView *>(header->selfLink78);
                    target.x = -1000.0f;
                    const PlayerPositionView *overridePosition = &player->targetOverride30F64;
                    if (overridePosition->x > -999.0f)
                    {
                        target = *overridePosition;
                    }
                    else
                    {
                        EnemyManagerView *manager = player->sideState->enemyManager;
                        EnemyView *enemy = manager->priorityEnemy2AC444;
                        if (enemy != NULL)
                        {
                            memcpy(&target, &enemy->position2D74, sizeof(target));
                            target.y += 128.0f;
                            unsigned int flags = enemy->secondaryFlags3380;
                            if ((flags & 0xC00U) == 0xC00U || (flags & 0x2000U) != 0)
                                target.y = 400.0f;
                            goto opponent_target_resolved;
                        }

                        enemy = manager->firstActiveEnemy2AC448;
                        if (enemy != NULL)
                        {
                            memcpy(&target, &enemy->position2D74, sizeof(target));
                            target.y += 128.0f;
                        }
                    }

                opponent_target_resolved:
                    if (patternState.recentPatterns10[0] == patternState.recentPatterns10[2] &&
                        patternState.recentPatterns10[1] == patternState.recentPatterns10[3] &&
                        patternState.recentPatterns10[0] != patternState.recentPatterns10[1])
                    {
                        target.x = -target.x;
                        target.y = g_ReplayRng.GetRandomF32InRange(448.0f);
                    }

                }
                if (target.x > -999.0f)
                {
                    if (target.y < 448.0f)
                    {
                        int pattern;
                        PlayerLifecycleView *trackingPlayer = static_cast<PlayerLifecycleView *>(header->selfLink78);
                        candidate = trackingPlayer->position1B88;
                        if (target.x + 6.0f < trackingPlayer->position1B88.x)
                        {
                            pattern =
                                (target.y + 6.0f < candidate.y && candidate.y > 48.0f) ? 5 : 7;
                            {
                                PlayerLifecycleView *candidatePlayer = trackingPlayer;
                                candidatePlayer->ResolvePatternOffset(
                                    pattern, alternate, &offsetX, &offsetY);
                                candidate.x += offsetX;
                                candidate.y += offsetY;
                                if (candidate.x < g_GameManager.playfieldMinX)
                                    candidate.x = g_GameManager.playfieldMinX;
                                else if (candidate.x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
                                    candidate.x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;
                                if (candidate.y < g_GameManager.playfieldMinY)
                                    candidate.y = g_GameManager.playfieldMinY;
                                else if (candidate.y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
                                    candidate.y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;
                            }
                            if (trackingPlayer->collisionQuery36C.FindCollision(candidate, halfSizes[1], 0.0f) == NULL)
                                g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |=
                                    static_cast<unsigned short>(g_PlayerPatternFlags[pattern]);
                            else
                                g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |=
                                    static_cast<unsigned short>(g_PlayerPatternFlags[selectedPattern]);
                        }
                        else if (target.x - 6.0f > trackingPlayer->position1B88.x)
                        {
                            // Probe the retained pattern; emit the new direction only
                            // after a clear collision query, matching the original asymmetry.
                            pattern =
                                (target.y + 6.0f < candidate.y && candidate.y > 48.0f) ? 6 : 8;
                            {
                                PlayerLifecycleView *candidatePlayer = trackingPlayer;
                                candidatePlayer->ResolvePatternOffset(
                                    selectedPattern, alternate, &offsetX, &offsetY);
                                candidate.x += offsetX;
                                candidate.y += offsetY;
                                if (candidate.x < g_GameManager.playfieldMinX)
                                    candidate.x = g_GameManager.playfieldMinX;
                                else if (candidate.x > g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth)
                                    candidate.x = g_GameManager.playfieldMinX + g_GameManager.playfieldClampWidth;
                                if (candidate.y < g_GameManager.playfieldMinY)
                                    candidate.y = g_GameManager.playfieldMinY;
                                else if (candidate.y > g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight)
                                    candidate.y = g_GameManager.playfieldMinY + g_GameManager.playfieldClampHeight;
                            }
                            if (trackingPlayer->collisionQuery36C.FindCollision(candidate, halfSizes[1], 0.0f) == NULL)
                                g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |=
                                    static_cast<unsigned short>(g_PlayerPatternFlags[pattern]);
                            else
                                g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |=
                                    static_cast<unsigned short>(g_PlayerPatternFlags[selectedPattern]);
                        }
                        else
                        {
                            g_ReplayInputStates[trackingPlayer->sideIndex].historyCurrent |=
                                static_cast<unsigned short>(g_PlayerPatternFlags[selectedPattern]);
                            goto target_pattern_done;
                        }
                    }
                    else
                        g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |=
                            static_cast<unsigned short>(g_PlayerPatternFlags[selectedPattern]);
                }
                else
                    g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyCurrent |=
                        static_cast<unsigned short>(g_PlayerPatternFlags[selectedPattern]);
            target_pattern_done:
                ;
            }
        }

        PlayerLifecycleView *player;
        {
            int *history = patternState.recentPatterns10;
            for (int historyIndex = 7; historyIndex > 0; --historyIndex)
                history[historyIndex] =
                        history[historyIndex - 1];
            player = static_cast<PlayerLifecycleView *>(header->selfLink78);
            history[0] = g_PlayerPatternFlags[selectedPattern];
        }

        EnemyManagerView *manager = player->sideState->enemyManager;
        EnemyView *targetEnemy = manager->priorityEnemy2AC444;
        if ((targetEnemy != NULL &&
            (targetEnemy->secondaryFlagBits3380.category.sideCategory10_11 == 3 ||
            targetEnemy->secondaryFlagBits3380.category.cardAttackIndicator13 != 0)) ||
            reinterpret_cast<const PlayerCollisionRegionCreateView *>(player)->activeCountC110 == 0)
        {
            int emitEvent = manager->activeEnemyCount2AC3AC != 0
            ? header->timer00.HasTickedEvery(10)
                : header->timer00.HasTickedEvery(30);
            if (emitEvent)
                g_ReplayInputStates[player->sideIndex].historyPressed |= 1U;
        }

        if (g_GameManager.IsGameMode1() && (header->flags74 & 2U) != 0 &&
            static_cast<PlayerLifecycleView *>(header->selfLink78)->opponentState->playerLifecycle->ownerState30410.activeFrameCounter3C <= 300)
            g_ReplayInputStates[static_cast<PlayerLifecycleView *>(header->selfLink78)->sideIndex].historyPressed &= ~1U;

        patternState.currentPattern54 = selectedPattern;
        header->timer00++;
    }
}
