#include "AnmVmLifecycle.hpp"
#include "TitleScreenReplayView.hpp"
#include "TitleScreenFactoryView.hpp"
#include <string.h>
#include "PlayStats.hpp"
#include "FileSystem.hpp"
#include "AnmManager.hpp"
#include "ReplayInputState.hpp"
#include "Supervisor.hpp"
#include "SoundPlayer.hpp"
#include <stddef.h>
#include <d3dx8math.h>
#include "AsciiManager.hpp"
#include "TitleNativeNameKeyboard.hpp"
#include "TitleReplayNativeSlots.hpp"
#include "TitleReplayNativeRecords.hpp"
#include "TitleScoreRecordView.hpp"
#include "AsciiGameManagerView.hpp"

// --- Merged from src/TitleScreenChangeLeaf.cpp ---

int TitleScreen::ChangeCurrentScreen(int screen)
{
    previousScreen = currentScreen;
    currentScreen = screen;
    stateTimer = 0;
    phaseTimer = 0;
    currentScreenState = 0;
    screenFrameCounter = 0;
    return 0;
}

// --- Merged from src/TitleScreenConstructor.cpp ---

TitleFactoryConstructView::TitleFactoryConstructView()
{
    config1B2BC.Initialize();
    memset(this, 0, sizeof(*this));
}

TitleMusicConstructView::TitleMusicConstructView()
{
    memset(this, 0, sizeof(*this));
}

// --- Merged from src/TitleScreenMusicRoom.cpp ---

// Target-bound TH09 music-room view embedded in the TitleScreen state owner.
// TH08 supplies the source family only; TH09 target evidence fixes all layout,
// input, rendering, audio, and file-format details used below.



typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int i32;

extern "C" void *__cdecl memcpy(void *, const void *, size_t);
extern "C" void *__cdecl memset(void *, int, size_t);
extern "C" void __cdecl free(void *);

typedef char MusicRoomAnmVmSizeIs2A4[(sizeof(AnmVm) == 0x2A4) ? 1 : -1];
typedef char MusicRoomAnmVmFlagsAt1F8[(offsetof(AnmVm, flagsWord) == 0x1F8) ? 1 : -1];
typedef char MusicRoomAnmVmInterruptAt1FE[(offsetof(AnmVm, pendingInterrupt) == 0x1FE) ? 1 : -1];
typedef char MusicRoomAnmVmPosAt208[(offsetof(AnmVm, pos) == 0x208) ? 1 : -1];

// Music-room track records are fields of the full TitleScreen.
// Their 0x292-byte POD shape is checked in TitleScreenReplayView.hpp.


typedef char MusicInputSlotSizeIs8E[(sizeof(ReplayInputState) == 0x8E) ? 1 : -1];
typedef char MusicInputFrontAt06[(offsetof(ReplayInputState, word06) == 6) ? 1 : -1];
const char *g_TitleBgmNotUnlockedWarning[8] = {
    " ***** \x92\x8D\x88\xD3 ***** ", // [0]  ***** 注意 *****
    "  \x82\xB1\x82\xCC\x8B\xC8\x82\xCD\x82\xDC\x82\xBE\x83\x51\x81\x5B\x83\x80\x92\x86\x82\xC5\x8D\xC4\x90\xB6\x82\xB3\x82\xEA\x82\xBD\x82\xB1\x82\xC6\x82\xAA\x82\xA0\x82\xE8\x82\xDC\x82\xB9\x82\xF1\x81\x42", // [1]   この曲はまだゲーム中で再生されたことがありません。
    "  \x88\xEA\x89\x9E\x92\xAE\x82\xAD\x82\xB1\x82\xC6\x82\xCD\x8F\x6F\x97\x88\x82\xDC\x82\xB7\x82\xAA\x81\x41\x8B\xC8\x96\xBC\x82\xC6\x83\x52\x83\x81\x83\x93\x83\x67\x82\xCD\x8C\xA9\x82\xE9\x82\xB1\x82\xC6\x82\xAA\x8F\x6F\x97\x88\x82\xDC\x82\xB9\x82\xF1\x81\x42", // [2]   一応聴くことは出来ますが、曲名とコメントは見ることが出来ません。
    " ",
    " ",
    " ",
    " ",
    " ",
};


