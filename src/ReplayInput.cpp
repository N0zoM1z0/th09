#include <stddef.h>
#include <string.h>
#include <new>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <windows.h>
#include "Chain.hpp"
#include "ZunMemory.hpp"
#include "Lzss.hpp"
#include "ReplayRuntimeLeaves.hpp"
#include "RngRuntimeLeaves.hpp"
#include "ReplayInputState.hpp"
#include "GameManagerRuntimeView.hpp"
#include "GameConfiguration.hpp"
#include "ReplayManagerRuntimeView.hpp"
#include "ReplayNativeStageRoots.hpp"
#include "ReplayNativeInputGateCapacity.hpp"
#include "TitleScoreRecordView.hpp"
#include "ReplayDataOriginalView.hpp"
#include "AsciiGameManagerView.hpp"
#include "FrontFactoryConstructView.hpp"

// --- Merged from src/ReplayInput.cpp ---

// Target-bound replay/input reconstruction views. Original C++ type names,
// source ownership, and translation-unit partition remain unresolved.


struct SupervisorVersionView
{
    int CheckVersion(const char *version, int exeSize, int exeChecksum);
};

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int i32;



// Replay side pointers at 0x4A7DAC/0x4A7DE4 alias the true
// GameManager.sides[0/1].runtime fields (+0x1C per 0x38-byte side).
// Their pointee is the native 0xA0-byte side score/phase buffer.
typedef char ReplayNativeSideRuntimeFields[
    (sizeof(GameSideRuntime) == 0xA0 &&
     offsetof(GameSideRuntime, value00) == 0x00 &&
     offsetof(GameSideRuntime, value04) == 0x04 &&
     offsetof(GameSideRuntime, value08) == 0x08 &&
     offsetof(GameSideRuntime, phase) == 0x10 &&
     offsetof(GameManagerSide, runtime) == 0x1C) ? 1 : -1];

// The native GameManager +0xE8 configuration pointer is the same original
// owner used for the complete snapshot and the two input-mode bytes at +0xB4.
typedef char ReplayNativeInputGateConfigModes[
    (offsetof(GameManager, replayInputGate) == 0xE8 &&
     offsetof(GameConfiguration, sideFocusMode) == 0xB4) ? 1 : -1];

// The two 0x38-byte side records, +0xE8 input gate and +0x114/+0x118
// replay mode fields are actually part of the original-bound GameManager.
// Do not create another unrelated manager ABI in the replay interpreter.
typedef char ReplayNativeSideAndGateOffsets[
    (sizeof(GameManagerSide) == 0x38 &&
     offsetof(GameManagerSide, characterId) == 0x20 &&
     offsetof(GameManagerSide, replaySelector) == 0x28 &&
     offsetof(GameManager, replayInputGate) == 0xE8 &&
     offsetof(GameManager, replayMode) == 0x114 &&
     offsetof(GameManager, gameMode) == 0x118 &&
     offsetof(GameManager, difficulty) == 0x11C &&
     offsetof(GameManager, replayPauseRecorded) == 0x130 &&
     offsetof(GameManager, flags) == 0x134) ? 1 : -1];

struct ReplayUserDataHeaderView
{
    u32 magic;
    i32 size;
    u8 type;
    u8 unknown09[3];
};

typedef char ReplayUserDataHeaderSizeIs0C[(sizeof(ReplayUserDataHeaderView) == 0x0C) ? 1 : -1];

// These original byte ranges are bounded by the physical 0xC0 wire header.
// They do not cover the post-header payload nor its compressed stream.
typedef char ReplaySaveHeaderCodecSpans[
    (sizeof(ReplayHeaderView) == 0xC0 &&
     offsetof(ReplayHeaderView, obfuscationKey) == 0x15 &&
     offsetof(ReplayHeaderView, compressedSize) == 0x18 &&
     sizeof(ReplayHeaderView) - offsetof(ReplayHeaderView, obfuscationKey) == 0xAB &&
     sizeof(ReplayHeaderView) - offsetof(ReplayHeaderView, compressedSize) == 0xA8 &&
     sizeof(ReplayUserDataHeaderView) + 1 == 13) ? 1 : -1];


// The recording payload owns the same native 0xCC GameConfiguration
// object as the live runtime. Record and restore are ordinary value copies.
typedef char ReplayNativeConfigurationSnapshotIdentity[
    (sizeof(((ReplayDataView *)0)->configSnapshot) == sizeof(GameConfiguration) &&
     sizeof(*((GameManager *)0)->configuration) == sizeof(GameConfiguration) &&
     sizeof(GameConfiguration) == 0xCC &&
     offsetof(ReplayDataView, configSnapshot) == 0xDC) ? 1 : -1];

// Recording and playback use the original GameManager members, including
// side +0x2C/+0x30 words and the signed stage byte widened at +0x138.
// The serialized header has one native byte/word map. Preserve the original
// *signed* fileSize subtraction when turning offsets into C++ offsetof values.
typedef char ReplayCodecNativeWireHeaderOffsets[
    (offsetof(ReplayDataView, obfuscationKey) == 0x15 &&
     offsetof(ReplayDataView, compressedSize) == 0x18 &&
     offsetof(ReplayDataView, randomPayloadByte) == 0xC0 &&
     sizeof(ReplayHeaderView) == 0xC0) ? 1 : -1];

// Replay playback's original address test forms the address of one
// 0x28-byte frame table row in the genuine 3x10 pointer header. This is
// NOT a test of the pointer stored at frameStart[0][stage].
typedef char ReplayNativePlaybackFrameRowAddress[
    (offsetof(ReplayDataView, frameStart) == 0x20 &&
     sizeof(((ReplayDataView *)0)->frameStart[0]) == 0x28 &&
     sizeof(((ReplayDataView *)0)->frameStart[0]) ==
         ReplayRecordingCapacity::StageCount * sizeof(ReplayFrameDataStartView *) &&
     sizeof(((ReplayDataView *)0)->frameStart) ==
         ReplayRecordingCapacity::InputStreamCount * 0x28) ? 1 : -1];

typedef char ReplayNativeRestoredStateOffsets[
    (offsetof(GameManagerSide, selectedParameterU32) == 0x2C &&
     offsetof(GameManagerSide, auxPathIndexU32) == 0x30 &&
     offsetof(GameManager, usedCharacters) == 0xD8 &&
     offsetof(GameManager, configuration) == 0xE8 &&
     offsetof(GameManager, valueF4) == 0xF4 &&
     offsetof(GameManager, stageNumber) == 0xFC &&
     offsetof(GameManager, selectedStage) == 0x138 &&
     offsetof(GameManager, seedCopy) == 0x346) ? 1 : -1];

