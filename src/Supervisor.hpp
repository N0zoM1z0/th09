#pragma once

#include "GameConfiguration.hpp"
#include "Float3.hpp"
#include "SupervisorFrameQueueStorageView.hpp"
#include <d3d8.h>

#include <stddef.h>

struct IDirect3D8;
struct IDirect3DDevice8;
struct IDirectInput8A;
struct IDirectInputDevice8A;
struct HWND__;
class AnmLoaded;
struct AnmVm;
class MidiOutput;
class DummyMidiTimer;
struct AnmProjectionContextView;
struct RenderCoordinateOriginView;

struct SupervisorCtorArrayElement
{
    // D3D8 viewport state also written by InitializeD3DRendering and consumed
    // by the original gameplay/screen camera update owners.
    Float3 cameraPosition;
    Float3 cameraLookAtOffset;
    Float3 cameraUp;
    Float3 cameraForward;
    Float3 cameraRight;
    Float3 cameraPositionOffset;
    float fieldOfView;
    D3DMATRIX viewMatrix;
    D3DMATRIX projectionMatrix;
    D3DVIEWPORT8 viewport;
    int viewportMode;
    union
    {
        Float2 screenShakeOffset;
        struct { float frameOffsetX; float frameOffsetY; };
    };

    // Declaration only: the target callback is a shared/folded three-byte
    // constructor whose original owner and source mapping remain unresolved.
    SupervisorCtorArrayElement();
};

typedef char SupervisorCtorFrameOffsetsAtE8[
    (offsetof(SupervisorCtorArrayElement, cameraPosition) == 0x00 &&
     offsetof(SupervisorCtorArrayElement, cameraLookAtOffset) == 0x0C &&
     offsetof(SupervisorCtorArrayElement, cameraUp) == 0x18 &&
     offsetof(SupervisorCtorArrayElement, fieldOfView) == 0x48 &&
     offsetof(SupervisorCtorArrayElement, viewMatrix) == 0x4C &&
     offsetof(SupervisorCtorArrayElement, projectionMatrix) == 0x8C &&
     offsetof(SupervisorCtorArrayElement, viewport) == 0xCC &&
     offsetof(SupervisorCtorArrayElement, viewportMode) == 0xE4 &&
     offsetof(SupervisorCtorArrayElement, screenShakeOffset) == 0xE8 &&
     offsetof(SupervisorCtorArrayElement, frameOffsetX) == 0xE8 &&
     offsetof(SupervisorCtorArrayElement, frameOffsetY) == 0xEC) ? 1 : -1];

typedef char SupervisorCtorArrayElementSizeCheck[
    (sizeof(SupervisorCtorArrayElement) == 0xF0) ? 1 : -1];

// Original network service code reads this contiguous eight-dword interval
// from the shared Supervisor, directly before the native frame queues.
struct SupervisorNetworkFrameTiming
{
    int frameCounter;
    int confirmedFrame;
    int frameMode;
    unsigned int frameStartTime;
    unsigned int lastFrameTime;
    unsigned int waitTime;
    unsigned char unknown470[4];
    unsigned int connectionTime;
};
typedef char SupervisorNetworkFrameTimingSizeIs20[
    (sizeof(SupervisorNetworkFrameTiming) == 0x20) ? 1 : -1];

class Supervisor
{
  public:
    Supervisor();
    static int OnUpdate(Supervisor *supervisor);
    static int AddedCallback(Supervisor *supervisor);
    int UpdateNetworkService();
    static void StartupThread(Supervisor *unused);
    void TickTimer(int *current, float *subFrame);
    // The score.dat timekeepers operate on this same native Supervisor.
    void UpdatePlayTime();
    void UpdateGameTime();
    int TakeSnapshot(const char *filePath);
    int LoadConfig(char *configFile);
    int IsFogDisabled();
    int DisableFog();
    int EnableFog();
    void SetRenderState(int state, int value);
    void InitializeCriticalSections();
    void DeleteCriticalSections();
    int Is16BitTexturesForced();
    int IsWindowed();
    int IsReferenceRasterizerForced();
    int IsDirectInputDisabled();
    int IsMusicPreloaded();
    int PlayMusic(int trackId, int unused);
    int PlayAudio(char *path, int bgmUnlockIndex);
    int LoadMusic(int trackId);
    int StartLoadedMusic();
    int ReleaseMusic(int trackId);
    int StopAudio();
    int FadeOutMusic(float durationSeconds);
    int IsVsyncDisabled();
    int IsTextBackgroundDetectionDisabled();
    void InitializeViewports();
    void ConfigureGameplayViewport(int index);
    void ConfigureScreenViewport(int index);
    void SelectSide(int index);
    void ApplyCameraMode0();
    void ApplyCameraMode1();
    void EnterCriticalSectionWrapper(int id);
    void LeaveCriticalSectionWrapper(int id);
    // The original queue producer/consumer methods receive this exact
    // Supervisor object; +0x47C/+0x56C own their physical frame records.
    void InsertReceivedFrame(int side, int frame, unsigned short packedInput, short seed);
    void InsertPredictedFrame(int side, int frame, short seed);
    unsigned short PopFrame(int side, unsigned short *seed, unsigned int *predicted);
    int AreFrameQueuesSynchronized(int side);
    int IsSpeedhackDetected();
    int ClearRecordingFpsWarningState();
    void HideLoadingVms();