typedef char MusicRoomTracksAtC934[(offsetof(TitleScreen, musicTracks) == 0xC934) ? 1 : -1];
typedef char MusicRoomSelectedAt11B74[(offsetof(TitleScreen, musicSelectedSongIndex) == 0x11B74) ? 1 : -1];
typedef char MusicRoomCountAt11B78[(offsetof(TitleScreen, musicTrackCount) == 0x11B78) ? 1 : -1];
typedef char MusicRoomListingAt11B7C[(offsetof(TitleScreen, musicListingOffset) == 0x11B7C) ? 1 : -1];
typedef char MusicRoomPausedAt11B80[(offsetof(TitleScreen, musicPaused) == 0x11B80) ? 1 : -1];
typedef char MusicRoomAnmAt11B90[(offsetof(TitleScreen, titleAnm) == 0x11B90) ? 1 : -1];
typedef char MusicRoomVmsAt11B98[(offsetof(TitleScreen, vms) == 0x11B98) ? 1 : -1];
typedef char MusicRoomEmbeddedAt11BA0[(offsetof(TitleScreen, embeddedVms) == 0x11BA0) ? 1 : -1];
typedef char MusicRoomVmCountAt1B224[(offsetof(TitleScreen, vmCount) == 0x1B224) ? 1 : -1];
typedef char MusicRoomTimerAt1B230[(offsetof(TitleScreen, stateTimer2) == 0x1B230) ? 1 : -1];

// Each music descriptor is a real 0x292-byte Title member;
// the wire script's signed index is widened to the native DWORD first.
// Unlock flags are the 32-byte original global table.

