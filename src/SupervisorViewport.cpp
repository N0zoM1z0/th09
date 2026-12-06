#define DIRECTINPUT_VERSION 0x0800
#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "Supervisor.hpp"
#include <stddef.h>
#include <math.h>
#include <windows.h>
#include <d3d8.h>
#include <d3dx8math.h>
#include "SupervisorThreadStartView.hpp"
#include "Midi.hpp"
#include "GameManagerRuntimeView.hpp"
#include "PbgArchive.hpp"
#include "ReplayManagerRuntimeView.hpp"
#include "SoundPlayer.hpp"
#include "TextHelper.hpp"
#include "ZunMemory.hpp"
#include <new>
#include <stdlib.h>
#include <dinput.h>

// --- Merged from src/SupervisorViewport.cpp ---

float __cdecl SupervisorCameraTan(float value);

// Camera methods use the actual 0xF0-byte record belonging to Supervisor.
// The global D3D device is already the real typed +0x08 member; keep the
// viewport configuration view only for its unresolved method-owner name.
typedef SupervisorCtorArrayElement SupervisorViewportConfiguration;
typedef char SupervisorViewportNativeMemberLayout[
    (sizeof(SupervisorViewportConfiguration) == 0xF0 &&
     offsetof(SupervisorViewportConfiguration, cameraPosition) == 0 &&
     offsetof(SupervisorViewportConfiguration, viewMatrix) == 0x4C &&
     offsetof(SupervisorViewportConfiguration, viewport) == 0xCC &&
     offsetof(SupervisorViewportConfiguration, screenShakeOffset) == 0xE8) ? 1 : -1];

struct SupervisorViewportView
{
    unsigned char unknown000[0x08];
    IDirect3DDevice8 *d3dDevice;
    unsigned char unknown00C[0x78 - 0x0C];
    SupervisorViewportConfiguration configurations[3];
    SupervisorViewportConfiguration *current;
    int currentIndex;

    void ApplyScreenCamera(SupervisorViewportConfiguration *configuration);
    void ApplyGameplayViewport(SupervisorViewportConfiguration *configuration);
};

typedef char SupervisorViewportDeviceAt08[
    (offsetof(SupervisorViewportView, d3dDevice) == 0x08) ? 1 : -1];
typedef char SupervisorViewportConfigurationsAt78[
    (offsetof(SupervisorViewportView, configurations) == 0x78) ? 1 : -1];
typedef char SupervisorViewportCurrentAt348[
    (offsetof(SupervisorViewportView, current) == 0x348) ? 1 : -1];
typedef char SupervisorViewportIndexAt34C[
    (offsetof(SupervisorViewportView, currentIndex) == 0x34C) ? 1 : -1];

void SupervisorViewportView::ApplyScreenCamera(
    SupervisorViewportConfiguration *configuration)
{
    float fov;
    float aspectRatio;
    float viewportMiddleWidth;
    float viewportMiddleHeight;

    if (g_AnmManager != NULL)
        g_AnmManager->FlushVertexBuffer();

    viewportMiddleWidth = (float)configuration->viewport.Width / 2.0f;
    viewportMiddleHeight = (float)configuration->viewport.Height / 2.0f;
    aspectRatio = (float)configuration->viewport.Width /
                  (float)configuration->viewport.Height;
    fov = 3.1415927f / 10.0f;
    D3DXMatrixLookAtLH(
        reinterpret_cast<D3DXMATRIX *>(&configuration->viewMatrix),
        reinterpret_cast<D3DXVECTOR3 *>(
            &Float3(viewportMiddleWidth, viewportMiddleHeight,
                    viewportMiddleHeight / SupervisorCameraTan(fov / 2.0f))),
        reinterpret_cast<D3DXVECTOR3 *>(
            &Float3(viewportMiddleWidth, viewportMiddleHeight, 0.0f)),
        reinterpret_cast<D3DXVECTOR3 *>(&Float3(0.0f, -1.0f, 0.0f)));
    D3DXMatrixPerspectiveFovLH(
        reinterpret_cast<D3DXMATRIX *>(&configuration->projectionMatrix),
        fov,
        aspectRatio,
        1.0f,
        10000.0f);
    g_Supervisor.d3dDevice->SetTransform(D3DTS_VIEW, &configuration->viewMatrix);
    g_Supervisor.d3dDevice->SetTransform(
            D3DTS_PROJECTION, &configuration->projectionMatrix);

    if (g_AnmManager != NULL) {
        g_AnmManager->frameShakeX1C = configuration->screenShakeOffset.x;
        g_AnmManager->frameShakeY20 = configuration->screenShakeOffset.y;
    }
}

