#define DIRECTINPUT_VERSION 0x0800
#include "Controller.hpp"
#include "ReplayInputState.hpp"
#include "Supervisor.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <dinput.h>
#include <string.h>
#include <stddef.h>
#include "GameWindow.hpp"
#include "GameConfiguration.hpp"
#include "GameErrorContext.hpp"

// --- Merged from src/ControllerInput.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/unsorted.cpp, ReadPad,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.


typedef unsigned char u8;
typedef signed short i16;
typedef unsigned short u16;
typedef unsigned int u32;

// The two original DirectInput device pointers reside in the native
// Supervisor's contiguous +0x14..+0x1B controller array.
typedef char ControllerNativeDeviceSlotsAt14[
    (offsetof(Supervisor, controllers) == 0x14 &&
     sizeof(((Supervisor *)0)->controllers) == 8 &&
     offsetof(Supervisor, controller0) == 0x14 &&
     offsetof(Supervisor, controller1) == 0x18) ? 1 : -1];
typedef char ControllerMappingsAt58[
    (offsetof(ReplayInputState, keyCodes58) == 0x58) ? 1 : -1];
typedef char ControllerThresholdXAt430[
    (offsetof(Supervisor, cfg) + offsetof(GameConfiguration, padXAxis) == 0x430) ? 1 : -1];
typedef char ControllerThresholdYAt432[
    (offsetof(Supervisor, cfg) + offsetof(GameConfiguration, padYAxis) == 0x432) ? 1 : -1];

namespace Controller
{
extern JOYCAPSA g_JoystickCaps[2];

// DirectInput buttons, the two Supervisor controller pointers, and
// WinMM joystick capability entries are all genuine native arrays.
// Preserve the original signed button and pad indices and early returns.





static u32 SetButtonFromDirectInputState(
    u16 *outButtons, i16 buttonIndex, u16 touhouButton, u8 *inputButtons)
{
    if (buttonIndex < 0)
        return 0;

    *outButtons |= (inputButtons[buttonIndex] & 0x80)
                       ? touhouButton
                       : 0;
    return (inputButtons[buttonIndex] & 0x80) ? touhouButton : 0;
}

static u32 SetButtonFromJoystickButtons(
    u16 *outButtons, i16 buttonIndex, u16 touhouButton, u32 inputButtons)
{
    if (buttonIndex < 0)
        return 0;

    u32 mask = 1U << buttonIndex;
    *outButtons |= (inputButtons & mask) ? touhouButton : 0;
    return (inputButtons & mask) ? touhouButton : 0;
}

u16 __fastcall GetControllerInput(int input, int pad, u16 buttons)
{
    JOYINFOEX joyInfo;
    DWORD margin;
    HRESULT hr;
    DIJOYSTATE2 state;
    ReplayInputState *playerInput;
    int retries;

    // The three actual 0x8E-byte ReplayInputState slots are shared by
    // replay recording, Player movement and the controller pollers.
    playerInput = &g_ReplayInputStates[input];
    if (g_Supervisor.controllers[0] == NULL || g_Supervisor.controllers[1] == NULL)
    {
        memset(&joyInfo, 0, sizeof(joyInfo));
        joyInfo.dwSize = sizeof(joyInfo);
        joyInfo.dwFlags = JOY_RETURNALL;
        if (joyGetPosEx(pad != 0, &joyInfo) != JOYERR_NOERROR)
        {
            return buttons;
        }
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[0], 1, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[1], 2, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[2], 4, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[3], 8, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[4], 0x10, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[5], 0x20, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[6], 0x40, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[7], 0x80, joyInfo.dwButtons);
        SetButtonFromJoystickButtons(&buttons, playerInput->keyCodes58[8], 0x100, joyInfo.dwButtons);
        margin = (g_JoystickCaps[pad].wXmax - g_JoystickCaps[pad].wXmin) / 2 / 2;
        buttons |= ((g_JoystickCaps[pad].wXmin + g_JoystickCaps[pad].wXmax) / 2 + margin < joyInfo.dwXpos) ? 0x80 : 0;
        buttons |= (joyInfo.dwXpos < (g_JoystickCaps[pad].wXmin + g_JoystickCaps[pad].wXmax) / 2 - margin) ? 0x40 : 0;
        margin = (g_JoystickCaps[pad].wYmax - g_JoystickCaps[pad].wYmin) / 2 / 2;
        buttons |= ((g_JoystickCaps[pad].wYmin + g_JoystickCaps[pad].wYmax) / 2 + margin < joyInfo.dwYpos) ? 0x20 : 0;
        buttons |= (joyInfo.dwYpos < (g_JoystickCaps[pad].wYmin + g_JoystickCaps[pad].wYmax) / 2 - margin) ? 0x10 : 0;
        return buttons;
    }
    hr = g_Supervisor.controllers[pad]->Poll();
    if (FAILED(hr))
    {
        retries = 0;
        hr = g_Supervisor.controllers[pad]->Acquire();
        while (hr == DIERR_INPUTLOST)
        {
            hr = g_Supervisor.controllers[pad]->Acquire();
            retries++;
            if (retries >= 400)
            {
                return buttons;
            }
        }
        return buttons;
    }
    memset(&state, 0, sizeof(state));
    hr = g_Supervisor.controllers[pad]->GetDeviceState(sizeof(DIJOYSTATE2), &state);
    if (FAILED(hr))
    {
        return buttons;
    }
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[0], 1, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[1], 2, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[2], 4, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[3], 8, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[4], 0x10, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[5], 0x20, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[6], 0x40, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[7], 0x80, state.rgbButtons);
    SetButtonFromDirectInputState(&buttons, playerInput->keyCodes58[8], 0x100, state.rgbButtons);
    buttons |= (state.lX > static_cast<i16>(g_Supervisor.cfg.padXAxis)) ? 0x80 : 0;
    buttons |= (state.lX < -static_cast<i16>(g_Supervisor.cfg.padXAxis)) ? 0x40 : 0;
    buttons |= (state.lY > static_cast<i16>(g_Supervisor.cfg.padYAxis)) ? 0x20 : 0;
    buttons |= (state.lY < -static_cast<i16>(g_Supervisor.cfg.padYAxis)) ? 0x10 : 0;
    return buttons;
}





} // namespace Controller