int TitleScreen::OnUpdateMusicRoom()
{
    i32 i;

    switch (currentScreenState)
    {
    case 1:
    {
        if (stateTimer2 == 2)
        {
            embeddedVms[49].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[49], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[0]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[49], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[0]);
        }
        else if (stateTimer2 == 4)
        {
            embeddedVms[50].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[50], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[1]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[50], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[1]);
        }
        else if (stateTimer2 == 6)
        {
            embeddedVms[51].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[51], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[2]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[51], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[2]);
        }
        else if (stateTimer2 == 8)
        {
            embeddedVms[52].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[52], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[3]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[52], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[3]);
        }
        else if (stateTimer2 == 10)
        {
            embeddedVms[53].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[53], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[4]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[53], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[4]);
        }
        else if (stateTimer2 == 12)
        {
            embeddedVms[54].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[54], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[5]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[54], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[5]);
        }
        else if (stateTimer2 == 14)
        {
            embeddedVms[55].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[55], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[6]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[55], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[6]);
        }
        else if (stateTimer2 == 16)
        {
            embeddedVms[56].pendingInterrupt = 1;
            if (g_PlayStatsRecord.bgmUnlocked[musicSelectedSongIndex])
                g_AnmManager->DrawTextLeft(&embeddedVms[56], 0xE0E0FF, 0x302080,
                                   musicTracks[musicSelectedSongIndex].descriptions[7]);
            else
                g_AnmManager->DrawTextLeft(&embeddedVms[56], 0xE0E0FF, 0x302080,
                                   g_TitleBgmNotUnlockedWarning[7]);
        }

        if (MoveCursorVertical(musicTrackCount))
        {
            if (keyboardSelection < musicListingOffset)
            {
                musicListingOffset = keyboardSelection;
            }
            else if (keyboardSelection >= musicListingOffset + 10)
            {
                musicListingOffset = keyboardSelection - 9;
                if (musicListingOffset < 0)
                    musicListingOffset = 0;
            }

            SetRangeSelectionInterrupts(keyboardSelection, 159, musicTrackCount);

            for (i = 0; i < musicListingOffset; i++)
                vms[159 + i].drawEnabled = 0;

            i = musicListingOffset;
            // Keep the bound distinct from the visible and hidden traversal cursors.
            const i32 visibleEnd = i + 10 < musicTrackCount ? i + 10 : musicTrackCount;
            for (; i < visibleEnd; i++)
            {
                vms[159 + i].drawEnabled = 1;
                vms[159 + i].pos.y = (float)((i - musicListingOffset + 1) * 18) + 104.0f - 20.0f;
            }
            for (i32 hiddenRow = visibleEnd; hiddenRow <= 29; hiddenRow++)
                vms[159 + hiddenRow].drawEnabled = 0;
        }

        if (g_ReplayInputStates[2].word06 & 4)
            g_Supervisor.FadeOutMusic(20.0f);

        if (g_ReplayInputStates[2].word06 & 0x200)
        {
            if (!musicPaused)
                g_SoundPlayer.QueueCommand(6, 0, "Pause");
            else
                g_SoundPlayer.QueueCommand(7, 0, "UnPause");
            musicPaused = 1 - musicPaused;
        }

        if (g_ReplayInputStates[2].word06 & 0x4000)
        {
            if (musicPaused)
                g_SoundPlayer.QueueCommand(7, 0, "UnPause");
            musicPaused = 0;
            g_Supervisor.PlayAudio(musicTracks[musicSelectedSongIndex].path, 0);
        }

        if (g_ReplayInputStates[2].word06 & 0x1001)
        {
            if (musicPaused)
                g_SoundPlayer.QueueCommand(7, 0, "UnPause");
            musicSelectedSongIndex = keyboardSelection;
            musicPaused = 0;
            g_Supervisor.PlayAudio(musicTracks[keyboardSelection].path, 0);
            stateTimer2 = 0;
            for (i = 0; i < 8; i++)
                g_Supervisor.textAnm->SetAndExecuteScriptIdx(&embeddedVms[49 + i], 6 + i);
            goto common_tail;
        }

        if ((g_ReplayInputStates[2].word06 & 0xA) != 0)
        {
            PlayMenuSound(SOUND_BACK, 0);
            stateTimer = 0;
            ChangeCurrentScreen(1);
            keyboardSelection = 5;
            return 1;
        }
        break;
    }

    case 0:
    {
        if (stateTimer2 == 0)
        {
            if (g_AnmManager->LoadSurface(0, "title/music00.png"))
                return 0;

            g_AnmManager->SetInterruptArray(vms, vmCount, 16);
            g_AnmManager->ExecuteScriptArray(vms, vmCount);

            keyboardSelection = 0;
            musicListingOffset = 0;
            currentScreenState = 0;
            stateTimer = 0;
            uiAux = 0;

            i32 fileSize;
            char *musicCmtFile = (char *)FileSystem::OpenFile("sprt/musiccmt.txt", &fileSize, 0);
            if (musicCmtFile == 0)
                return -1;

            char *cursor = musicCmtFile;
            i32 trackIndex = -1;
            // Parse the original single contiguous music-comment buffer.
            // File-relative byte offsets come from the actual cursor pair.
            while (static_cast<u32>(cursor - musicCmtFile) < (u32)fileSize)
            {
                if (*cursor == '@')
                {
                    cursor++;
                    ++trackIndex;
                    i32 charIndex = 0;

                    while (*cursor != '\n' && *cursor != '\r')
                    {
                        musicTracks[trackIndex].path[charIndex] = *cursor;
                        cursor++;
                        ++charIndex;
                        if (static_cast<u32>(cursor - musicCmtFile) >= (u32)fileSize)
                            goto parse_done;
                    }
                    while (*cursor == '\n' || *cursor == '\r')
                    {
                        cursor++;
                        if (static_cast<u32>(cursor - musicCmtFile) >= (u32)fileSize)
                            goto parse_done;
                    }

                    charIndex = 0;
                    while (*cursor != '\n' && *cursor != '\r')
                    {
                        musicTracks[trackIndex].title[charIndex] = *cursor;
                        cursor++;
                        ++charIndex;
                        if (static_cast<u32>(cursor - musicCmtFile) >= (u32)fileSize)
                            goto parse_done;
                    }
                    while (*cursor == '\n' || *cursor == '\r')
                    {
                        cursor++;
                        if (static_cast<u32>(cursor - musicCmtFile) >= (u32)fileSize)
                            goto parse_done;
                    }

                    for (i32 descriptionLine = 0; descriptionLine < 7; ++descriptionLine)
                    {
                        if (*cursor == '@')
                            break;

                        memset(musicTracks[trackIndex].descriptions[descriptionLine], 0,
                               sizeof(musicTracks[trackIndex].descriptions[descriptionLine]));
                        charIndex = 0;
                        while (*cursor != '\n' && *cursor != '\r')
                        {
                            musicTracks[trackIndex].descriptions[descriptionLine][charIndex] = *cursor;
                            cursor++;
                            ++charIndex;
                            if (static_cast<u32>(cursor - musicCmtFile) >= (u32)fileSize)
                                goto parse_done;
                        }
                        while (*cursor == '\n' || *cursor == '\r')
                        {
                            cursor++;
                            if (static_cast<u32>(cursor - musicCmtFile) >= (u32)fileSize)
                                goto parse_done;
                        }
                    }
                }
                else
                {
                    cursor++;
                }
            }

        parse_done:
            free(musicCmtFile);
            musicTrackCount = trackIndex + 1;

            if (musicTrackCount > 0)
            {
                i = 159;
                MusicRoomTrackDescriptor *musicTrack = musicTracks;
                i32 vmIndex = 0;
                i32 rowY = 18;
                do
                {
                    titleAnm->SetAndExecuteScriptIdx(&vms[159 + vmIndex], i);
                    // vmIndex is the descriptor row; i is the 159-based script id.
                    if (g_PlayStatsRecord.bgmUnlocked[vmIndex])
                    {
                        g_AnmManager->DrawTextLeft(&vms[159 + vmIndex], 0xD0E0FF, 0x302080,
                                           musicTrack->title);
                    }
                    else
                    {
                        char shortTitle[6];
                        memcpy(shortTitle, musicTrack->title, 5);
                        shortTitle[5] = '\0';
                        g_AnmManager->DrawTextLeft(&vms[159 + vmIndex], 0x80A0A0, 0x100040,
                                           "%5s \x81\x48\x81\x48\x81\x48\x81\x48"
                                           "\x81\x48\x81\x48\x81\x48\x81\x48", shortTitle);
                    }

                    vms[159 + vmIndex].pos.x = 93.0f;
                    vms[159 + vmIndex].pos.y = (float)rowY + 104.0f - 20.0f;
                    vms[159 + vmIndex].pos.z = 0.0f;
                    vms[159 + vmIndex].anchor = 3;
                    i++;
                    ++musicTrack;
                    ++vmIndex;
                    rowY += 18;
                } while (vmIndex < musicTrackCount);
            }

            SetRangeSelectionInterrupts(keyboardSelection, 159, musicTrackCount);

            for (i = 0; i < musicListingOffset; i++)
                vms[159 + i].drawEnabled = 0;

            i = musicListingOffset;
            // Keep the bound distinct from the visible and hidden traversal cursors.
            const i32 visibleEnd = i + 10 < musicTrackCount ? i + 10 : musicTrackCount;
            for (; i < visibleEnd; i++)
            {
                vms[159 + i].drawEnabled = 1;
                vms[159 + i].pos.y = (float)((i - musicListingOffset + 1) * 18) + 104.0f - 20.0f;
            }
            for (i32 hiddenRow = visibleEnd; hiddenRow <= 29; hiddenRow++)
                vms[159 + hiddenRow].drawEnabled = 0;

            musicSelectedSongIndex = keyboardSelection;
            for (i = 0; i < 8; i++)
                g_Supervisor.textAnm->SetAndExecuteScriptIdx(&embeddedVms[49 + i], 6 + i);
            musicPaused = 0;
        }

        if (stateTimer2 == 8)
        {
            currentScreenState = 1;
            stateTimer2 = 0;
        }
        goto common_tail;
    }

    default:
        break;
    }