    // The real process instance handle published by WinMain at +0x00.
    union { HINSTANCE hInstance; unsigned char unknown000[0x04]; };
    IDirect3D8 *d3dIface;
    IDirect3DDevice8 *d3dDevice;
    IDirectInput8A *dinputIface;
    IDirectInputDevice8A *keyboard;
    // Two independent exact DirectInput owners bind the same original
    // +0x14/+0x18 controller window. The indexed controller polling path
    // consumes these records as one native 2-element i386 pointer array.
    union
    {
        struct
        {
            IDirectInputDevice8A *controller0;
            IDirectInputDevice8A *controller1;
        };
        IDirectInputDevice8A *controllers[2];
    };
    unsigned char controllerCaps[2][0x2C];
    HWND__ *hwndGameWindow;
    SupervisorCtorArrayElement cameras[3];
    // Shared D3D8 presentation record: the window, FPS, capture and surface
    // loaders all refer to these 52 bytes of the same Supervisor allocation.
    union {
        unsigned char unknown348[0x350 - 0x348];
        SupervisorCtorArrayElement *currentCamera;
        AnmProjectionContextView *anmProjectionContext;
        RenderCoordinateOriginView *renderCoordinateOrigin;
    };
    D3DPRESENT_PARAMETERS presentParameters;
    DummyMidiTimer *dummyMidiTimer;
    GameConfiguration cfg;
    // These slots are independently observed by the original 1,230-byte
    // GameManager callback and the 214-byte Supervisor loading-VM owner.
    // Twenty frame queue records plus two last-received entries have their
    // own exact original-bound push/pop owners. The complete Supervisor
    // OnUpdate boss also reads these same +0x47C/+0x56C arrays.
    int calcCount;
    union {
        unsigned char unknown458[0x478 - 0x458];
        SupervisorNetworkFrameTiming networkTiming;
    };
    int networkBusy;
    SupervisorFrameEntry frameEntries[20];
    SupervisorFrameEntry lastReceivedFrames[2];
    AnmVm *networkMessageVm;
    union { unsigned char unknown588[0x58C - 0x588]; unsigned int networkConnectStartTime; };
    int wantedState;
    int curState;
    int wantedState2;
    int value598;
    int value59C;
    unsigned char unknown5A0[4];
    int screenTransitionCountdown;
    int suppressFpsDisplay;
    int disableVsync;
    // D3D initialization publishes both refresh negotiation and the last
    // measured frame tick into this actual Supervisor storage window.
    int couldSetRefreshRate;
    int lastFrameTime;
    union { float framerateMultiplier; float gameSpeed; };
    MidiOutput *midiOutput;
    unsigned char unknown5C0[8];
    short recordedFps;
    unsigned char unknown5CA[2];
    AnmLoaded *textAnm;
    AnmLoaded *loadingAnm;
    union { volatile unsigned int volatileFlags; unsigned int flags; signed char flagsLowByte; };
    // The retail renderer writes the complete D3D8 caps record here.
    D3DCAPS8 d3dCaps;
    // Win32 thread methods use the same +0x6AC handle cell as game setup's
    // raw state resets. Preserve both native representations at one address.
    union { int runningSubthreadHandle; void *runningSubthreadHandlePtr; };
    union { unsigned char unknown6B0[4]; unsigned long runningSubthreadId; };
    int subthreadCloseRequestActive;
    int subthreadActive;
    int startupThreadState;
    // Five genuine 0x18-byte critical sections; the remaining +0x738..
    // +0x73F bytes keep their original padding/unknown allocation.
    union {
        unsigned char unknown6C0[0x740 - 0x6C0];
        CRITICAL_SECTION criticalSections[5];
    };
    int loadingVmsHaveBeenSetup;
    // The Title result/FPs callback observes six native status dwords in
    // this exact +0x77C..+0x793 window. Keep the raw cover for other owners.
    union
    {
        unsigned char unknown744[0x794 - 0x744];
        struct
        {
            unsigned char unknown744_77C[0x77C - 0x744];
            int recordingFpsWarning;
            int playbackFpsWarning;
            int recordingFpsState0;
            int recordingFpsState1;
            int recordingFpsState2;
            int recordingFpsState3;
        };
    };
    int frameState;
    unsigned int totalPlayTime;
    unsigned int systemTime;
    int exeChecksum;
    int exeSize;
    // The exact version-data loader publishes the length at +0x7A8;
    // the exact version checker consumes that same native four-byte slot.
    union { unsigned char unknown7A8[4]; unsigned int versionDataSize; };
    void *versionData;
};