extern Chain g_Chain;
// The seed methods and the shared generator project the same eight-byte state.
extern RngRuntimeView g_ReplayRng;


// Names written to the Shift-JIS replay USER section.
const char *g_ReplayCharacterNames[16] =
{
    "\x97\xec\x96\xb2",
    "\x96\x82\x97\x9d\x8d\xb9",
    "\x8d\xe7\x96\xe9",
    "\x97\x64\x96\xb2",
    "\x97\xe9\x90\xe5",
    "\x83\x60\x83\x8b\x83\x6d",
    "\x83\x8a\x83\x8a\x83\x4a",
    "\x83\x7e\x83\x58\x83\x65\x83\x42\x83\x41",
    "\x82\xc4\x82\xee",
    "\x97\x48\x8d\x81",
    "\x95\xb6",
    "\x83\x81\x83\x66\x83\x42\x83\x58\x83\x93",
    "\x8f\xac\x92\xac",
    "\x8e\x6c\x8b\x47\x89\x66\x95\x50",
    "\x83\x81\x83\x8b\x83\x89\x83\x93",
    "\x83\x8b\x83\x69\x83\x54",
};

const char *g_ReplayModeNames[6] =
{
    "Story",
    "Extra",
    "Match \x90\x6c vs \x90\x6c",
    "Match \x90\x6c vs \x8e\xae",
    "Match \x8e\xae vs \x90\x6c",
    "Match \x8e\xae vs \x8e\xae",
};

const char *g_ReplayDifficultyNames[5] =
{
    "Easy",
    "Normal",
    "Hard",
    "Lunatic",
    "Extra",
};

namespace FileSystem
{
unsigned char *OpenFile(const char *path, int *fileSize, int isExternalResource);
}


int ReplayManager::PlaybackInputAndFps(ReplayManager *replayManager)
{
    if ((g_GameManager.flags & 4) != 0 && (g_GameManager.flags & 0x200) == 0)
    {
        g_ReplayInputStates[0].historyPrevious = g_ReplayInputStates[0].historyCurrent;
        g_ReplayInputStates[1].historyPrevious = g_ReplayInputStates[1].historyCurrent;
        g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].historyPrevious =
            g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].historyCurrent;

        g_ReplayInputStates[0].historyCurrent = *replayManager->inputCursors[0];
        g_ReplayInputStates[1].historyCurrent = *replayManager->inputCursors[1];
        g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].historyCurrent =
            *replayManager->inputCursors[2];

        g_ReplayInputStates[0].Update();
        g_ReplayInputStates[1].Update();
        g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].Update();

        // Both sides use the real 0x8E-byte ReplayInputState records.
        u8 *sideMode = g_GameManager.configuration->sideFocusMode;
        for (int side = 0; side < ReplayNativeInputGateCapacity::SideCount;
             side++,
             ++sideMode)
        {
            ReplayInputState &sideInput = g_ReplayInputStates[side];
            if (*sideMode == 1)
            {
                if (sideInput.IsHeld(1))
                {
                    sideInput.auxiliary2A++;
                    if (sideInput.auxiliary2A >= 8)
                        sideInput.auxiliary2A = 8;
                }
                else
                {
                    sideInput.auxiliary2A = 0;
                }
            }
        }

        ++replayManager->inputCursors[0];
        ++replayManager->inputCursors[1];
        ++replayManager->inputCursors[2];

        if (replayManager->frameCounter % ReplayRecordingCapacity::FramesPerFpsSample == 0)
        {
            // Each sampled FPS byte is one byte past the live cursor;
            // the two native fields observe separate reads of that byte.
            g_Supervisor.recordedFps = static_cast<char>(replayManager->fpsCursor[1]) & 0x7F;
            g_Supervisor.playbackFpsWarning = static_cast<char>(replayManager->fpsCursor[1]) >> 7;
            ++replayManager->fpsCursor;
        }
        replayManager->frameCounter = static_cast<int>(static_cast<unsigned int>(replayManager->frameCounter) + 1u);
    }
    return 1;
}