void SupervisorViewportView::ApplyGameplayViewport(
    SupervisorViewportConfiguration *configuration)
{
    if (g_AnmManager != NULL)
        g_AnmManager->FlushVertexBuffer();

    Float3 lookAt = configuration->cameraLookAtOffset +
                    configuration->cameraPosition;
    Float3 eye = configuration->cameraPositionOffset +
                 configuration->cameraPosition;

    D3DXMatrixLookAtLH(
        reinterpret_cast<D3DXMATRIX *>(&configuration->viewMatrix),
        reinterpret_cast<D3DXVECTOR3 *>(&eye),
        reinterpret_cast<D3DXVECTOR3 *>(&lookAt),
        reinterpret_cast<D3DXVECTOR3 *>(&configuration->cameraUp));
    D3DXMatrixPerspectiveFovLH(
        reinterpret_cast<D3DXMATRIX *>(&configuration->projectionMatrix),
        configuration->fieldOfView,
        (float)configuration->viewport.Width /
            (float)configuration->viewport.Height,
        30.0f,
        1800.0f);
    g_Supervisor.d3dDevice->SetTransform(D3DTS_VIEW, &configuration->viewMatrix);
    g_Supervisor.d3dDevice->SetTransform(
            D3DTS_PROJECTION, &configuration->projectionMatrix);
    D3DXVec3Cross(
        reinterpret_cast<D3DXVECTOR3 *>(&configuration->cameraRight),
        reinterpret_cast<D3DXVECTOR3 *>(&configuration->cameraLookAtOffset),
        reinterpret_cast<D3DXVECTOR3 *>(&configuration->cameraUp));
    D3DXVec3Normalize(
        reinterpret_cast<D3DXVECTOR3 *>(&configuration->cameraRight),
        reinterpret_cast<D3DXVECTOR3 *>(&configuration->cameraRight));

    if (g_AnmManager != NULL) {
        g_AnmManager->frameShakeX1C = configuration->screenShakeOffset.x;
        g_AnmManager->frameShakeY20 = configuration->screenShakeOffset.y;
    }
}

void Supervisor::InitializeViewports()
{
    SupervisorViewportView *supervisor =
        reinterpret_cast<SupervisorViewportView *>(&g_Supervisor);

    supervisor->configurations[2].cameraPosition =
        Float3(0.0f, 0.0f, 1000.0f);
    supervisor->configurations[2].cameraLookAtOffset =
        Float3(0.0f, 0.0f, 0.0f);
    supervisor->configurations[2].cameraUp =
        Float3(0.0f, 1.0f, 0.0f);
    supervisor->configurations[2].fieldOfView = 3.1415927f / 6.0f;
    supervisor->configurations[2].viewport.X = 0;
    supervisor->configurations[2].viewport.Y = 0;
    supervisor->configurations[2].viewport.Width = 640;
    supervisor->configurations[2].viewport.Height = 480;
    supervisor->configurations[2].viewport.MinZ = 0.0f;
    supervisor->configurations[2].viewport.MaxZ = 1.0f;
    supervisor->configurations[2].viewportMode = 2;
    supervisor->configurations[2].cameraPositionOffset =
        Float3(0.0f, 0.0f, 0.0f);

    supervisor->configurations[0].cameraPosition =
        Float3(0.0f, 0.0f, 1000.0f);
    supervisor->configurations[0].cameraLookAtOffset =
        Float3(0.0f, 0.0f, 0.0f);
    supervisor->configurations[0].cameraUp =
        Float3(0.0f, 1.0f, 0.0f);
    supervisor->configurations[0].fieldOfView = 3.1415927f / 6.0f;
    supervisor->configurations[0].viewport.X = 16;
    supervisor->configurations[0].viewport.Y = 16;
    supervisor->configurations[0].viewport.Width = 288;
    supervisor->configurations[0].viewport.Height = 448;
    supervisor->configurations[0].viewport.MinZ = 0.0f;
    supervisor->configurations[0].viewport.MaxZ = 1.0f;
    supervisor->configurations[0].viewportMode = 0;
    supervisor->configurations[0].cameraPositionOffset =
        Float3(0.0f, 0.0f, 0.0f);

    supervisor->configurations[1].cameraPosition =
        Float3(0.0f, 0.0f, 1000.0f);
    supervisor->configurations[1].cameraLookAtOffset =
        Float3(0.0f, 0.0f, 0.0f);
    supervisor->configurations[1].cameraUp =
        Float3(0.0f, 1.0f, 0.0f);
    supervisor->configurations[1].fieldOfView = 3.1415927f / 6.0f;
    supervisor->configurations[1].viewport.X = 336;
    supervisor->configurations[1].viewport.Y = 16;
    supervisor->configurations[1].viewport.Width = 288;
    supervisor->configurations[1].viewport.Height = 448;
    supervisor->configurations[1].viewport.MinZ = 0.0f;
    supervisor->configurations[1].viewport.MaxZ = 1.0f;
    supervisor->configurations[1].viewportMode = 1;
    supervisor->configurations[1].cameraPositionOffset =
        Float3(0.0f, 0.0f, 0.0f);
}