common_tail:
    for (i = 0; i < 8; i++)
        g_AnmManager->ExecuteScript(&embeddedVms[49 + i]);
    // Retail advances these persistent signed Title state words as native
    // modulo-32 i386 INC DWORD operations after the music/ANM callbacks.
    ++stateTimer;
    ++screenFrameCounter;
    ++stateTimer2;
    return 1;
}




// The selected-song VM is a real native AnmVm in the Title's array.

int TitleScreen::DrawMusicRoom()
{
    if (currentScreenState == 1)
    {
        // The selected-song VM ordinal is the retail i386 DWORD sum:
        // signed file/UI indices are never evaluated through C++ overflow.
        i32 songVmIndex = static_cast<i32>(
            static_cast<u32>(musicSelectedSongIndex) + 159u);
        Float3 savedPosition = vms[songVmIndex].pos;
        u32 savedColor = vms[songVmIndex].color1;

        vms[songVmIndex].color1 = 0xFFFFFFFF;
        vms[songVmIndex].pos.x = 208.0f;
        vms[songVmIndex].pos.y = 293.0f;
        g_AnmManager->DrawNoRotation(&vms[songVmIndex]);

        vms[songVmIndex].pos = savedPosition;
        vms[songVmIndex].color1 = savedColor;

        for (i32 i = 0; i < 8; ++i)
            g_AnmManager->DrawNoRotation(&embeddedVms[49 + i]);
    }

    return 1;
}

// --- Merged from src/TitleScreenReplaySaveDraw.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/mainmenu.cpp MainMenu::DrawState15,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.


typedef unsigned char u8;
typedef unsigned int u32;
typedef int i32;


// The text API reads the same three-float representation through its shared view.
typedef char ReplaySdkVectorSizeIs0C[(sizeof(D3DXVECTOR3) == sizeof(Float3)) ? 1 : -1];
typedef char ReplaySdkVectorXAt0[(offsetof(D3DXVECTOR3, x) == offsetof(Float3, x)) ? 1 : -1];
typedef char ReplaySdkVectorYAt4[(offsetof(D3DXVECTOR3, y) == offsetof(Float3, y)) ? 1 : -1];
typedef char ReplaySdkVectorZAt8[(offsetof(D3DXVECTOR3, z) == offsetof(Float3, z)) ? 1 : -1];