ReplayDataView *ReplayManager::LoadReplayData(ReplayDataView *data, i32 fileSize)
{
    u8 *obfuscateByte;
    u8 obfuscateOffset;
    const u8 *checksumByte;
    u32 checksum;
    i32 i;
    ReplayDataView *decodedReplay;
    ReplayDataView *replayData = data;

    if (replayData == NULL)
        goto err1;
    if (replayData->magic != 0x50523954)
        goto err1;
    if (replayData->formatVersion != 2)
        goto err1;
    if (replayData->value06 != 0)
        goto err1;

    obfuscateByte = reinterpret_cast<u8 *>(&replayData->compressedSize);
    obfuscateOffset = replayData->obfuscationKey;
    // Work directly on the header's byte span. The native Win32 length
    // subtraction still wraps before its signed loop comparison.
    for (i = 0; i < static_cast<i32>(
             static_cast<u32>(replayData->fileSize) -
             static_cast<u32>(offsetof(ReplayDataView, compressedSize)));
         i++, ++obfuscateByte)
    {
        *obfuscateByte -= obfuscateOffset;
        obfuscateOffset += 7;
    }

    checksumByte = reinterpret_cast<const u8 *>(&replayData->obfuscationKey);
    checksum = 0x3F000318;
    for (i = 0; i < static_cast<i32>(
             static_cast<u32>(replayData->fileSize) -
             static_cast<u32>(offsetof(ReplayDataView, obfuscationKey)));
         i++, ++checksumByte)
        checksum += *checksumByte;

    if (checksum != replayData->checksum)
        goto err1;

    // Allocation size and trailing copy count are also native 32-bit word
    // expressions, even when an input header contains extreme signed values.
    i32 decompressedSize = replayData->decompressedSize;
    decodedReplay = (ReplayDataView *)g_ZunMemory.Alloc(
        (static_cast<u32>(decompressedSize) - static_cast<u32>(replayData->fileSize)) +
        static_cast<u32>(fileSize) + sizeof(ReplayHeaderView),
        "./system\\global.h");
    memcpy(decodedReplay, replayData, sizeof(ReplayHeaderView));
    // Decode through the actual replay byte buffers, preserving the original
    // header/payload offsets and independently counted trailing data.
    Lzss::Decode(
        reinterpret_cast<u8 *>(replayData) + offsetof(ReplayDataView, randomPayloadByte),
        replayData->compressedSize,
        reinterpret_cast<u8 *>(decodedReplay) + offsetof(ReplayDataView, randomPayloadByte),
        replayData->decompressedSize);
    memcpy(
        reinterpret_cast<u8 *>(decodedReplay) + offsetof(ReplayDataView, randomPayloadByte) +
            static_cast<u32>(replayData->decompressedSize),
        reinterpret_cast<u8 *>(replayData) + static_cast<u32>(replayData->fileSize),
        static_cast<u32>(fileSize) - static_cast<u32>(replayData->fileSize));

    if (reinterpret_cast<SupervisorVersionView *>(&g_Supervisor)->CheckVersion(
            decodedReplay->exeVersion, decodedReplay->value1D4, decodedReplay->value1D8))
        goto err2;

    // Serialized frame/FPS DWORD offsets become pointers into the decoded
    // replay byte buffer. Preserve each native row's read/write order.
    for (i = 0; i < ReplayRecordingCapacity::StageCount; i++)
    {
        if (decodedReplay->frameOffset[0][i] != 0)
            decodedReplay->frameStart[0][i] = reinterpret_cast<ReplayFrameDataStartView *>(
                reinterpret_cast<u8 *>(decodedReplay) +
                decodedReplay->frameOffset[0][i]);
        if (decodedReplay->frameOffset[1][i] != 0)
            decodedReplay->frameStart[1][i] = reinterpret_cast<ReplayFrameDataStartView *>(
                reinterpret_cast<u8 *>(decodedReplay) +
                decodedReplay->frameOffset[1][i]);
        if (decodedReplay->frameOffset[2][i] != 0)
            decodedReplay->frameStart[2][i] = reinterpret_cast<ReplayFrameDataStartView *>(
                reinterpret_cast<u8 *>(decodedReplay) +
                decodedReplay->frameOffset[2][i]);
        if (decodedReplay->fpsOffset[i] != 0)
            decodedReplay->fpsStart[i] = reinterpret_cast<u8 *>(
                reinterpret_cast<u8 *>(decodedReplay) +
                decodedReplay->fpsOffset[i]);
    }





    g_ZunMemory.Free(data);
    return decodedReplay;

err1:
    g_ZunMemory.Free(data);
    return NULL;

err2:
    g_ZunMemory.Free(data);
    g_ZunMemory.Free(decodedReplay);
    return NULL;
}

// Traverse the real sixteen-element held-frame array in its native
// 0x8E-byte ReplayInputState, advancing a genuine 16-bit element pointer.
void ReplayInputState::Update()
{
    u16 currentBits = this->historyCurrent;
    u16 *held = this->heldFrames;
    i32 remaining = 16;
    u16 repeatBit = 1;

    this->repeatOutput = 0;
    do
    {
        if ((currentBits & repeatBit) != 0)
        {
            (*held)++;
            if (*held >= 26)
            {
                this->historyRepeat |= repeatBit;
                *held -= 8;
            }
        }
        else
        {
            *held = 0;
        }
        currentBits >>= 1;
        ++held;
        remaining--;
    } while (remaining != 0);

    this->historyPressed =
        (this->historyCurrent ^ this->historyPrevious) & this->historyCurrent;
    this->historyReleased =
        (this->historyCurrent ^ this->historyPrevious) & ~this->historyCurrent;
}

int ReplayManager::RecordInputAndFps(ReplayManager *replayManager)
{
    u32 flags = g_GameManager.flags;

    if ((flags & 4) != 0 && !g_Supervisor.IsSpeedhackDetected())
    {
        if ((flags & 0x200) != 0)
        {
            if (replayManager->inputDelay >= 3)
                return 1;
            ++replayManager->inputDelay;
        }

        if (g_GameManager.sides[0].replaySelector == 0)
            *replayManager->inputCursors[0] = g_ReplayInputStates[0].historyCurrent;
        if (g_GameManager.sides[1].replaySelector == 0)
            *replayManager->inputCursors[1] = g_ReplayInputStates[1].historyCurrent;
        *replayManager->inputCursors[2] =
            g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].historyCurrent;

        ++replayManager->currentBuffer->frameCount;
        ++replayManager->inputCursors[0];
        ++replayManager->inputCursors[1];
        ++replayManager->inputCursors[2];

        if (replayManager->frameCounter % ReplayRecordingCapacity::FramesPerFpsSample == 0)
        {
            *replayManager->fpsCursor = (u8)g_Supervisor.recordedFps;
            ++replayManager->fpsCursor;
        }

        if (replayManager->currentBuffer->frameCount >= ReplayRecordingCapacity::LinkRolloverFrames)
        {
            replayManager->currentBuffer->next =
                (ReplayBufferLink *)g_ZunMemory.AddToRegistry(
                    new ReplayBufferLink, sizeof(ReplayBufferLink), "ReplayBufLinkInf");
            replayManager->currentBuffer = replayManager->currentBuffer->next;

            replayManager->inputCursors[0] = (u16 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::InputStreamBytes, "rep data");
            replayManager->inputCursors[1] = (u16 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::InputStreamBytes, "rep data");
            replayManager->inputCursors[2] = (u16 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::InputStreamBytes, "rep data");
            replayManager->fpsCursor = (u8 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::FpsStreamBytes, "rep data");

            replayManager->currentBuffer->input[0] = replayManager->inputCursors[0];
            replayManager->currentBuffer->input[1] = replayManager->inputCursors[1];
            replayManager->currentBuffer->input[2] = replayManager->inputCursors[2];
            replayManager->currentBuffer->fps = replayManager->fpsCursor;
            replayManager->currentBuffer->next = NULL;
            replayManager->currentBuffer->frameCount = 0;

            memset(replayManager->inputCursors[0], 0, ReplayRecordingCapacity::InputStreamBytes);
            memset(replayManager->inputCursors[1], 0, ReplayRecordingCapacity::InputStreamBytes);
            memset(replayManager->inputCursors[2], 0, ReplayRecordingCapacity::InputStreamBytes);
            memset(replayManager->fpsCursor, 0, ReplayRecordingCapacity::FpsStreamBytes);
        }

        // Native Replay frame count is a 32-bit Win32 DWORD. Preserve
        // the physical INC wrap rather than signed C++ overflow.
        replayManager->frameCounter = static_cast<i32>(
            static_cast<u32>(replayManager->frameCounter) + 1u);
    }

    return 1;
}