// The three view selectors share the real contiguous 0xF0-byte
// camera array. Preserve the source's signed-to-unsigned selection.
#define TH09_VIEWPORT_NATIVE_AT(owner, ordinal) ((owner)->configurations[static_cast<unsigned int>(ordinal)])

void Supervisor::SelectSide(int index)
{
    SupervisorViewportView *supervisor =
        reinterpret_cast<SupervisorViewportView *>(this);
    supervisor->current = &TH09_VIEWPORT_NATIVE_AT(supervisor, index);
}

void Supervisor::ConfigureScreenViewport(int index)
{
    SupervisorViewportView *supervisor =
        reinterpret_cast<SupervisorViewportView *>(this);
    supervisor->current = &TH09_VIEWPORT_NATIVE_AT(supervisor, index);
    supervisor->ApplyScreenCamera(supervisor->current);
    supervisor->d3dDevice->SetViewport(&supervisor->current->viewport);
    supervisor->currentIndex = index;
}

void Supervisor::ConfigureGameplayViewport(int index)
{
    SupervisorViewportView *supervisor =
        reinterpret_cast<SupervisorViewportView *>(this);
    supervisor->current = &TH09_VIEWPORT_NATIVE_AT(supervisor, index);
    supervisor->ApplyGameplayViewport(supervisor->current);
    supervisor->d3dDevice->SetViewport(&supervisor->current->viewport);
    supervisor->currentIndex = index;
}

void Supervisor::ApplyCameraMode0()
{
    SupervisorViewportView *supervisor =
        reinterpret_cast<SupervisorViewportView *>(this);
    supervisor->ApplyScreenCamera(supervisor->current);
    supervisor->d3dDevice->SetViewport(&supervisor->current->viewport);
}

void Supervisor::ApplyCameraMode1()
{
    SupervisorViewportView *supervisor =
        reinterpret_cast<SupervisorViewportView *>(this);
    supervisor->ApplyGameplayViewport(supervisor->current);
    supervisor->d3dDevice->SetViewport(&supervisor->current->viewport);
}

#undef TH09_VIEWPORT_NATIVE_AT

// --- Merged from src/SupervisorDeletedCallback.cpp ---

