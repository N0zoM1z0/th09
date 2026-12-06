#include "AsciiManager.hpp"
#include "AsciiInputView.hpp"
#include "AnmManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "Supervisor.hpp"
#include "Chain.hpp"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

// --- Merged from src/AsciiBossMarkerVm.cpp ---

// Boss marker slots are native four-entry AnmVm records (0x2A4 stride).
static __forceinline AnmVm &NativeAsciiBossMarker(AsciiManager *owner, int index)
{
    return *reinterpret_cast<AnmVm *>(
        reinterpret_cast<unsigned char *>(&owner->bossMarkerVms17C4[0]) +
        static_cast<unsigned int>(index) * sizeof(owner->bossMarkerVms17C4[0]));
}

void AsciiManager::SetBossMarkerInterrupt(int slot, short interrupt)
{
    NativeAsciiBossMarker(this, slot).SetInterrupt(interrupt);
}

void AsciiManager::SetBossMarkerPosition(int slot, const Float3 *position)
{
    NativeAsciiBossMarker(this, slot).pos = *position;
}

// --- Merged from src/AsciiInput.cpp ---

unsigned short AsciiInputView::IsHeld(unsigned short buttons)
{
    return held00 & buttons;
}

unsigned short AsciiInputView::WasPressed(unsigned short buttons)
{
    return pressed06 & buttons;
}

// --- Merged from src/AsciiManagerBossMarker.cpp ---

// Four native boss marker states belong to the real AsciiManager array.
void AsciiManager::SetBossMarkerState(int slot, int state)
{
    bossMarkerStates2254[slot] = state;
}

// --- Merged from src/AsciiManagerDrawHelpers.cpp ---

void AsciiManager::ResetStrings()
{
    this->numStrings = 0;
}

void PauseMenu::OnDraw()
{
    unsigned int i;

    if (!g_GameManager.inGameMenu) {
        return;
    }

    g_AnmManager->FlushVertexBuffer();
    g_Supervisor.ConfigureGameplayViewport(2);
    for (i = 0; i < 7; i++) {
        if (this->menuSprites[i].IsVisible()) {
            g_AnmManager->DrawNoRotation(&this->menuSprites[i]);
        }
    }
}

// --- Merged from src/AsciiManagerDrawStrings.cpp ---

void AsciiManager::DrawStrings()
{
    int isGui = 1;
    int i;
    // The actual 256-entry text queue consists of 0x60-byte records.
    // Move between original allocated records and file/user text bytes as
    // native modulo-32 Win32 addresses without a second C++ array view.
    AsciiManagerString *curString = &this->strings[0];
    unsigned char *text;
    float spaceWidth;

    this->largeText.visible = 1;
    this->largeText.anchor = 3;

    for (i = 0; i < this->numStrings;
         i++, curString = reinterpret_cast<AsciiManagerString *>(
             reinterpret_cast<unsigned int>(curString) + sizeof(*curString))) {
        this->largeText.pos = curString->position;
        text = (unsigned char *)curString->text;
        this->largeText.scale.x = curString->scaleX;
        this->largeText.scale.y = curString->scaleY;
        spaceWidth = this->spaceWidth * curString->scaleX;

        if (isGui != curString->isGui) {
            isGui = curString->isGui;
            g_AnmManager->FlushVertexBuffer();
            if (isGui) {
                g_Supervisor.ConfigureGameplayViewport(0);
            } else {
                g_Supervisor.ConfigureGameplayViewport(2);
            }
        }

        while (*text) {
            if (*text == '\n') {
                this->largeText.pos.y += 14.0f * curString->scaleY;
                this->largeText.pos.x = curString->position.x;
            } else if (*text == ' ') {
                this->largeText.pos.x += spaceWidth;
            } else {
                this->largeText.loadedSprite = this->asciiAnm->GetSprite(*text - ' ');
                this->largeText.color1 = curString->color;
                g_AnmManager->DrawNoRotation(&this->largeText);
                this->largeText.pos.x += spaceWidth;
            }
            text = reinterpret_cast<unsigned char *>(
                reinterpret_cast<unsigned int>(text) + 1u);
        }
    }

    if (isGui) {
        g_AnmManager->FlushVertexBuffer();
        g_Supervisor.ConfigureGameplayViewport(2);
    }
}

// --- Merged from src/AsciiManagerLifecycle.cpp ---

extern Chain g_Chain;
extern ChainElem g_AsciiManagerCalcChain;
extern ChainElem g_AsciiManagerDrawChainLowPrio;

int AsciiManager::DeletedCallback(AsciiManager *)
{
    g_AnmManager->ReleaseAnm(ANM_FILE_SLOT_ASCII);
    g_AnmManager->ReleaseAnm(ANM_FILE_SLOT_CAPTURE);
    return 0;
}