int ReplayManager::BeginRecordingStage(ReplayManager *replayManager)
{
    ReplayDataView *replayData = replayManager->replayData;
    replayManager->frameCounter = 0;
    replayManager->unknown110 = 0;

    if (replayData == NULL)
    {
        replayData = replayManager->replayData = (ReplayDataView *)g_ZunMemory.AddToRegistry(
            new ReplayDataView, sizeof(ReplayDataView), "ReplayFileHeaderInf");
        memset(replayData, 0, sizeof(ReplayDataView));
        replayData->value07 = 0;
        replayData->value06 = 0;
        replayData->magic = 0x50523954;
        replayData->formatVersion = 2;
        replayData->value0C2 = 0x150;
        replayData->value0C1 = 0x61;
        strcpy(replayData->exeVersion, "0150a");
        replayData->value1D4 = g_Supervisor.exeSize;
        replayData->value1D8 = g_Supervisor.exeChecksum;
        replayData->value0D7 = g_GameManager.difficulty;
        replayData->value1E4 = g_GameManager.gameMode;
        replayData->value1E5 = g_GameManager.replayMode;
        replayData->value1E6 = g_GameManager.side0LifeSetting;
        replayData->value1E7 = g_GameManager.side1LifeSetting;
        replayManager->replayData->value1E8 = g_GameManager.sides[0].auxPathIndexU32;
        replayManager->replayData->value1E9 = g_GameManager.sides[1].auxPathIndexU32;
        memcpy(replayData->playerName, "NO NAME", 4);
        replayData->configSnapshot = *g_GameManager.configuration;
        for (int i = 0; i < ReplayRecordingCapacity::StageCount; i++)
        {
            replayData->frameStart[0][i] = NULL;
            replayData->frameStart[1][i] = NULL;
            replayData->frameStart[2][i] = NULL;
            replayData->fpsStart[i] = NULL;
        }
    }

    // The stage index selects the real native three-row frame table and FPS
    // pointer table. Keep independent field reads across each Free call: the
    // original code does not cache these pointers or add a bounds check.
    int stage = g_GameManager.stageNumber;
    if (replayData->frameStart[0][stage] != NULL)
        g_ZunMemory.Free(replayData->frameStart[0][stage]);
    if (replayData->frameStart[1][stage] != NULL)
        g_ZunMemory.Free(replayData->frameStart[1][stage]);
    if (replayData->frameStart[2][stage] != NULL)
        g_ZunMemory.Free(replayData->frameStart[2][stage]);
    if (replayData->fpsStart[stage] != NULL)
        g_ZunMemory.Free(replayData->fpsStart[stage]);

    ReplayFrameDataStartView *frame0 = (ReplayFrameDataStartView *)g_ZunMemory.AddToRegistry(
        (ReplayFrameDataStartView *)operator new(sizeof(ReplayFrameDataStartView)),
        sizeof(ReplayFrameDataStartView), "ReplayFrameDataStartInf");
    replayData->frameStart[0][stage] = frame0;
    ReplayFrameDataStartView *frame1 = (ReplayFrameDataStartView *)g_ZunMemory.AddToRegistry(
        (ReplayFrameDataStartView *)operator new(sizeof(ReplayFrameDataStartView)),
        sizeof(ReplayFrameDataStartView), "ReplayFrameDataStartInf");
    replayData->frameStart[1][stage] = frame1;
    ReplayFrameDataStartView *frame2 = (ReplayFrameDataStartView *)g_ZunMemory.AddToRegistry(
        (ReplayFrameDataStartView *)operator new(sizeof(ReplayFrameDataStartView)),
        sizeof(ReplayFrameDataStartView), "ReplayFrameDataStartInf");
    replayData->frameStart[2][stage] = frame2;
    u8 *fpsStart = (u8 *)g_ZunMemory.AddToRegistry(
        (u8 *)operator new(1), 1, "ReplayFPSTblStartInf");
    replayData->fpsStart[stage] = fpsStart;

    memset(frame0, 0, sizeof(ReplayFrameDataStartView));
    memset(frame1, 0, sizeof(ReplayFrameDataStartView));
    memset(frame2, 0, sizeof(ReplayFrameDataStartView));
    *fpsStart = 0;

    frame2->stageSeed = g_GameManager.seedCopy;
    frame1->stageSeed = g_GameManager.seedCopy;
    frame0->stageSeed = g_GameManager.seedCopy;
    frame0->value06 = g_GameManager.sides[0].characterId;
    frame1->value06 = g_GameManager.sides[1].characterId;
    frame0->value07 = g_GameManager.sides[0].replaySelector;
    frame1->value07 = g_GameManager.sides[1].replaySelector;
    frame0->value0A = g_GameManager.sides[0].selectedParameterU32;
    frame1->value0A = g_GameManager.sides[1].selectedParameterU32;
    frame0->value08 = (u8)g_GameManager.sides[0].runtime->value00;
    frame1->value08 = (u8)g_GameManager.sides[1].runtime->value00;
    frame0->value00 = g_GameManager.sides[0].runtime->value08;
    frame1->value00 = g_GameManager.sides[1].runtime->value08;
    frame0->value0C = g_GameManager.valueF4;
    frame0->value09 = g_GameManager.selectedStage;
    frame0->value10 = g_GameManager.sides[0].runtime->phase;

    replayManager->inputCursors[0] = (u16 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::InputStreamBytes, "rep data");
    replayManager->inputCursors[1] = (u16 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::InputStreamBytes, "rep data");
    replayManager->inputCursors[2] = (u16 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::InputStreamBytes, "rep data");
    replayManager->fpsCursor = (u8 *)g_ZunMemory.Alloc(ReplayRecordingCapacity::FpsStreamBytes, "rep data");

    ReplayBufferLink *first = &replayManager->stageBuffers[static_cast<unsigned int>(stage)];
    ReplayBufferLink *current = &replayManager->stageBuffers[static_cast<unsigned int>(stage)];
    replayManager->currentBuffer = first;
    while (current != NULL)
    {
        ReplayBufferLink *link = current;
        if (link->input[0] != NULL)
            g_ZunMemory.Free(link->input[0]);
        if (link->input[1] != NULL)
            g_ZunMemory.Free(link->input[1]);
        if (link->input[2] != NULL)
            g_ZunMemory.Free(link->input[2]);
        if (link->fps != NULL)
            g_ZunMemory.Free(link->fps);
        current = link->next;
        memset(link, 0, sizeof(ReplayBufferLink));
        if (link != first)
            g_ZunMemory.Free(link);
    }

    replayManager->currentBuffer->input[0] = replayManager->inputCursors[0];
    replayManager->currentBuffer->input[1] = replayManager->inputCursors[1];
    replayManager->currentBuffer->input[2] = replayManager->inputCursors[2];
    replayManager->currentBuffer->fps = replayManager->fpsCursor;
    replayManager->currentBuffer->next = NULL;
    replayManager->currentBuffer->frameCount = 0;

    memset(replayManager->inputCursors[0], 0, ReplayRecordingCapacity::InputStreamBytes);
    memset(replayManager->inputCursors[1], 0, ReplayRecordingCapacity::InputStreamBytes);
    memset(replayManager->inputCursors[2], 0, ReplayRecordingCapacity::InputStreamBytes);
    memset(replayManager->fpsCursor, 0, ReplayRecordingCapacity::FpsStreamBytes);
    return 0;
}