namespace
{
struct DeletedMidiOutputView
{
    void PlayFile(int index);
};

// Both the exact startup caller and this full 405-byte delete callback
// own the same original Supervisor device, MIDI, startup VM and version
// fields. Keep the separate non-inline MIDI PlayFile declaration above.
typedef char DeletedDummyTimerAt384[
    (offsetof(Supervisor, dummyMidiTimer) == 0x384) ? 1 : -1];
typedef char DeletedMusicModeAt436[
    (offsetof(Supervisor, cfg) +
         offsetof(GameConfiguration, musicMode) == 0x436) ? 1 : -1];
typedef char DeletedStartupVmAt584[
    (offsetof(Supervisor, networkMessageVm) == 0x584) ? 1 : -1];
typedef char DeletedMidiAt5BC[
    (offsetof(Supervisor, midiOutput) == 0x5BC) ? 1 : -1];
typedef char DeletedVersionAt7AC[
    (offsetof(Supervisor, versionData) == 0x7AC) ? 1 : -1];
typedef char DeletedDevicesAt0C[
    (offsetof(Supervisor, dinputIface) == 0x0C &&
     offsetof(Supervisor, keyboard) == 0x10 &&
     offsetof(Supervisor, controller0) == 0x14 &&
     offsetof(Supervisor, controller1) == 0x18) ? 1 : -1];

typedef char DeletedGameManagerNativeSideAllocationOffsets[
    (offsetof(GameManagerSide, runtime) == 0x1C &&
     offsetof(GameManager, sides) == 0 &&
     sizeof(GameManagerSide) == 0x38) ? 1 : -1];
}


extern int SaveTitleScoreData();
extern void ReleaseEtamaAnm();
extern void SupervisorDeletedReleaseSubsystemC();

int SupervisorDeletedCallback(Supervisor *supervisor)
{
    Supervisor *globalSupervisor = &g_Supervisor;
    Supervisor *callbackSupervisor = supervisor;
    reinterpret_cast<SupervisorThreadStartView *>(&g_Supervisor)->ThreadClose();

    if (globalSupervisor->versionData != NULL)
    {
        g_ZunMemory.Free(globalSupervisor->versionData);
        globalSupervisor->versionData = NULL;
    }

    if (g_GameManager.sides[0].runtime != NULL)
        operator delete(g_GameManager.sides[0].runtime);
    g_GameManager.sides[0].runtime = NULL;

    if (g_GameManager.sides[1].runtime != NULL)
        operator delete(g_GameManager.sides[1].runtime);
    g_GameManager.sides[1].runtime = NULL;

    if (globalSupervisor->networkMessageVm != NULL)
    {
        operator delete(globalSupervisor->networkMessageVm);
        globalSupervisor->networkMessageVm = NULL;
    }

    g_AnmManager->ReleaseVertexBuffer();
    g_AnmManager->ReleaseAnm(0);
    g_AnmManager->ReleaseAnm(2);
    g_AnmManager->ReleaseSurface(8);

    AsciiManager::CutChain();
    g_SoundPlayer.QueueCommand(4, 0, "dummy");

    if (globalSupervisor->cfg.musicMode == 2 && globalSupervisor->midiOutput != NULL)
        reinterpret_cast<DeletedMidiOutputView *>(globalSupervisor->midiOutput)->PlayFile(30);

    g_GameManager.replayManager->Release();
    g_GameManager.replayManager = NULL;
    TextHelper::ReleaseTextBuffer();

    if (callbackSupervisor->keyboard != NULL)
        callbackSupervisor->keyboard->Unacquire();
    if (callbackSupervisor->keyboard != NULL)
    {
        callbackSupervisor->keyboard->Release();
        callbackSupervisor->keyboard = NULL;
    }

    if (callbackSupervisor->controller0 != NULL)
        callbackSupervisor->controller0->Unacquire();
    if (callbackSupervisor->controller1 != NULL)
        callbackSupervisor->controller1->Unacquire();
    if (callbackSupervisor->controller0 != NULL)
    {
        callbackSupervisor->controller0->Release();
        callbackSupervisor->controller0 = NULL;
    }
    if (callbackSupervisor->controller1 != NULL)
    {
        callbackSupervisor->controller1->Release();
        callbackSupervisor->controller1 = NULL;
    }
    if (callbackSupervisor->dinputIface != NULL)
    {
        callbackSupervisor->dinputIface->Release();
        callbackSupervisor->dinputIface = NULL;
    }

    g_PbgArchive.Release();

    if (globalSupervisor->dummyMidiTimer != NULL)
    {
        globalSupervisor->dummyMidiTimer->StopTimer();
        delete globalSupervisor->dummyMidiTimer;
        globalSupervisor->dummyMidiTimer = NULL;
    }

    SaveTitleScoreData();
    ReleaseEtamaAnm();
    SupervisorDeletedReleaseSubsystemC();
    return 0;
}