void AsciiManager::CutChain()
{
    g_Chain.Cut(&g_AsciiManagerCalcChain);
    g_Chain.Cut(&g_AsciiManagerDrawChainLowPrio);
}

// --- Merged from src/AsciiManagerReset.cpp ---

void AsciiManager::Reset()
{
    memset(&this->smallScoreText, 0, sizeof(AnmVm));
    memset(&this->popupText, 0, sizeof(AnmVm));
    memset(&this->largeText, 0, sizeof(AnmVm));
    memset(&this->strings, 0, sizeof(this->strings));
    memset(&this->pauseMenu, 0, sizeof(this->pauseMenu));
    memset(&this->menuState97C8, 0, sizeof(this->menuState97C8));
    memset(&this->scorePopups[0], 0, sizeof(this->scorePopups[0]));

    this->numStrings = 0;
    this->isGui = 0;
    this->isSelected = 0;
    this->nextScorePopupIndex = 0;
    this->resetField8294 = 0;
    this->resetField829C = 0;
    this->color = 0xFFFFFFFF;
    this->scaleX = 1.0f;
    this->scaleY = 1.0f;
    this->smallScoreText.anchor = 3;
    this->popupText.anchor = 3;
    this->asciiAnm->InitializeAndSetSprite(&this->smallScoreText, 97);
    this->asciiAnm->InitializeAndSetSprite(&this->largeText, 32);
    this->smallScoreText.pos.z = 0.1f;
    this->isSelected = 0;
    this->SetSpaceWidth(9);
}

// --- Merged from src/AsciiManagerScorePopup.cpp ---

void AsciiManager::CreateScorePopup(int playerIndex, Float3 *position, int number, unsigned long color)
{
    AsciiManagerPopup *popup;
    int characterCount;

    if (this->nextScorePopupIndex >= 100) {
        this->nextScorePopupIndex = 0;
    }

    // The real AsciiManager owns two rows of 100 live 0x38-byte
    // popup records. The side ID and rolling write index form original
    // unsigned i386 DWORD strides without an extra C++ bounds gate.
    popup = reinterpret_cast<AsciiManagerPopup *>(
        reinterpret_cast<unsigned int>(&this->scorePopups[0][0]) +
        static_cast<unsigned int>(playerIndex) * sizeof(this->scorePopups[0]) +
        static_cast<unsigned int>(this->nextScorePopupIndex) *
            sizeof(this->scorePopups[0][0]));
    popup->inUse = 1;

    characterCount = 0;
    if (number >= 0) {
        while (number != 0) {
            popup->text[characterCount] = number % 10;
            characterCount++;
            number /= 10;
        }
    } else {
        popup->text[characterCount] = 10;
        characterCount++;
    }

    if (characterCount == 0) {
        popup->text[characterCount] = 0;
        characterCount++;
    }

    popup->characterCount = characterCount;
    popup->color = color;
    popup->timer = 0;
    popup->position = *position;
    ++*reinterpret_cast<unsigned int *>(&this->nextScorePopupIndex);
}

// --- Merged from src/AsciiManagerSetup.cpp ---

void AsciiManager::SetSpaceWidth(int spaceWidth)
{
    this->spaceWidth = spaceWidth;
}

int AsciiManager::AddedCallback(AsciiManager *ascii)
{
    memset(ascii, 0, sizeof(AsciiManager));

    ascii->asciiAnm = g_AnmManager->PreloadAnm(ANM_FILE_SLOT_ASCII, "ascii.anm");
    if (ascii->asciiAnm == 0) {
        return -1;
    }

    ascii->captureAnm = g_AnmManager->PreloadAnm(ANM_FILE_SLOT_CAPTURE, "capture.anm");
    if (ascii->captureAnm == 0) {
        return -1;
    }

    ascii->Reset();
    return 0;
}

// --- Merged from src/AsciiManagerText.cpp ---

void AsciiManager::AddString(Float3 *position, const char *string)
{
    AsciiManagerString *nextString;

    if (this->numStrings >= 256) {
        return;
    }

    // The signed queue count selects one of the real 0x60-byte records.
    nextString = reinterpret_cast<AsciiManagerString *>(
        reinterpret_cast<unsigned int>(&this->strings[0]) +
        static_cast<unsigned int>(this->numStrings) * sizeof(this->strings[0]));
    ++*reinterpret_cast<unsigned int *>(&this->numStrings);

    strcpy(nextString->text, string);
    nextString->position = *position;
    nextString->color = this->color;
    nextString->scaleX = this->scaleX;
    nextString->scaleY = this->scaleY;
    nextString->isGui = this->isGui;
    nextString->isSelected = 0;
}

void AsciiManager::AddFormatText(Float3 *position, const char *fmt, ...)
{
    char buffer[512];
    va_list args;

    va_start(args, fmt);
    vsprintf(buffer, fmt, args);
    this->AddString(position, buffer);
    va_end(args);
}
