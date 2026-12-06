#include "GameManagerRuntimeView.hpp"
#include "FrontMessageOwnerView.hpp"
#include "FrontFactoryConstructView.hpp"
#include <stddef.h>
#include "FileSystem.hpp"
#include "GameErrorContext.hpp"
#include "Supervisor.hpp"
#include <string.h>
#include "FrontMessageRuntimeView.hpp"
#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "RngRuntimeLeaves.hpp"
#include "ZunMemory.hpp"

// --- Merged from src/FrontMessageInitializeRuntime.cpp ---

void FrontFactoryConstructView::InitializeMessageRuntime()
{
    if (g_GameManager.IsGameMode0() || g_GameManager.IsGameMode1())
    {
        messageRuntimeE944.Setup(
            g_GameManager.rankMin == 0
                ? g_GameManager.frontMessageInitSource->messageIndex06
                : 201,
            0);
    }
    else
    {
        messageRuntimeE944.Setup(
            g_GameManager.rankMin == 0
                ? g_GameManager.frontMessageInitSource->messageIndex06
                : 201,
            0);
    }
    transitionVmCount1095C = 0;
    transitionFrame10960 = 0;
    transitionSide10964 = 0;
    transitionState11EA8 = 0;
}

// --- Merged from src/FrontMessageLoad.cpp ---

FrontMessageTableView *g_FrontMessagePrimaryCache = NULL;
FrontMessageTableView *g_FrontMessageSecondaryCache = NULL;
extern GameErrorContext g_GameErrorContext;
extern const char g_FrontMessageLoadError[] = "error : \x83\x81\x83\x62\x83\x5A\x81\x5B\x83\x57\x83\x74\x83\x40\x83\x43\x83\x8B %s \x82\xAA\x93\xC7\x82\xDD\x8D\x9E\x82\xDF\x82\xDC\x82\xB9\x82\xF1\x82\xC5\x82\xB5\x82\xBD\r\n"; // error : メッセージファイル %s が読み込めませんでした\r\n

// The file-backed table contains count00 native 0x08-byte entries, although
// its C++ wire projection declares only the first entry.
static inline FrontMessageTableEntryView &NativeFrontEntry(
    FrontMessageTableView *file, int index)
{
    return *reinterpret_cast<FrontMessageTableEntryView *>(
        reinterpret_cast<unsigned int>(&file->entries04[0]) +
        static_cast<unsigned int>(index) * sizeof(file->entries04[0]));
}

// The wire music identifier is an i386 DWORD offset into this stack
// byte map. Retail does not insert a C++ array-bounds check.
static inline unsigned char &NativeFrontMusicFlag(
    unsigned char *flags, int index)
{
    return *reinterpret_cast<unsigned char *>(
        reinterpret_cast<unsigned int>(&flags[0]) +
        static_cast<unsigned int>(index));
}