// The addressable seed argument preserves the VC7.1 playback schedule.
void RngRuntimeView::SetSeed(unsigned short newSeed)
{
    const unsigned short &restored = newSeed;
    this->seed = restored;
}

int ReplayManager::BeginPlaybackStage(ReplayManager *replayManager)
{
    i32 fileSize;
    i32 stage;
    i32 i;
    ReplayFrameDataStartView *frame0;
    ReplayFrameDataStartView *frame1;
    ReplayFrameDataStartView *frame2;
    u8 *fpsStart;

    replayManager->frameCounter = 0;
    if (replayManager->replayData == NULL)
    {
        replayManager->replayData = reinterpret_cast<ReplayDataView *>(FileSystem::OpenFile(
            replayManager->replayPath, &fileSize, (g_GameManager.flags & 2) == 0));
        replayManager->replayData = LoadReplayData(replayManager->replayData, fileSize);
        if (replayManager->replayData == NULL)
            return -1;
        replayManager->unknown110 = 0;
    }
    stage = g_GameManager.stageNumber;
    // The original tests the row address using 32-bit address arithmetic.
    const u32 frameTableOffset = static_cast<u32>(offsetof(ReplayDataView, frameStart)) +
        static_cast<u32>(stage) * sizeof(replayManager->replayData->frameStart[0]);
    if (reinterpret_cast<u32>(replayManager->replayData) + frameTableOffset == 0u)
        return -1;
    if ((g_GameManager.IsGameMode0() || g_GameManager.IsGameMode1()) && stage > 0)
    {
        for (i = 0; i < stage; i++)
            g_GameManager.usedCharacters[replayManager->replayData->frameStart[1][i]->value06] = 1;
    }
    frame1 = replayManager->replayData->frameStart[1][stage];
    frame0 = replayManager->replayData->frameStart[0][stage];
    frame2 = replayManager->replayData->frameStart[2][stage];
    fpsStart = replayManager->replayData->fpsStart[stage];
    g_GameManager.sides[0].characterId = frame0->value06;
    g_GameManager.sides[1].characterId = frame1->value06;
    g_GameManager.sides[0].replaySelector = frame0->value07;
    g_GameManager.sides[1].replaySelector = frame1->value07;
    g_GameManager.sides[0].selectedParameterU32 = frame0->value0A;
    g_GameManager.sides[1].selectedParameterU32 = frame1->value0A;
    g_GameManager.valueF4 = frame0->value0C;
    g_GameManager.selectedStage = static_cast<signed char>(frame0->value09);
    g_GameManager.difficulty = replayManager->replayData->value0D7;
    g_GameManager.side0LifeSetting = replayManager->replayData->value1E6;
    g_GameManager.side1LifeSetting = replayManager->replayData->value1E7;
    const u8 side0Value30 = replayManager->replayData->value1E8;
    GameSideRuntime *side0Runtime = g_GameManager.sides[0].runtime;
    g_GameManager.sides[0].auxPathIndexU32 = side0Value30;
    g_GameManager.sides[1].auxPathIndexU32 = replayManager->replayData->value1E9;
    side0Runtime->value08 = frame0->value00;
    g_GameManager.sides[1].runtime->value08 = frame1->value00;
    g_GameManager.sides[0].runtime->value04 = frame0->value00;
    g_GameManager.sides[1].runtime->value04 = frame1->value00;
    g_GameManager.sides[0].runtime->value00 = static_cast<float>(frame0->value08);
    g_GameManager.sides[1].runtime->value00 = static_cast<float>(frame1->value08);
    g_GameManager.sides[0].runtime->phase = frame0->value10;
    replayManager->inputCursors[0] = reinterpret_cast<u16 *>(frame0 + 1);
    replayManager->inputCursors[1] = reinterpret_cast<u16 *>(frame1 + 1);
    replayManager->inputCursors[2] = reinterpret_cast<u16 *>(frame2 + 1);
    replayManager->fpsCursor = fpsStart;
    // The recorded configuration is a native 0xCC-byte GameConfiguration
    // object. Restore the live object by value, as recording does in reverse.
    *g_GameManager.configuration = replayManager->replayData->configSnapshot;
    g_ReplayRng.SetSeed(frame0->stageSeed);
    replayManager->inputDelay = 0;
    return 0;
}