typedef char ReplaySaveStateAt28[
    (offsetof(TitleScreen, replaySaveState) == 0x28) ? 1 : -1];
typedef char ReplaySaveTimerAt2C[
    (offsetof(TitleScreen, stateTimer) == 0x2C) ? 1 : -1];
typedef char ReplaySaveNameAt8C[
    (offsetof(TitleScreen, replayName) == 0x8C) ? 1 : -1];
typedef char ReplaySaveReplaysAt68E4[
    (offsetof(TitleScreen, replays) == 0x68E4) ? 1 : -1];
typedef char ReplaySaveSelectedAtC908[
    (offsetof(TitleScreen, selectedReplay) == 0xC908) ? 1 : -1];
typedef char ReplaySaveTimer2At1B230[
    (offsetof(TitleScreen, stateTimer2) == 0x1B230) ? 1 : -1];


extern AsciiManager g_AsciiManager;
extern char *g_TitleAlphabet;

int TitleScreen::DrawReplaySave()
{
    D3DXVECTOR3 pos(32.0f, 64.0f, 0.0f);
    int i;
    int row;
    int col;
    float scale;
    char str[16];

    // The 50 replay headers and native 6x16 name-key data belong to
    // the true Title allocation. Resolve their original 32-bit record
    // and byte addresses from live indices without an extra bounds gate.
    if (this->replaySaveState == 2)
    {
        pos.y = 90.0f;
        for (i = 0; i < TitleReplayNativeSlots::RowsPerColumn; i++)
        {
            g_AsciiManager.color = i == this->keyboardSelection ? 0xffffffff : 0xff808080;
            g_AsciiManager.AddFormatText(reinterpret_cast<Float3 *>(&pos), "No.%.2d %.8s %8s", i + 1,
                                  TH09_TITLE_NATIVE_REPLAY_RECORD(this, i).magic != 0 ? TH09_TITLE_NATIVE_REPLAY_RECORD(this, i).playerName : "--------",
                                  TH09_TITLE_NATIVE_REPLAY_RECORD(this, i).magic != 0 ? TH09_TITLE_NATIVE_REPLAY_RECORD(this, i).playTime : "--/--/--");
            pos.y += 13.0f;
        }
    }
    else if (this->replaySaveState == 3 || this->replaySaveState == 4)
    {
        // The selected replay/keyboard cursor values are signed runtime
        // DWORDs. Retail performs the displayed 1-based row and underline
        // character offset arithmetic modulo 2^32 before formatting/moving.
        row = this->selectedReplay;
        pos.y = row * 13.0f + 90.0f;
        D3DXVECTOR3 end = pos;
        end.x = end.y = 224.0f;
        if (this->stateTimer2 < 10)
        {
            pos = pos + (end - pos) * (float)this->stateTimer2 * 0.1f;
        }
        else
        {
            pos = end;
        }
        g_AsciiManager.color = 0xffffffff;
        g_AsciiManager.AddFormatText(reinterpret_cast<Float3 *>(&pos), "No.%.2d %.8s %8s", static_cast<int>(static_cast<u32>(row) + 1u), this->replayName, g_TitleScoreRecord.date);
        pos.x += static_cast<int>(
            (static_cast<u32>(this->replayNameCursor) + 6u) * 9u);
        g_AsciiManager.AddFormatText(reinterpret_cast<Float3 *>(&pos), "%.8s", "_");
        if (this->replaySaveState == 4)
        {
            pos.z = 0.0f;
            pos.y = 320.0f;
            for (row = 0; row < TitleNativeNameKeyboard::Rows; row++)
            {
                pos.x = 224.0f;
                for (col = 0; col < TitleNativeNameKeyboard::Columns; col++)
                {
                    pos.x += 12.0f;
                    float offsetX = 0.0f;
                    float offsetY = 0.0f;
                    if (this->keyboardSelection == col + row * TitleNativeNameKeyboard::Columns)
                    {
                        g_AsciiManager.color = 0xffffffc0;
                        if (this->stateTimer % 64 < 32)
                        {
                            scale = this->stateTimer % 32 * 0.025f + 1.2f;
                        }
                        else
                        {
                            scale = 2.0f - this->stateTimer % 32 * 0.025f;
                        }
                        g_AsciiManager.scaleX = scale;
                        g_AsciiManager.scaleY = scale;
                        offsetY = offsetX = (scale - 1.0f) * -8.0f;
                    }
                    else
                    {
                        g_AsciiManager.color = 0xc0c0c0c0;
                        g_AsciiManager.scaleX = 1.0f;
                        g_AsciiManager.scaleY = 1.0f;
                    }
                    D3DXVECTOR3 charPos = D3DXVECTOR3(offsetX, offsetY, 0.0f) + pos;
                    str[0] = *reinterpret_cast<const char *>(
                        reinterpret_cast<u32>(g_TitleAlphabet) +
                        static_cast<u32>(row) * TitleNativeNameKeyboard::Columns +
                        static_cast<u32>(col));
                    str[1] = 0;
                    if (row == TitleNativeNameKeyboard::LastRow)
                    {
                        if (col == TitleNativeNameKeyboard::SpaceColumn)
                        {
                            str[0] = 0x7f;
                        }
                        else if (col == TitleNativeNameKeyboard::ConfirmColumn)
                        {
                            str[0] = 0x80;
                        }
                    }
                    g_AsciiManager.AddString(reinterpret_cast<Float3 *>(&charPos), str);
                }
                pos.y += 16.0f;
            }
        }
    }
    g_AsciiManager.color = 0xffffffff;
    g_AsciiManager.isSelected = 0;
    g_AsciiManager.scaleX = 1.0f;
    g_AsciiManager.scaleY = 1.0f;
    return 1;
}