// --- Merged from src/ControllerGetInput.cpp ---

typedef unsigned char u8;
typedef unsigned short u16;

enum ControllerTouhouButton
{
    TH_BUTTON_SHOOT = 0x0001,
    TH_BUTTON_BOMB = 0x0002,
    TH_BUTTON_FOCUS = 0x0004,
    TH_BUTTON_MENU = 0x0008,
    TH_BUTTON_UP = 0x0010,
    TH_BUTTON_DOWN = 0x0020,
    TH_BUTTON_LEFT = 0x0040,
    TH_BUTTON_RIGHT = 0x0080,
    TH_BUTTON_SKIP = 0x0100,
    TH_BUTTON_Q = 0x0200,
    TH_BUTTON_S = 0x0400,
    TH_BUTTON_HOME = 0x0800,
    TH_BUTTON_ENTER = 0x1000,
    TH_BUTTON_D = 0x2000,
    TH_BUTTON_RESET = 0x4000,

    TH_BUTTON_UP_LEFT = TH_BUTTON_UP | TH_BUTTON_LEFT,
    TH_BUTTON_UP_RIGHT = TH_BUTTON_UP | TH_BUTTON_RIGHT,
    TH_BUTTON_DOWN_LEFT = TH_BUTTON_DOWN | TH_BUTTON_LEFT,
    TH_BUTTON_DOWN_RIGHT = TH_BUTTON_DOWN | TH_BUTTON_RIGHT
};

typedef char ControllerInputNativeSupervisorFields[
    (sizeof(Supervisor) == 0x7B0 &&
     offsetof(Supervisor, keyboard) == 0x10 &&
     offsetof(Supervisor, cfg) == 0x388) ? 1 : -1];