int ReplayManager::CaptureFrameSyncState(ReplayManager *replayManager)
{
    replayManager->frameEventFlags = 0;
    replayManager->frameRngSeed = g_ReplayRng.GetSeed();
    g_ReplayRng.ResetGenerationCount();

    if (g_GameManager.replayPauseRecorded != 0)
        replayManager->frameEventFlags |= 0x100;

    g_ReplayInputStates[0].historyPrevious = g_ReplayInputStates[0].historyCurrent;
    g_ReplayInputStates[0].historyCurrent = g_ReplayInputStates[0].currentInput;
    g_ReplayInputStates[1].historyPrevious = g_ReplayInputStates[1].historyCurrent;
    g_GameManager.replayPauseRecorded = 0;
    g_ReplayInputStates[1].historyCurrent = g_ReplayInputStates[1].currentInput;
    g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].historyPrevious =
        g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].historyCurrent;
    g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].historyCurrent =
        g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].currentInput;

    g_ReplayInputStates[0].Update();
    g_ReplayInputStates[1].Update();
    g_ReplayInputStates[ReplayNativeInputGateCapacity::SharedInputStateIndex].Update();

    // Frame-sync capture uses the same 0x8E-byte native side-state stride.
    int side = 0;
    // Use the actual GameConfiguration side-focus array at +0xB4.
    // The original live unsigned index and condition remain unguarded.
    GameConfiguration *inputGate = g_GameManager.configuration;
    for (; side < ReplayNativeInputGateCapacity::SideCount; side++)
    {
        if (inputGate != NULL && inputGate->sideFocusMode[static_cast<unsigned int>(side)] == 1)
        {
            ReplayInputState &sideInput = g_ReplayInputStates[side];
            if (sideInput.IsHeld(1))
            {
                sideInput.auxiliary2A++;
                if (sideInput.auxiliary2A >= 8)
                    sideInput.auxiliary2A = 8;
            }
            else
            {
                sideInput.auxiliary2A = 0;
            }
        }
    }

    return 1;
}


ReplayManager *ReplayManager::Create(i32 replayMode, const char *replayPath)
{
    ReplayManager *replayManager = (ReplayManager *)g_ZunMemory.AddToRegistry(
        new ReplayManager, sizeof(ReplayManager), "ReplayInf");
    memset(replayManager, 0, sizeof(ReplayManager));
    replayManager->replayMode = replayMode;
    replayManager->replayData = NULL;

    switch (replayMode)
    {
    case 0:
        replayManager->mainChain = g_Chain.CreateElem((ChainCallback)RecordInputAndFps);
        replayManager->mainChain->addedCallback = (ChainLifetimeCallback)BeginRecordingStage;
        replayManager->mainChain->arg = replayManager;
        if (g_Chain.AddToCalcChain(replayManager->mainChain, 26))
            return NULL;

        replayManager->playbackControlChain = NULL;
        replayManager->frameSyncChain = g_Chain.CreateElem((ChainCallback)CaptureFrameSyncState);
        replayManager->frameSyncChain->arg = replayManager;
        g_Chain.AddToCalcChain(replayManager->frameSyncChain, 7);
        CaptureFrameSyncState(replayManager);
        break;

    case 1:
        replayManager->replayPath = replayPath;
        replayManager->mainChain = g_Chain.CreateElem((ChainCallback)PlaybackInputAndFps);
        replayManager->mainChain->addedCallback = (ChainLifetimeCallback)BeginPlaybackStage;
        replayManager->mainChain->arg = replayManager;
        if (g_Chain.AddToCalcChain(replayManager->mainChain, 6))
            return NULL;

        replayManager->playbackControlChain =
            g_Chain.CreateElem((ChainCallback)ControlPlaybackFrameAdvance);
        replayManager->playbackControlChain->arg = replayManager;
        g_Chain.AddToCalcChain(replayManager->playbackControlChain, 27);
        replayManager->frameSyncChain = NULL;
        break;
    }

    return replayManager;
}


static int ReleaseReplayManagerCore(ReplayManager *replayManager)
{
    if (replayManager->playbackControlChain != NULL)
    {
        g_Chain.Cut(replayManager->playbackControlChain);
        replayManager->playbackControlChain = NULL;
    }
    if (replayManager->frameSyncChain != NULL)
    {
        g_Chain.Cut(replayManager->frameSyncChain);
        replayManager->frameSyncChain = NULL;
    }
    g_ZunMemory.Free(replayManager->replayData);
    if (replayManager->unknown110 != NULL)
        g_ZunMemory.Free(replayManager->unknown110);
    return 0;
}

void ReplayManager::Release()
{
    if (this == NULL)
        return;

    // Release traverses the real 0x18-byte stage links and native 3x10
    // frame/FPS tables. Both loop indices have the original bounds;
    // preserve independent frees, null checks and store ordering.
    for (int stage = 0; stage < ReplayRecordingCapacity::StageCount; stage++)
    {
        ReplayBufferLink *first = &this->stageBuffers[stage];
        ReplayBufferLink *link = first;
        while (link != NULL)
        {
            ReplayBufferLink *current = link;
            if (current->input[0] != NULL)
                g_ZunMemory.Free(current->input[0]);
            if (current->input[1] != NULL)
                g_ZunMemory.Free(current->input[1]);
            if (current->input[2] != NULL)
                g_ZunMemory.Free(current->input[2]);
            if (current->fps != NULL)
                g_ZunMemory.Free(current->fps);
            link = current->next;
            memset(current, 0, sizeof(ReplayBufferLink));
            if (current != first)
                g_ZunMemory.Free(current);
        }

        if (!g_GameManager.IsReplayNeutral())
        {
            for (int stream = 0; stream < ReplayRecordingCapacity::InputStreamCount; stream++)
            {
                if (this->replayData->frameStart[stream][stage] != NULL)
                    g_ZunMemory.Free(this->replayData->frameStart[stream][stage]);
                this->replayData->frameStart[stream][stage] = NULL;
            }
            if (this->replayData->fpsStart[stage] != NULL)
                g_ZunMemory.Free(this->replayData->fpsStart[stage]);
            this->replayData->fpsStart[stage] = NULL;
        }
    }

    ReleaseReplayManagerCore(this);
    g_Chain.Cut(this->mainChain);
    operator delete(this);
}


void __fastcall ReleaseStageObject(void *object)
{
    ReplayManager *replayManager = static_cast<ReplayManager *>(object);
    if (replayManager != NULL)
    {
        ReleaseReplayManagerCore(replayManager);
        g_Chain.Cut(replayManager->mainChain);
        operator delete(replayManager);
    }
}


static char *AppendReplayFormat(char *buffer, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    // Append the formatted bytes and advance the live buffer cursor.
    return buffer + strlen(buffer);
}

// File offsets include the uncompressed header. The compression buffer
// begins at the payload that follows it.
static inline void CopyReplayPayloadAtFileOffset(u8 *payload, unsigned int fileOffset,
                                                 const void *source, size_t length)
{
    memcpy(payload + fileOffset - sizeof(ReplayHeaderView), source, length);
}