int FrontMessageRuntimeView::LoadForSideCount(
    char *primaryPath,
    char *secondaryPath,
    int startIndex)
{
    char *errorPath;

    ReleaseForSideCount(startIndex);
    Reset();

    if (g_FrontMessagePrimaryCache == 0)
    {
        // Preserve the nullable input for both the open and error path.
        if (primaryPath == NULL)
        {
            errorPath = NULL;
        }
        else
        {
            errorPath = primaryPath;
        }
        primary00 = reinterpret_cast<FrontMessageTableView *>(
            FileSystem::OpenFile(errorPath, 0, 0));
        g_FrontMessagePrimaryCache = primary00;
        if (primary00 == 0)
            goto load_error;

        // The primary table offsets and variable-length dialogue script
        // records are packed in the real file-backed allocation. Form their
        // native Win32 DWORD byte addresses without bounded C++ pointer
        // arithmetic beyond the fixed wire-header projection.
        for (int i = 0; i < primary00->count00; ++i)
        {
            unsigned int offset = NativeFrontEntry(primary00, i).offset00;
            if (offset != 0)
            {
                NativeFrontEntry(primary00, i).instructions00 =
                    reinterpret_cast<FrontMessageInstructionView *>(
                        reinterpret_cast<unsigned int>(primary00) +
                        static_cast<unsigned int>(offset));
            }
        }
    }
    else
    {
        primary00 = g_FrontMessagePrimaryCache;
    }

    if (!g_GameManager.IsGameMode2())
    {
        unsigned char loadedMusic[256];
        memset(loadedMusic, 0, sizeof(loadedMusic));

        // A bounded outer do/while preserves the original zero-trip guard
        // and the pre-body table-count exit from TH09's message worker.
        int endIndex = static_cast<int>(static_cast<unsigned int>(startIndex) + 10u);
        if (startIndex < endIndex)
        {
            do
            {
                if (startIndex >= primary00->count00)
                    break;
                current04 = NativeFrontEntry(primary00, startIndex).instructions00;
                if (current04 != 0)
                {
                    while (current04->opcode02 != 0)
                    {
                        if (current04->opcode02 == 7 &&
                            NativeFrontMusicFlag(loadedMusic, current04->argument04) == 0)
                        {
                            g_Supervisor.LoadMusic(current04->argument04);
                            NativeFrontMusicFlag(loadedMusic, current04->argument04) = 1;
                        }

                        FrontMessageInstructionView *next =
                            reinterpret_cast<FrontMessageInstructionView *>(
                                reinterpret_cast<unsigned int>(current04) +
                                static_cast<unsigned int>(current04->size03) + 4u);
                        current04 = next;
                    }
                }

                startIndex = static_cast<int>(static_cast<unsigned int>(startIndex) + 1u);
            }
            while (startIndex < endIndex);
        }
        return 0;
    }

    if (g_FrontMessageSecondaryCache == 0)
    {
        // Preserve the nullable input for both the open and error path.
        if (secondaryPath == NULL)
        {
            errorPath = NULL;
        }
        else
        {
            errorPath = secondaryPath;
        }
        secondary0C = reinterpret_cast<FrontMessageTableView *>(
            FileSystem::OpenFile(errorPath, 0, 0));
        g_FrontMessageSecondaryCache = secondary0C;
        if (secondary0C == 0)
            goto load_error;

        for (int i = 0; i < secondary0C->count00; ++i)
        {
            NativeFrontEntry(secondary0C, i).offset00 +=
                reinterpret_cast<unsigned int>(secondary0C);
        }
    }
    else
    {
        secondary0C = g_FrontMessageSecondaryCache;
    }

    g_Supervisor.LoadMusic(g_GameManager.frontMessageSource->musicId0C);
    return 0;

load_error:
    g_GameErrorContext.Log(g_FrontMessageLoadError, errorPath);
    return -1;
}

// --- Merged from src/FrontMessageRandomSetup.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/gui.cpp GuiMsg::StartRandom,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.


extern RngRuntimeView g_ReplayRng;

// The on-disk message table owns a file-backed sequence of eight-byte
// entries and its live count00; use the real indexed entry allocation.
// Text and shadow colors use the genuine four-entry tables;
// preserve the original selector without adding any guard.