#undef TH09_TITLE_NATIVE_REPLAY_RECORD

// --- Merged from src/TitleScreenResultDraw.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/mainmenu.cpp, MainMenu::DrawState13,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.



typedef unsigned char u8;
typedef unsigned int u32;
typedef int i32;


// Result drawing sees the same complete +0x1B388 Title object as
// core, options, and replay menu/save. No duplicate prefix is allocated.

typedef char ResultDrawKeyboardAt0[
    (offsetof(TitleScreen, keyboardSelection) == 0) ? 1 : -1];
typedef char ResultDrawNameCursorAt4[
    (offsetof(TitleScreen, replayNameCursor) == 4) ? 1 : -1];
typedef char ResultDrawBankAt8[
    (offsetof(TitleScreen, nameBankIndex) == 8) ? 1 : -1];
typedef char ResultDrawSlotAtC[
    (offsetof(TitleScreen, nameSlotIndex) == 0x0C) ? 1 : -1];
typedef char ResultDrawStateAt28[
    (offsetof(TitleScreen, currentScreenState) == 0x28) ? 1 : -1];
typedef char ResultDrawTimerAt2C[
    (offsetof(TitleScreen, stateTimer) == 0x2C) ? 1 : -1];
typedef char ResultDrawScreenAt1B228[
    (offsetof(TitleScreen, currentScreen) == 0x1B228) ? 1 : -1];
typedef char ResultDrawTimer2At1B230[
    (offsetof(TitleScreen, stateTimer2) == 0x1B230) ? 1 : -1];

extern AsciiManager g_AsciiManager;
const char *g_TitleRankLabels[5] = {
    "1st",
    "2nd",
    "3rd",
    "4th",
    "5th",
};
extern char *g_TitleAlphabet;

// The native title score table is a [16][5][5] array of 0x2C-byte
// records; labels and character names are real native pointer/byte arrays.
// Scores advance by one physical five-rank row for each difficulty.