int ReplayManager::SaveReplay(ReplayManager *replayManager, const char *replayPath, const char *replayName)
{
    if (replayManager == NULL || replayPath == NULL)
        return 0;

    enum ReplaySaveWireLengths
    {
        ChecksumHeaderBytes = sizeof(ReplayHeaderView) -
                              offsetof(ReplayHeaderView, obfuscationKey),
        ObfuscatedHeaderBytes = sizeof(ReplayHeaderView) -
                                offsetof(ReplayHeaderView, compressedSize),
        UserInfoWithNulBytes = sizeof(ReplayUserDataHeaderView) + 1,
    };
    ReplayDataView replayCopy;
    unsigned int allocationSize = sizeof(ReplayDataView) + ReplayRecordingCapacity::InitialPayloadBytes;
    int loopIndex;
    {
        loopIndex = 0;
        // Retail sizes the buffer from replayCopy before it is assigned.
        const ReplayBufferLink *stageRoot = &replayManager->stageBuffers[0];
        for (; loopIndex < ReplayRecordingCapacity::StageCount; loopIndex++, stageRoot++)
        {
            if (replayCopy.frameStart[0][loopIndex] != NULL)
            {
                allocationSize += ReplayRecordingCapacity::StageHeadersBytes;
                for (const ReplayBufferLink *link = stageRoot; link != NULL; link = link->next)
                    allocationSize += ReplayRecordingCapacity::LinkBytes;
            }
        }
    }

    u8 *tempBuffer = static_cast<u8 *>(g_ZunMemory.Alloc(allocationSize, "rep tmp"));
    replayCopy = *replayManager->replayData;
    unsigned int currentOffset = sizeof(ReplayDataView);

    for (int stream = 0; stream < ReplayRecordingCapacity::InputStreamCount; stream++)
    {
        for (loopIndex = 0; loopIndex < ReplayRecordingCapacity::StageCount; loopIndex++)
        {
            const ReplayFrameDataStartView *frameHeader = replayCopy.frameStart[stream][loopIndex];
            if (frameHeader != NULL)
            {
                const ReplayBufferLink *link = &replayManager->stageBuffers[loopIndex];
                CopyReplayPayloadAtFileOffset(tempBuffer, currentOffset, frameHeader, sizeof(*frameHeader));
                replayCopy.frameOffset[stream][loopIndex] = currentOffset;
                currentOffset += sizeof(*frameHeader);
                for (; link != NULL; link = link->next)
                {
                    unsigned int streamSize = link->frameCount * ReplayRecordingCapacity::InputFrameBytes;
                    CopyReplayPayloadAtFileOffset(tempBuffer, currentOffset, link->input[stream], streamSize);
                    currentOffset += streamSize;
                }
            }
        }
    }

    for (loopIndex = 0; loopIndex < ReplayRecordingCapacity::StageCount; loopIndex++)
    {
        if (replayCopy.fpsStart[loopIndex] != NULL)
        {
            const ReplayBufferLink *link = &replayManager->stageBuffers[loopIndex];
            replayCopy.fpsOffset[loopIndex] = currentOffset;
            for (; link != NULL; link = link->next)
            {
                int fpsSize = link->frameCount / ReplayRecordingCapacity::FramesPerFpsSample;
                CopyReplayPayloadAtFileOffset(tempBuffer, currentOffset, link->fps, fpsSize);
                currentOffset += fpsSize;
            }
        }
    }

    ReplayUserDataHeaderView infoHeader;
    // On disk the native four-byte little-endian tag spells USER, as in the
    // original replay writer's USER text chunk. Retain ordinary C++ constant
    // packing rather than a pointer cast or target-byte emission.
    enum ReplayUserSectionTag
    {
        REPLAY_USER_SECTION_TAG =
            ('U' | ('S' << 8) | ('E' << 16) | ('R' << 24))
    };
    infoHeader.magic = REPLAY_USER_SECTION_TAG;
    infoHeader.type = 0;
    char infoBuffer[1024];
    memset(infoBuffer, 0, sizeof(infoBuffer));
    char *infoCursor = infoBuffer;
    infoCursor = AppendReplayFormat(infoCursor,
        "\x83\x76\x83\x8c\x83\x43\x83\x84\x81\x5b\x96\xbc\t%s\r\n", replayName);
    infoCursor = AppendReplayFormat(infoCursor,
        "\x83\x76\x83\x8c\x83\x43\x8e\x9e\x8d\x8f\t%s\r\n", g_TitleScoreRecord.date);
    infoCursor = AppendReplayFormat(infoCursor,
        "\x93\xef\x88\xd5\x93\x78\t\t%s\r\n", g_ReplayDifficultyNames[g_GameManager.difficulty]);
    int mode = g_GameManager.gameMode;
    if (mode == 2)
        // Retail adds to a native DWORD before indexing the replay mode names.
        mode = static_cast<int>(
            static_cast<unsigned int>(g_GameManager.replayMode) + 2u);
    infoCursor = AppendReplayFormat(infoCursor, "\x83\x82\x81\x5b\x83\x68\t\t%s\r\n", g_ReplayModeNames[mode]);
    if (!g_GameManager.IsGameMode2())
    {
        infoCursor = AppendReplayFormat(infoCursor, "\x8e\x67\x97\x70\x83\x4c\x83\x83\x83\x89\t\t%s\r\n",
            g_ReplayCharacterNames[g_GameManager.sides[0].characterId]);
    }
    else
    {
        infoCursor = AppendReplayFormat(infoCursor, "\x91\xce\x90\xed\x83\x4c\x83\x83\x83\x89\t\t%s vs %s\r\n",
            g_ReplayCharacterNames[g_GameManager.sides[0].characterId],
            g_ReplayCharacterNames[g_GameManager.sides[1].characterId]);
    }
    infoCursor = AppendReplayFormat(infoCursor, "\x8f\x89\x8a\xfa\x91\xcc\x97\xcd\t\t%1.1f vs %1.1f\r\n",
        g_GameManager.side0LifeSetting * 0.5f, g_GameManager.side1LifeSetting * 0.5f);
    infoCursor = AppendReplayFormat(infoCursor,
        "\x83\x51\x81\x5b\x83\x80\x82\xcc\x83\x6f\x81\x5b\x83\x57\x83\x87\x83\x93\t%s\r\n",
        "\x93\x8c\x95\xfb\x89\xd4\x89\x66\x92\xcb ver 1.50a");
    // The resulting wire header length is a signed 32-bit field; the retail
    // ADD itself wraps as a native DWORD before its value is stored.
    infoHeader.size = static_cast<int>(
        static_cast<unsigned int>(strlen(infoBuffer)) +
        static_cast<unsigned int>(UserInfoWithNulBytes));
    // Padding the user info to an even length is another native DWORD ADD.
    infoHeader.size = static_cast<int>(
        static_cast<unsigned int>(infoHeader.size) +
        (static_cast<unsigned int>(infoHeader.size) & 1u));

    replayCopy.value07 = 1;
    strcpy(replayCopy.playerName, replayName);
    strcpy(replayCopy.playTime, g_TitleScoreRecord.date);
    replayCopy.obfuscationKey = (u8)(g_ReplayRng.GetRandomU16InRange(0x80) + 0x40);
    replayCopy.value1D0 = ReplayRecordingCapacity::FramesPerFpsSample;
    replayCopy.randomPayloadByte = (u8)g_ReplayRng.GetRandomU16InRange(0x100);
    replayCopy.unknown14 = (u8)g_ReplayRng.GetRandomU16InRange(0x100);
    // The encoded payload spans the trailing member region of the real
    // ReplayData object, rather than the scalar random-byte member alone.
    const u8 *payloadStart = reinterpret_cast<const u8 *>(&replayCopy) +
        offsetof(ReplayDataView, randomPayloadByte);
    memcpy(tempBuffer, payloadStart, sizeof(ReplayPayloadView));

    replayCopy.decompressedSize = currentOffset - sizeof(ReplayHeaderView);
    u8 *compressedData = Lzss::Encode(
        tempBuffer, replayCopy.decompressedSize,
        &replayCopy.compressedSize);
    g_ZunMemory.Free(tempBuffer);
    int compressedSize = replayCopy.compressedSize;

    u32 checksum = 0x3F000318;
    // The checksum covers the actual on-disk header bytes, beginning at the
    // obfuscation key and continuing across the following wire fields.
    const u8 *checksumBytes = reinterpret_cast<const u8 *>(&replayCopy) +
        offsetof(ReplayDataView, obfuscationKey);
    for (loopIndex = 0; loopIndex < ChecksumHeaderBytes; loopIndex++, ++checksumBytes)
        checksum += *checksumBytes;
    // The compressed bytes are already exposed through their native u8
    // buffer. The original signed count controls the iteration; there is
    // no new length clamp or change to the on-disk checksum algorithm.
    for (loopIndex = 0; loopIndex < compressedSize; loopIndex++)
        checksum += compressedData[loopIndex];
    replayCopy.checksum = checksum;

    u8 obfuscationOffset = replayCopy.obfuscationKey;
    // Both the native header and its compressed payload are byte streams.
    // The header view starts at its real compressed-size member offset.
    u8 *headerByte = reinterpret_cast<u8 *>(&replayCopy) +
        offsetof(ReplayDataView, compressedSize);
    for (loopIndex = 0; loopIndex < ObfuscatedHeaderBytes; loopIndex++, ++headerByte)
    {
        *headerByte += obfuscationOffset;
        obfuscationOffset += 7;
    }
    u8 *payloadByte = compressedData;
    for (loopIndex = 0; loopIndex < compressedSize; loopIndex++, ++payloadByte)
    {
        *payloadByte += obfuscationOffset;
        obfuscationOffset += 7;
    }
    replayCopy.fileSize = compressedSize + sizeof(ReplayHeaderView);

    {
        DWORD bytesWritten = 0;
        HANDLE file = CreateFileA(replayPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file != INVALID_HANDLE_VALUE)
        {
            WriteFile(file, &replayCopy, sizeof(ReplayHeaderView), &bytesWritten, NULL);
            WriteFile(file, compressedData, compressedSize, &bytesWritten, NULL);
            WriteFile(file, &infoHeader, sizeof(infoHeader), &bytesWritten, NULL);
            WriteFile(file, infoBuffer, infoHeader.size - sizeof(infoHeader), &bytesWritten, NULL);
            CloseHandle(file);
            GlobalFree(compressedData);
        }
    }
    return 0;
}