void FrontMessageRuntimeView::SetupRandomForSide(int side)
{
    int i;
    int roll;
    // The opponent character comes from the real two-side GameManager
    // allocation, retaining unsigned arithmetic and ten-message blocks.
    int first = static_cast<int>(
        static_cast<unsigned int>(g_GameManager.sides[static_cast<unsigned int>(1u - static_cast<unsigned int>(side))].characterId) * 10u);
    FrontMessageTableView *msgFile = this->primary00;
    FrontMessageTableView *msgFile2 = this->secondary0C;

    memset(this, 0, sizeof(*this));
    this->primary00 = msgFile;
    this->secondary0C = msgFile2;
    if (side == 1)
    {
        msgFile = msgFile2;
    }
    this->mode10 = side;
    roll = g_ReplayRng.GetRandomU16InRange(0x100);
    for (i = first;
         i < static_cast<int>(static_cast<unsigned int>(first) + 10u);
         i = static_cast<int>(static_cast<unsigned int>(i) + 1u))
    {
        if (msgFile->entries04[static_cast<unsigned int>(i)].instructions00 != NULL)
        {
            if (roll < msgFile->entries04[static_cast<unsigned int>(i)].weight04)
            {
                break;
            }
            roll = static_cast<int>(
                static_cast<unsigned int>(roll) -
                static_cast<unsigned int>(msgFile->entries04[static_cast<unsigned int>(i)].weight04));
        }
    }
    if (i >= static_cast<int>(static_cast<unsigned int>(first) + 10u))
    {
        roll = g_ReplayRng.GetRandomU16InRange(0x100);
        for (i = 210; i < 220;
             i = static_cast<int>(static_cast<unsigned int>(i) + 1u))
        {
            if (msgFile->entries04[static_cast<unsigned int>(i)].instructions00 != NULL && i < msgFile->count00)
            {
                if (roll < msgFile->entries04[static_cast<unsigned int>(i)].weight04)
                {
                    break;
                }
                roll = static_cast<int>(
                    static_cast<unsigned int>(roll) -
                    static_cast<unsigned int>(msgFile->entries04[static_cast<unsigned int>(i)].weight04));
            }
        }
        if (i >= 220 || i >= msgFile->count00)
        {
            i = 210;
        }
    }
    this->current04 = msgFile->entries04[static_cast<unsigned int>(i)].instructions00;
    this->textVms1534[0].scriptIndex = -1;
    this->textVms1534[1].scriptIndex = -1;
    this->glyphSize1D54 = 24;
    this->textColors1D20[0] = 0xe8f0ff;
    this->textColors1D20[1] = 0xf0e8ff;
    this->textColors1D20[2] = 0xe8d0ff;
    this->textColors1D20[3] = 0xd8ffff;
    this->shadowColors1D30[0] = 0;
    this->shadowColors1D30[1] = 0;
    this->shadowColors1D30[2] = 0;
    this->shadowColors1D30[3] = 0;
    this->skippable1D6C = 1;
    this->textSelectorCount1D50 = 6;
    this->textBoxVisible1D6D = 1;
    this->colorIndex1D64 = 0;
    this->resetText1D65 = 1;
    this->textLineIndex1D66 = 0;
    this->currentPortrait1D67 = 0xff;
    g_Supervisor.textAnm->SetAndExecuteScriptIdx(&this->textVms1534[0], 0);
    g_Supervisor.textAnm->SetAndExecuteScriptIdx(&this->textVms1534[1], 1);
    this->textVms1534[0].fontWidth = this->textVms1534[0].fontHeight = this->glyphSize1D54;
    this->textVms1534[1].fontWidth = this->textVms1534[1].fontHeight = this->glyphSize1D54;
    g_AnmManager->DrawTextLeft(&this->textVms1534[0], this->textColors1D20[static_cast<unsigned int>(this->colorIndex1D64)], this->shadowColors1D30[static_cast<unsigned int>(this->colorIndex1D64)], " ");
    g_AnmManager->DrawTextLeft(&this->textVms1534[1], this->textColors1D20[static_cast<unsigned int>(this->colorIndex1D64)], this->shadowColors1D30[static_cast<unsigned int>(this->colorIndex1D64)], " ");
}

// --- Merged from src/FrontMessageReleaseForSideCount.cpp ---

extern FrontMessageTableView *g_FrontMessagePrimaryCache;
extern FrontMessageTableView *g_FrontMessageSecondaryCache;