typedef char SupervisorD3DAt04[
    (offsetof(Supervisor, d3dIface) == 0x04) ? 1 : -1];
typedef char SupervisorDeviceAt08[
    (offsetof(Supervisor, d3dDevice) == 0x08) ? 1 : -1];
typedef char SupervisorCtorArrayAt078[
    (offsetof(Supervisor, cameras) == 0x78) ? 1 : -1];
typedef char SupervisorNativePresentAt350[
    (offsetof(Supervisor, presentParameters) == 0x350 &&
     sizeof(((Supervisor *)0)->presentParameters) == 0x34 &&
     offsetof(Supervisor, presentParameters.BackBufferFormat) == 0x358 &&
     offsetof(Supervisor, dummyMidiTimer) == 0x384 &&
     offsetof(Supervisor, screenTransitionCountdown) == 0x5A4 &&
     offsetof(Supervisor, disableVsync) == 0x5AC &&
     offsetof(Supervisor, volatileFlags) == 0x5D4) ? 1 : -1];
typedef char SupervisorConfigAt388[
    (offsetof(Supervisor, cfg) == 0x388) ? 1 : -1];
typedef char SupervisorFrameMultiplierAt5B8[
    (offsetof(Supervisor, framerateMultiplier) == 0x5B8) ? 1 : -1];
typedef char SupervisorNativeD3DInitFields[
    (offsetof(Supervisor, couldSetRefreshRate) == 0x5B0 &&
     offsetof(Supervisor, lastFrameTime) == 0x5B4 &&
     offsetof(Supervisor, d3dCaps) == 0x5D8 &&
     sizeof(D3DCAPS8) == 0xD4) ? 1 : -1];
typedef char SupervisorFlagsAt5D4[
    (offsetof(Supervisor, volatileFlags) == 0x5D4) ? 1 : -1];
typedef char SupervisorNativeInstanceAndCriticalSections[
    (offsetof(Supervisor, hInstance) == 0 &&
     offsetof(Supervisor, criticalSections) == 0x6C0 &&
     sizeof(((Supervisor *)0)->criticalSections) == 5 * 0x18) ? 1 : -1];
typedef char SupervisorSizeIs7B0[(sizeof(Supervisor) == 0x7B0) ? 1 : -1];
// Original deleted-callback tail and config music mode are also part of this
// same global Supervisor, not a separate +0x7AC lifetime view.
typedef char SupervisorNativeVersionSuffix[
    (sizeof(Supervisor) == 0x7B0 &&
     offsetof(Supervisor, versionDataSize) == 0x7A8 &&
     offsetof(Supervisor, versionData) == 0x7AC &&
     offsetof(Supervisor, exeSize) == 0x7A4 &&
     offsetof(Supervisor, exeChecksum) == 0x7A0) ? 1 : -1];
typedef char SupervisorNativeDeletedFields[
    (offsetof(Supervisor, versionData) == 0x7AC &&
     offsetof(Supervisor, cfg) +
        offsetof(GameConfiguration, musicMode) == 0x436) ? 1 : -1];

typedef char SupervisorNativeDInputFields[
    (offsetof(Supervisor, dinputIface) == 0x0C &&
     offsetof(Supervisor, keyboard) == 0x10 &&
     offsetof(Supervisor, controller0) == 0x14 &&
     offsetof(Supervisor, controller1) == 0x18 &&
     offsetof(Supervisor, controllers) == 0x14 &&
     sizeof(((Supervisor *)0)->controllers) == 8 &&
     offsetof(Supervisor, controllerCaps) == 0x1C &&
     sizeof(((Supervisor *)0)->controllerCaps[0]) == 0x2C &&
     offsetof(Supervisor, hwndGameWindow) == 0x74 &&
     offsetof(Supervisor, cameras) == 0x78) ? 1 : -1];