ReplayInputState::ReplayInputState()
{
    keyCodes58[0] = 0;
    keyCodes58[1] = 1;
    keyCodes58[2] = 2;
    keyCodes58[3] = 4;
    keyCodes58[4] = -1;
    keyCodes58[5] = -1;
    keyCodes58[6] = -1;
    keyCodes58[7] = -1;
    keyCodes58[8] = 3;
    keyCodes58[9] = 0x5A;
    keyCodes58[10] = 0x58;
    keyCodes58[11] = 0x10;
    keyCodes58[12] = 0x1B;
    keyCodes58[13] = 0x26;
    keyCodes58[14] = 0x28;
    keyCodes58[15] = 0x25;
    keyCodes58[16] = 0x27;
    keyCodes58[17] = 0x11;
    keyCodes58[18] = 0x2C;
    keyCodes58[19] = 0x2D;
    keyCodes58[20] = 0x2A;
    keyCodes58[21] = 1;
    keyCodes58[22] = 0xC8;
    keyCodes58[23] = 0xD0;
    keyCodes58[24] = 0xCB;
    keyCodes58[25] = 0xCD;
    keyCodes58[26] = 0x1D;
}

// --- Merged from src/ReplayDataConstructors.cpp ---

// The native payload constructor initializes its configuration subobject at
// payload +0x1C through the ordinary GameConfiguration constructor. Spell the
// member initialization explicitly so the maintained object relationship is
// visible here; this does not claim that retail authored either constructor.
ReplayPayloadView::ReplayPayloadView()
    : configSnapshot()
{
}

// ReplayDataView's second native subobject begins at +0xC0. Its constructor
// delegates to the payload constructor with that exact base receiver; the
// header subobject remains the ordinary implicit trivial initialization.
ReplayDataView::ReplayDataView()
{
}

// --- Merged from src/ReplayPlaybackFrameAdvance.cpp ---

// Original replay Chain control callback. Return 6 restarts the calc chain.


int __fastcall ReplayManager::ControlPlaybackFrameAdvance(ReplayManager *replayManager)
{
    if ((g_GameManager.flags & 4) != 0 &&
        (g_GameManager.flags & 0x200) == 0 &&
        g_GameManager.frontFactory->IsBlocked())
    {
        if (replayManager->frameCounter % 3 != 2)
            return 6;
    }
    return 1;
}