void FrontMessageRuntimeView::ReleaseForSideCount(int startIndex)
{
    if (primary00 == 0)
        return;

    unsigned char releasedMusic[256];
    memset(releasedMusic, 0, sizeof(releasedMusic));

    if (!g_GameManager.IsGameMode2())
    {
        int tableIndex = startIndex;
        int endIndex = static_cast<int>(static_cast<unsigned int>(startIndex) + 10u);
        if (tableIndex < endIndex)
        {
            do
            {
                if (tableIndex >= primary00->count00)
                    break;

                current04 = NativeFrontEntry(primary00, tableIndex).instructions00;
                if (current04 != 0)
                {
                    // The pre-test loop preserves the original empty-entry
                    // behavior as well as the physical loop-entry schedule.
                    while (current04->opcode02 != 0)
                    {
                        if (current04->opcode02 == 7 &&
                            NativeFrontMusicFlag(releasedMusic, current04->argument04) == 0)
                        {
                            g_Supervisor.ReleaseMusic(current04->argument04);
                            NativeFrontMusicFlag(releasedMusic, current04->argument04) = 1;
                        }

                        current04 =
                            reinterpret_cast<FrontMessageInstructionView *>(
                                reinterpret_cast<unsigned char *>(current04) +
                                current04->size03 + 4);
                    }
                }

                tableIndex = static_cast<int>(static_cast<unsigned int>(tableIndex) + 1u);
            }
            while (tableIndex < endIndex);
        }
    }
    else
    {
        g_Supervisor.ReleaseMusic(g_GameManager.frontMessageSource->musicId0C);
    }

    if (secondary0C != 0)
        g_ZunMemory.Free(secondary0C);
    g_ZunMemory.Free(primary00);

    g_FrontMessagePrimaryCache = 0;
    g_FrontMessageSecondaryCache = 0;
    Reset();
}

// --- Merged from src/FrontMessageRuntimeReset.cpp ---

int FrontMessageRuntimeView::Reset()
{
    memset(this, 0, sizeof(*this));
    currentIndex08 = -1;
    return 0;
}

// --- Merged from src/FrontMessageSetup.cpp ---

// The original text/shadow colors are independently read DWORD words in
// this FrontMessage allocation. Keep the live byte color selector without
// imposing the bounded C++ array indexing precondition.
#define FRONT_MSG_COLOR_SLOT(table, index) \
    (*reinterpret_cast<const unsigned long *>( \
        reinterpret_cast<unsigned int>(&(table)[0]) + \
        static_cast<unsigned int>(index) * sizeof((table)[0])))

void FrontMessageRuntimeView::Setup(int messageIndex, int mode)
{
    FrontMessageTableView *primary = primary00;
    FrontMessageTableView *secondary = secondary0C;

    memset(this, 0, sizeof(*this));

    primary00 = primary;
    secondary0C = secondary;

    if (mode == 1)
        primary = secondary;

    mode10 = mode;
    currentIndex08 = messageIndex;
    current04 = NativeFrontEntry(primary, messageIndex).instructions00;

    textVms1534[0].scriptIndex = -1;
    textVms1534[1].scriptIndex = -1;

    glyphSize1D54 = 24;
    textColors1D20[0] = 0x00E8F0FFUL;
    textColors1D20[1] = 0x00F0E8FFUL;
    textColors1D20[2] = 0x00E8D0FFUL;
    textColors1D20[3] = 0x00D8FFFFUL;
    shadowColors1D30[0] = 0;
    shadowColors1D30[1] = 0;
    shadowColors1D30[2] = 0;
    shadowColors1D30[3] = 0;

    skippable1D6C = 1;
    textSelectorCount1D50 = 6;
    textBoxVisible1D6D = 1;
    colorIndex1D64 = 0;
    resetText1D65 = 1;
    textLineIndex1D66 = 0;
    currentPortrait1D67 = 0xFF;

    g_Supervisor.textAnm->SetAndExecuteScriptIdx(&textVms1534[0], 0);
    g_Supervisor.textAnm->SetAndExecuteScriptIdx(&textVms1534[1], 1);

    unsigned char glyphSize = static_cast<unsigned char>(glyphSize1D54);
    textVms1534[0].fontHeight = glyphSize;
    textVms1534[0].fontWidth = glyphSize;
    textVms1534[1].fontHeight = glyphSize;
    textVms1534[1].fontWidth = glyphSize;

    g_AnmManager->DrawTextLeft(
        &textVms1534[0],
        FRONT_MSG_COLOR_SLOT(textColors1D20, colorIndex1D64),
        FRONT_MSG_COLOR_SLOT(shadowColors1D30, colorIndex1D64),
        " ");
    g_AnmManager->DrawTextLeft(
        &textVms1534[1],
        FRONT_MSG_COLOR_SLOT(textColors1D20, colorIndex1D64),
        FRONT_MSG_COLOR_SLOT(shadowColors1D30, colorIndex1D64),
        " ");
}

#undef FRONT_MSG_COLOR_SLOT