#define KEYBOARD_KEY_PRESSED(button, key) \
    ((keyboardState[(key)] & 0x80) ? (button) : 0)

#define KEYBOARD_EITHER_PRESSED(button, key1, key2) \
    (((keyboardState[(key1)] | keyboardState[(key2)]) & 0x80) ? (button) : 0)

namespace Controller
{
u16 __fastcall GetInput(int inputIndex)
{
    u8 keyboardState[256];
    u16 inputButtons = 0;

    if (g_GameWindow.isActive08 != 0)
    {
        if (g_Supervisor.keyboard == NULL)
        {
            GetKeyboardState(keyboardState);

            inputButtons =
                KEYBOARD_KEY_PRESSED(TH_BUTTON_FOCUS, VK_SHIFT) |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_BOMB, 'X') |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_SHOOT, 'Z') |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_MENU, VK_ESCAPE) |
                KEYBOARD_EITHER_PRESSED(TH_BUTTON_UP, VK_UP, VK_NUMPAD8) |
                KEYBOARD_EITHER_PRESSED(TH_BUTTON_DOWN, VK_DOWN, VK_NUMPAD2) |
                KEYBOARD_EITHER_PRESSED(TH_BUTTON_LEFT, VK_LEFT, VK_NUMPAD4) |
                KEYBOARD_EITHER_PRESSED(TH_BUTTON_RIGHT, VK_RIGHT, VK_NUMPAD6) |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_RESET, 'R') |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_D, 'D') |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_ENTER, VK_RETURN) |
                KEYBOARD_EITHER_PRESSED(TH_BUTTON_HOME, VK_HOME, 'P') |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_S, 'S') |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_Q, 'Q') |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_SKIP, VK_CONTROL) |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_DOWN_RIGHT, VK_NUMPAD3) |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_UP_RIGHT, VK_NUMPAD9) |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_DOWN_LEFT, VK_NUMPAD1) |
                KEYBOARD_KEY_PRESSED(TH_BUTTON_UP_LEFT, VK_NUMPAD7);
        }
        else
        {
            HRESULT inputResult =
                g_Supervisor.keyboard->GetDeviceState(
                    sizeof(keyboardState), keyboardState);
            inputButtons = 0;

            if (inputResult == DIERR_INPUTLOST)
            {
                g_Supervisor.keyboard->Acquire();
            }
            else if (inputResult != DI_OK)
            {
                g_Supervisor.keyboard->Acquire();
            }
            else
            {
                inputButtons =
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_FOCUS, DIK_LSHIFT) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_BOMB, DIK_X) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_SHOOT, DIK_Z) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_MENU, DIK_ESCAPE) |
                    KEYBOARD_EITHER_PRESSED(TH_BUTTON_UP, DIK_UP, DIK_NUMPAD8) |
                    KEYBOARD_EITHER_PRESSED(TH_BUTTON_DOWN, DIK_DOWN, DIK_NUMPAD2) |
                    KEYBOARD_EITHER_PRESSED(TH_BUTTON_LEFT, DIK_LEFT, DIK_NUMPAD4) |
                    KEYBOARD_EITHER_PRESSED(TH_BUTTON_RIGHT, DIK_RIGHT, DIK_NUMPAD6) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_RESET, DIK_R) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_D, DIK_D) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_ENTER, DIK_RETURN) |
                    KEYBOARD_EITHER_PRESSED(TH_BUTTON_HOME, DIK_HOME, DIK_P) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_S, DIK_S) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_Q, DIK_Q) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_SKIP, DIK_LCONTROL) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_DOWN_RIGHT, DIK_NUMPAD3) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_UP_RIGHT, DIK_NUMPAD9) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_DOWN_LEFT, DIK_NUMPAD1) |
                    KEYBOARD_KEY_PRESSED(TH_BUTTON_UP_LEFT, DIK_NUMPAD7);
            }
        }
    }

    u8 assignment = g_Supervisor.cfg.valueB7;
    if (assignment == 0 || assignment == 1)
    {
        inputButtons = GetControllerInput(
            0, assignment != 0, inputButtons);
    }

    assignment = g_Supervisor.cfg.valueB8;
    if (assignment == 0 || assignment == 1)
    {
        inputButtons = GetControllerInput(
            1, assignment != 0, inputButtons);
    }

    return inputButtons;
}
} // namespace Controller