typedef char SupervisorNativeStartupAndAddedFields[
    (offsetof(Supervisor, dummyMidiTimer) == 0x384 &&
     offsetof(Supervisor, networkMessageVm) == 0x584 &&
     offsetof(Supervisor, screenTransitionCountdown) == 0x5A4 &&
     offsetof(Supervisor, suppressFpsDisplay) == 0x5A8 &&
     offsetof(Supervisor, suppressFpsDisplay) == 0x5A8 &&
     offsetof(Supervisor, disableVsync) == 0x5AC &&
     offsetof(Supervisor, gameSpeed) == 0x5B8 &&
     offsetof(Supervisor, midiOutput) == 0x5BC &&
     offsetof(Supervisor, textAnm) == 0x5CC &&
     offsetof(Supervisor, loadingAnm) == 0x5D0 &&
     offsetof(Supervisor, startupThreadState) == 0x6BC) ? 1 : -1];

// Assert the entire network service's recovered slot ownership, including
// the two 0x0C*10 side queues and two published last-received records.
typedef char SupervisorNativeNetworkServiceFields[
    (offsetof(Supervisor, networkTiming) == 0x458 &&
     offsetof(Supervisor, networkTiming) +
         offsetof(SupervisorNetworkFrameTiming, frameMode) == 0x460 &&
     offsetof(Supervisor, networkTiming) +
         offsetof(SupervisorNetworkFrameTiming, connectionTime) == 0x474 &&
     offsetof(Supervisor, networkBusy) == 0x478 &&
     offsetof(Supervisor, frameEntries) == 0x47C &&
     sizeof(((Supervisor *)0)->frameEntries) == 0xF0 &&
     offsetof(Supervisor, lastReceivedFrames) == 0x56C &&
     sizeof(((Supervisor *)0)->lastReceivedFrames) == 0x18 &&
     offsetof(Supervisor, networkMessageVm) == 0x584 &&
     offsetof(Supervisor, networkConnectStartTime) == 0x588 &&
     offsetof(Supervisor, flagsLowByte) == 0x5D4) ? 1 : -1];

typedef char SupervisorNativeUpdateFields[
    (offsetof(Supervisor, calcCount) == 0x454 &&
     offsetof(Supervisor, networkBusy) == 0x478 &&
     offsetof(Supervisor, frameEntries) == 0x47C &&
     offsetof(Supervisor, lastReceivedFrames) == 0x56C &&
     offsetof(Supervisor, wantedState) == 0x58C &&
     offsetof(Supervisor, curState) == 0x590 &&
     offsetof(Supervisor, wantedState2) == 0x594 &&
     offsetof(Supervisor, flagsLowByte) == 0x5D4 &&
     offsetof(Supervisor, startupThreadState) == 0x6BC &&
     offsetof(Supervisor, frameState) == 0x794 &&
     offsetof(Supervisor, exeChecksum) == 0x7A0 &&
     offsetof(Supervisor, exeSize) == 0x7A4) ? 1 : -1];

typedef char SupervisorNativeSetupFields[
    (offsetof(Supervisor, curState) == 0x590 &&
     offsetof(Supervisor, value598) == 0x598 &&
     offsetof(Supervisor, screenTransitionCountdown) == 0x5A4 &&
     offsetof(Supervisor, loadingAnm) == 0x5D0 &&
     offsetof(Supervisor, flags) == 0x5D4 &&
     offsetof(Supervisor, runningSubthreadHandle) == 0x6AC &&
     offsetof(Supervisor, subthreadCloseRequestActive) == 0x6B4 &&
     offsetof(Supervisor, subthreadActive) == 0x6B8 &&
     offsetof(Supervisor, loadingVmsHaveBeenSetup) == 0x740 &&
     offsetof(Supervisor, totalPlayTime) == 0x798 &&
     offsetof(Supervisor, systemTime) == 0x79C) ? 1 : -1];

extern Supervisor g_Supervisor;

// Distinct startup-thread close helper at 0x0041A997 (separate from
// SupervisorThreadStartView::ThreadClose at 0x00430230).
struct SupervisorThreadCloseView : Supervisor
{
    void ThreadClose();
};