int TitleScreen::DrawResult()
{
    Float3 pos;
    int row;
    int col;
    int mask;
    int highlight;
    int alpha;
    float scale;
    char str[16];
    // Score entries are read while rendering; only the bank cursor advances.
    const TitleScoreRecordView (*scores)[5] = &g_TitleScoreTable[nameBankIndex][0];
    // Name-grid highlight offsets use the 32-bit i386 ADD/IMUL result
    // before float conversion; unsigned intermediates keep that overflow
    // behavior for every live cursor without changing the screen gates.
    if (this->currentScreen == 13)
    {
        mask = 0xff;
        highlight = 99;
    }
    else if (this->currentScreen == 14)
    {
        // The retail SHL operates on a native unsigned DWORD. In particular,
        // difficulty bit 31 is a valid mask rather than signed-left-shift UB.
        mask = static_cast<int>(1u << g_GameManager.difficulty);
        highlight = this->nameSlotIndex;
    }
    // Result-fade alpha uses the retail signed DWORD product after an
    // original i386 modulo-32 multiplication, before signed division.
    alpha = this->stateTimer2 < 30
        ? static_cast<int>(static_cast<unsigned int>(this->stateTimer2) * 255u) / 30
        : 255;
    // The alpha byte is packed into the high unsigned DWORD bits, including
    // bit 31, exactly as the original 32-bit SHL does.
    g_AsciiManager.color = mask & 1 ? (static_cast<unsigned int>(alpha) << 24) | 0xd0ffd0 : (static_cast<unsigned int>(alpha) << 24) | 0x808080;
    pos.x = 102.0f;
    pos.y = 80.0f;
    pos.z = 0.0f;
    g_AsciiManager.AddFormatText(&pos, "Easy Ranking");
    pos.y += 16.0f;
    {
        int i;

        for (i = 0; i < 5; i++)
        {
            if (mask & 1)
            {
                g_AsciiManager.color = highlight == i ? (static_cast<unsigned int>(alpha) << 24) | 0xfff0ef : (static_cast<unsigned int>(alpha) << 24) | 0xc0f0ff;
            }
            else
            {
                g_AsciiManager.color = (static_cast<unsigned int>(alpha) << 24) | 0x809090;
            }
            if (mask & 1 && highlight == i)
            {
                pos.x += static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
                g_AsciiManager.AddFormatText(&pos, "%.8s", "_");
                pos.x -= static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
            }
            g_AsciiManager.AddFormatText(&pos, "%s %.8s %.9d%d", g_TitleRankLabels[i], (*scores)[i].name, (*scores)[i].score,
                                  (char)(*scores)[i].scoreDigit);
            pos.y += 16.0f;
        }
    }
    ++scores;
    g_AsciiManager.color = mask & 2 ? (static_cast<unsigned int>(alpha) << 24) | 0xd0ffd0 : (static_cast<unsigned int>(alpha) << 24) | 0x808080;
    pos.x = 358.0f;
    pos.y = 80.0f;
    pos.z = 0.0f;
    g_AsciiManager.AddFormatText(&pos, "Normal Ranking");
    pos.y += 16.0f;
    {
        int i;
        for (i = 0; i < 5; i++)
        {
            if (mask & 2)
            {
                g_AsciiManager.color = highlight == i ? (static_cast<unsigned int>(alpha) << 24) | 0xfff0ef : (static_cast<unsigned int>(alpha) << 24) | 0xc0f0ff;
            }
            else
            {
                g_AsciiManager.color = (static_cast<unsigned int>(alpha) << 24) | 0x809090;
            }
            if (mask & 2 && highlight == i)
            {
                pos.x += static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
                g_AsciiManager.AddFormatText(&pos, "%.8s", "_");
                pos.x -= static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
            }
            g_AsciiManager.AddFormatText(&pos, "%s %.8s %.9d%d", g_TitleRankLabels[i], (*scores)[i].name, (*scores)[i].score,
                                  (char)(*scores)[i].scoreDigit);
            pos.y += 16.0f;
        }
    }
    ++scores;
    g_AsciiManager.color = mask & 4 ? (static_cast<unsigned int>(alpha) << 24) | 0xfff0d0 : (static_cast<unsigned int>(alpha) << 24) | 0x808080;
    pos.x = 102.0f;
    pos.y = 192.0f;
    pos.z = 0.0f;
    g_AsciiManager.AddFormatText(&pos, "Hard Ranking");
    pos.y += 16.0f;
    {
        int i;
        for (i = 0; i < 5; i++)
        {
            if (mask & 4)
            {
                g_AsciiManager.color = highlight == i ? (static_cast<unsigned int>(alpha) << 24) | 0xfff0ef : (static_cast<unsigned int>(alpha) << 24) | 0xc0f0ff;
            }
            else
            {
                g_AsciiManager.color = (static_cast<unsigned int>(alpha) << 24) | 0x809090;
            }
            if (mask & 4 && highlight == i)
            {
                pos.x += static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
                g_AsciiManager.AddFormatText(&pos, "%.8s", "_");
                pos.x -= static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
            }
            g_AsciiManager.AddFormatText(&pos, "%s %.8s %.9d%d", g_TitleRankLabels[i], (*scores)[i].name, (*scores)[i].score,
                                  (char)(*scores)[i].scoreDigit);
            pos.y += 16.0f;
        }
    }
    ++scores;
    g_AsciiManager.color = mask & 8 ? (static_cast<unsigned int>(alpha) << 24) | 0xffc0c0 : (static_cast<unsigned int>(alpha) << 24) | 0x808080;
    pos.x = 358.0f;
    pos.y = 192.0f;
    pos.z = 0.0f;
    g_AsciiManager.AddFormatText(&pos, "Lunatic Ranking");
    pos.y += 16.0f;
    {
        int i;
        for (i = 0; i < 5; i++)
        {
            if (mask & 8)
            {
                g_AsciiManager.color = highlight == i ? (static_cast<unsigned int>(alpha) << 24) | 0xfff0ef : (static_cast<unsigned int>(alpha) << 24) | 0xc0f0ff;
            }
            else
            {
                g_AsciiManager.color = (static_cast<unsigned int>(alpha) << 24) | 0x809090;
            }
            if (mask & 8 && highlight == i)
            {
                pos.x += static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
                g_AsciiManager.AddFormatText(&pos, "%.8s", "_");
                pos.x -= static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
            }
            g_AsciiManager.AddFormatText(&pos, "%s %.8s %.9d%d", g_TitleRankLabels[i], (*scores)[i].name, (*scores)[i].score,
                                  (char)(*scores)[i].scoreDigit);
            pos.y += 16.0f;
        }
    }
    ++scores;
    g_AsciiManager.color = mask & 16 ? (static_cast<unsigned int>(alpha) << 24) | 0xffc0f0 : (static_cast<unsigned int>(alpha) << 24) | 0x808080;
    pos.x = 102.0f;
    pos.y = 304.0f;
    pos.z = 0.0f;
    g_AsciiManager.AddFormatText(&pos, "Extra Ranking");
    pos.y += 16.0f;
    {
        int i;
        for (i = 0; i < 5; i++)
        {
            if (mask & 16)
            {
                g_AsciiManager.color = highlight == i ? (static_cast<unsigned int>(alpha) << 24) | 0xfff0ef : (static_cast<unsigned int>(alpha) << 24) | 0xc0f0ff;
            }
            else
            {
                g_AsciiManager.color = (static_cast<unsigned int>(alpha) << 24) | 0x809090;
            }
            if (mask & 16 && highlight == i)
            {
                pos.x += static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
                g_AsciiManager.AddFormatText(&pos, "%.8s", "_");
                pos.x -= static_cast<int>((static_cast<unsigned int>(this->replayNameCursor) + 4u) * 9u);
            }
            g_AsciiManager.AddFormatText(&pos, "%s %.8s %.9d%d", g_TitleRankLabels[i], (*scores)[i].name, (*scores)[i].score,
                                  (char)(*scores)[i].scoreDigit);
            pos.y += 16.0f;
        }
    }
    if (this->currentScreen == 13)
    {
    }
    else if (this->currentScreen == 14 && this->nameSlotIndex < 5 && this->currentScreenState >= 1)
    {
        pos.z = 0.0f;
        pos.y = 336.0f;
        for (row = 0; row < TitleNativeNameKeyboard::Rows; row++)
        {
            pos.x = 348.0f;
            for (col = 0; col < TitleNativeNameKeyboard::Columns; col++)
            {
                pos.x += 12.0f;
                float offsetX = 0.0f;
                float offsetY = 0.0f;
                if (this->keyboardSelection == col + row * TitleNativeNameKeyboard::Columns)
                {
                    g_AsciiManager.color = 0xffffffc0;
                    if (this->stateTimer % 64 < 32)
                    {
                        scale = this->stateTimer % 32 * 0.025f + 1.2f;
                    }
                    else
                    {
                        scale = 2.0f - this->stateTimer % 32 * 0.025f;
                    }
                    g_AsciiManager.scaleX = scale;
                    g_AsciiManager.scaleY = scale;
                    offsetY = offsetX = (scale - 1.0f) * -8.0f;
                }
                else
                {
                    g_AsciiManager.color = 0xc0c0c0c0;
                    g_AsciiManager.scaleX = 1.0f;
                    g_AsciiManager.scaleY = 1.0f;
                }
                Float3 charPos;
                charPos.x = offsetX + pos.x;
                charPos.y = offsetY + pos.y;
                charPos.z = pos.z;
                str[0] = g_TitleAlphabet[row * TitleNativeNameKeyboard::Columns + col];
                str[1] = 0;
                if (row == TitleNativeNameKeyboard::LastRow)
                {
                    if (col == TitleNativeNameKeyboard::SpaceColumn)
                    {
                        str[0] = 0x7f;
                    }
                    else if (col == TitleNativeNameKeyboard::ConfirmColumn)
                    {
                        str[0] = 0x80;
                    }
                }
                g_AsciiManager.AddString(&charPos, str);
            }
            pos.y += 16.0f;
        }
    }
    g_AsciiManager.color = 0xffffffff;
    g_AsciiManager.scaleX = 1.0f;
    g_AsciiManager.scaleY = 1.0f;
    return 1;
}