// --- Merged from src/ControllerJoystick.cpp ---

extern GameErrorContext g_GameErrorContext;
extern const char g_NoPadFoundMessage[] = "\x8E\x67\x82\xA6\x82\xE9\x83\x70\x83\x62\x83\x68\x82\xAA\x91\xB6\x8D\xDD\x82\xB5\x82\xC8\x82\xA2\x82\xE6\x82\xA4\x82\xC5\x82\xB7\x81\x41\x8E\x63\x94\x4F\r\n"; // 使えるパッドが存在しないようです、残念\r\n

namespace Controller
{
// Target-local relocation evidence establishes two contiguous JOYCAPSA records.
// Their defining translation unit and physical ownership remain unresolved.
JOYCAPSA g_JoystickCaps[2];

unsigned short GetJoystickCaps()
{
    JOYINFOEX joystickState;

    joystickState.dwSize = sizeof(joystickState);
    joystickState.dwFlags = JOY_RETURNALL;

    if (joyGetPosEx(0, &joystickState) != MMSYSERR_NOERROR &&
        joyGetPosEx(1, &joystickState) != MMSYSERR_NOERROR)
    {
        g_GameErrorContext.Log(g_NoPadFoundMessage);
        return 1;
    }

    joyGetDevCapsA(0, &g_JoystickCaps[0], sizeof(g_JoystickCaps[0]));
    joyGetDevCapsA(1, &g_JoystickCaps[1], sizeof(g_JoystickCaps[1]));
    return 0;
}
} // namespace Controller

// --- Merged from src/ControllerState.cpp ---

unsigned char g_ControllerRawButtons[128];

unsigned char *__fastcall Controller::GetControllerState(int deviceIndex)
{
    DIJOYSTATE2 joystickState;
    JOYINFOEX joystickInfo;

    memset(g_ControllerRawButtons, 0, sizeof(g_ControllerRawButtons));

    if (g_Supervisor.controllers[deviceIndex] == NULL)
    {
        memset(&joystickInfo, 0, sizeof(joystickInfo));
        joystickInfo.dwSize = sizeof(joystickInfo);
        joystickInfo.dwFlags = JOY_RETURNALL;
        if (joyGetPosEx(0, &joystickInfo) != JOYERR_NOERROR)
            return g_ControllerRawButtons;

        DWORD buttons = joystickInfo.dwButtons;
        for (unsigned int buttonIndex = 0; buttonIndex < 32;
             ++buttonIndex, buttons >>= 1)
        {
            if (buttons & 1)
                g_ControllerRawButtons[buttonIndex] = 0x80;
        }
        return g_ControllerRawButtons;
    }

    if (g_Supervisor.controllers[deviceIndex]->Poll() < 0)
    {
        int acquireAttempts = 0;
        HRESULT result =
            g_Supervisor.controllers[deviceIndex]->Acquire();
        if (result != DIERR_INPUTLOST)
            return g_ControllerRawButtons;

        do
        {
            result = g_Supervisor.controllers[deviceIndex]->Acquire();
            ++acquireAttempts;
            if (acquireAttempts >= 400)
                return g_ControllerRawButtons;
        }
        while (result == DIERR_INPUTLOST);

        return g_ControllerRawButtons;
    }

    IDirectInputDevice8A *device =
        g_Supervisor.controllers[deviceIndex];
    device->GetDeviceState(sizeof(joystickState), &joystickState);
    memcpy(
        g_ControllerRawButtons,
        joystickState.rgbButtons,
        sizeof(g_ControllerRawButtons));
    return g_ControllerRawButtons;
}
