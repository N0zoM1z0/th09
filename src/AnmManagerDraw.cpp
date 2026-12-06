#include "AnmManager.hpp"
#include <stddef.h>
#include "AsciiManager.hpp"
#include "AnmManagerBackgroundView.hpp"
#include "VertexDiffuseXyzrhw.hpp"
#include "AnmManagerQuadCacheView.hpp"
#include "Supervisor.hpp"
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "AnmManagerRenderCacheView.hpp"
#include "AnmVmLifecycle.hpp"
#include "ZunMemory.hpp"
#include "TextHelper.hpp"
#include <stdarg.h>
#include <stdio.h>
#include <d3dx8.h>
#include "AnmMatrixRuntime.hpp"
#include <math.h>

// --- Merged from src/AnmCaptureService.cpp ---

namespace
{
struct AnmCaptureServiceView
{
    unsigned char unknown000000[0x08];
    int pendingSurfaceCapture08;
    unsigned char unknown00000C[0x2B28F0 - 0x0C];

    int pendingTextureCapture2B28F0;
    int textureSrcX2B28F4;
    int textureSrcY2B28F8;
    int textureSrcW2B28FC;
    int textureSrcH2B2900;
    int textureDstX2B2904;
    int textureDstY2B2908;
    int textureDstW2B290C;
    int textureDstH2B2910;

    int surfaceSrcX2B2914;
    int surfaceSrcY2B2918;
    int surfaceSrcW2B291C;
    int surfaceSrcH2B2920;
    int surfaceDstX2B2924;
    int surfaceDstY2B2928;
    int surfaceDstW2B292C;
    int surfaceDstH2B2930;
};

typedef char AnmCaptureServiceSurfacePendingAt08[
    (offsetof(AnmCaptureServiceView, pendingSurfaceCapture08) == 0x08) ? 1 : -1];
typedef char AnmCaptureServiceTexturePendingAt2B28F0[
    (offsetof(AnmCaptureServiceView, pendingTextureCapture2B28F0) == 0x2B28F0) ? 1 : -1];
typedef char AnmCaptureServiceTextureEndAt2B2910[
    (offsetof(AnmCaptureServiceView, textureDstH2B2910) == 0x2B2910) ? 1 : -1];
typedef char AnmCaptureServiceSurfaceEndAt2B2930[
    (offsetof(AnmCaptureServiceView, surfaceDstH2B2930) == 0x2B2930) ? 1 : -1];
}

void AnmManager::ServiceCaptureRequests()
{
    AnmCaptureServiceView *view =
        reinterpret_cast<AnmCaptureServiceView *>(this);

    if (view->pendingTextureCapture2B28F0 >= 0)
    {
        this->CaptureToTexture(
            view->pendingTextureCapture2B28F0,
            view->textureSrcX2B28F4,
            view->textureSrcY2B28F8,
            view->textureSrcW2B28FC,
            view->textureSrcH2B2900,
            view->textureDstX2B2904,
            view->textureDstY2B2908,
            view->textureDstW2B290C,
            view->textureDstH2B2910);
        view->pendingTextureCapture2B28F0 = -1;
    }

    if (view->pendingSurfaceCapture08 >= 0)
    {
        this->CaptureToSurface(
            view->pendingSurfaceCapture08,
            view->surfaceSrcX2B2914,
            view->surfaceSrcY2B2918,
            view->surfaceSrcW2B291C,
            view->surfaceSrcH2B2920,
            view->surfaceDstX2B2924,
            view->surfaceDstY2B2928,
            view->surfaceDstW2B292C,
            view->surfaceDstH2B2930);
        view->pendingSurfaceCapture08 = -1;
    }
}

// --- Merged from src/AnmLoadedExecute.cpp ---

struct AnmLoadedExecuteLayout
{
    unsigned char unknown_0000[0x10];
    AnmRawInstr **scripts;
};

struct AnmVmExecuteLayout
{
    unsigned char unknown_0000[0x208];
    Float3 position;
    unsigned char unknown_0214[6];
    short scriptIndex;
    unsigned char unknown_021C[0x6C];
    Float3 secondaryPosition;
    unsigned char unknown_0294[4];
    unsigned char fontWidth;
    unsigned char fontHeight;
};

// The original ANM script-list receiver is a native 32-bit pointer table.
// The signed script id is scaled in DWORD arithmetic, without adding a gate.
void AnmLoaded::SetAndExecuteScriptIdx(AnmVm *vm, int scriptIndex)
{
    AnmLoadedExecuteLayout *anm =
        reinterpret_cast<AnmLoadedExecuteLayout *>(this);

    vm->anmFile = this;
    vm->scriptIndex = static_cast<short>(scriptIndex);
    this->SetAndExecuteScript(vm, *reinterpret_cast<AnmRawInstr **>(
        reinterpret_cast<unsigned int>(anm->scripts) +
        static_cast<unsigned int>(scriptIndex) * sizeof(anm->scripts[0])));
}

void AnmLoaded::ExecuteAnmIdx(AnmVm *vm, int scriptIndex)
{
    AnmVmExecuteLayout *layout = reinterpret_cast<AnmVmExecuteLayout *>(vm);
    AnmLoadedExecuteLayout *anm = reinterpret_cast<AnmLoadedExecuteLayout *>(this);

    layout->scriptIndex = (short)scriptIndex;
    layout->position = Float3(0.0f, 0.0f, 0.0f);
    layout->secondaryPosition = Float3(0.0f, 0.0f, 0.0f);
    layout->fontHeight = 15;
    layout->fontWidth = 15;
    this->SetAndExecuteScript(vm, *reinterpret_cast<AnmRawInstr **>(
        reinterpret_cast<unsigned int>(anm->scripts) +
        static_cast<unsigned int>(scriptIndex) * sizeof(anm->scripts[0])));
}

// --- Merged from src/AnmLoadedHelpers.cpp ---

struct AnmLoadedGetSpriteLayout
{
    unsigned char unknown000[0x0C];
    AnmLoadedSprite *sprites;
};

typedef char AnmLoadedGetSpriteArrayAt0C[
    (offsetof(AnmLoadedGetSpriteLayout, sprites) == 0x0C) ? 1 : -1];

// Retail forms the physical sprite-record address by native unsigned
// DWORD byte arithmetic from the real loaded ANM sprite allocation.
AnmLoadedSprite *AnmLoaded::GetSprite(int spriteIndex)
{
    AnmLoadedGetSpriteLayout *anm =
        reinterpret_cast<AnmLoadedGetSpriteLayout *>(this);
    return reinterpret_cast<AnmLoadedSprite *>(
        reinterpret_cast<unsigned int>(anm->sprites) +
        static_cast<unsigned int>(spriteIndex) * sizeof(anm->sprites[0]));
}

// --- Merged from src/AnmManagerBackground.cpp ---

static __inline AnmManagerBackgroundView *BackgroundManager(AnmManager *manager)
{
    return reinterpret_cast<AnmManagerBackgroundView *>(manager);
}

void AnmManager::SetCameraMode(int mode)
{
    BackgroundManager(this)->cameraMode = (unsigned char)mode;
}

void AnmManager::SetMixColorDefault()
{
    BackgroundManager(this)->useMixColor = 0;
    BackgroundManager(this)->mixColor = 0x80808080;
}

void AnmManager::SetMixColor(unsigned long color)
{
    BackgroundManager(this)->useMixColor = 1;
    BackgroundManager(this)->mixColor = color;
}

void AnmManager::Draw2DAndFlush(AnmVm *vm)
{
    this->Draw2D(vm);
    this->FlushVertexBuffer();
}

// --- Merged from src/AnmManagerPrimitiveDraw.cpp ---

struct VertexTex1DiffuseXyzrhw
{
    float x;
    float y;
    float z;
    float rhw;
    unsigned long diffuse;
    float u;
    float v;
};

struct BackgroundQuadVertexView
{
    Float3 pos;
    unsigned char unknown0C[4];
    Float2 textureUV;
};

typedef char PrimitiveTexturedVertexSizeIs1C[(sizeof(VertexTex1DiffuseXyzrhw) == 0x1C) ? 1 : -1];
typedef char PrimitiveDiffuseVertexSizeIs14[(sizeof(VertexDiffuseXyzrhw) == 0x14) ? 1 : -1];
typedef char PrimitiveXyzTex1VertexSizeIs14[(sizeof(VertexTex1Xyz) == 0x14) ? 1 : -1];
typedef char PrimitiveXyzrhwTex1VertexSizeIs18[(sizeof(BackgroundQuadVertexView) == 0x18) ? 1 : -1];
typedef char PrimitiveXyzrhwTex1UvAt10[(offsetof(BackgroundQuadVertexView, textureUV) == 0x10) ? 1 : -1];

// Every primitive draw path uses the same native 0x2A4-byte VM as the
// ANM script interpreter and Draw3D; no independently allocated VM prefix.
typedef char PrimitiveNativeVmDrawFields[
    (offsetof(AnmVmBase, color1Script) +
         offsetof(AnmVmScriptColor, a) == 0x1F3 &&
     offsetof(AnmVmBase, flagsWord) == 0x1F8 &&
     offsetof(AnmVmBase, loadedSprite) == 0x224 &&
     sizeof(AnmVm) == 0x2A4) ? 1 : -1];

// Native D3D device is owned by the real shared Supervisor, at +0x08.
typedef char AnmPrimitiveRealDeviceAt08[
    (offsetof(Supervisor, d3dDevice) == 0x08) ? 1 : -1];

typedef AnmManagerQuadCacheView AnmManagerPrimitiveView;

typedef char PrimitiveCurrentTextureAt12880[(offsetof(AnmManagerPrimitiveView, currentTexture) == 0x12880) ? 1 : -1];
typedef char PrimitiveBlendAt12884[(offsetof(AnmManagerPrimitiveView, currentBlendMode) == 0x12884) ? 1 : -1];
typedef char PrimitiveColorOpAt12885[(offsetof(AnmManagerPrimitiveView, currentColorOp) == 0x12885) ? 1 : -1];
typedef char PrimitiveShaderAt12886[(offsetof(AnmManagerPrimitiveView, currentVertexShader) == 0x12886) ? 1 : -1];
typedef char PrimitiveZWriteAt12887[(offsetof(AnmManagerPrimitiveView, disableZWrite) == 0x12887) ? 1 : -1];
typedef char PrimitiveCurrentSpriteAt1288C[(offsetof(AnmManagerPrimitiveView, currentSprite) == 0x1288C) ? 1 : -1];
typedef char PrimitiveVertexBufferAt12890[(offsetof(AnmManagerPrimitiveView, quadVertexBuffer) == 0x12890) ? 1 : -1];
typedef char PrimitiveSoftwareVerticesAt12894[(offsetof(AnmManagerPrimitiveView, untexturedVector) == 0x12894) ? 1 : -1];
typedef char PrimitiveSpritesToDrawAt128E4[(offsetof(AnmManagerPrimitiveView, spritesToDraw) == 0x128E4) ? 1 : -1];

BackgroundQuadVertexView g_BackgroundQuadVertices[4];

static __inline AnmManagerPrimitiveView *PrimitiveManager(AnmManager *manager)
{
    return reinterpret_cast<AnmManagerPrimitiveView *>(manager);
}

static __inline Supervisor *PrimitiveSupervisor()
{
    return &g_Supervisor;
}

void AnmManager::ClearBlendMode() { PrimitiveManager(this)->currentBlendMode = 3; }
void AnmManager::ClearColorOp() { PrimitiveManager(this)->currentColorOp = 0xff; }
void AnmManager::ClearTexture() { PrimitiveManager(this)->currentTexture = NULL; }
void AnmManager::ClearSprite() { PrimitiveManager(this)->currentSprite = NULL; }
void AnmManager::ClearVertexShader() { PrimitiveManager(this)->currentVertexShader = 0xff; }
void AnmManager::ClearZWrite() { PrimitiveManager(this)->disableZWrite = 0xff; }

int AnmManager::DrawVertices(AnmVm *vmObject, VertexTex1DiffuseXyzrhw *vertices, int vertexCount)
{
    AnmManagerPrimitiveView *anm = PrimitiveManager(this);
    Supervisor *supervisor = PrimitiveSupervisor();
    if (!vmObject->IsVisible()) return -1;
    if (vmObject->drawEnabled == 0) return -1;
    if (vmObject->color1Script.a == 0) return -1;
    if (anm->spritesToDraw != 0) this->FlushVertexBuffer();
    if (anm->currentTexture != vmObject->loadedSprite->texture) {
        anm->currentTexture = reinterpret_cast<IDirect3DTexture8 *>(vmObject->loadedSprite->texture);
        supervisor->d3dDevice->SetTexture(0, anm->currentTexture);
    }
    if (anm->currentVertexShader != 3) {
        supervisor->d3dDevice->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
        anm->currentVertexShader = 3;
    }
    this->SetRenderStateForVm(vmObject);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    supervisor->d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, vertexCount - 2, vertices, sizeof(VertexTex1DiffuseXyzrhw));
    return 0;
}

int AnmManager::QueueSpriteQuad(AnmVm *vmObject, VertexTex1DiffuseXyzrhw *vertices)
{
    AnmManagerPrimitiveView *anm = PrimitiveManager(this);
    Supervisor *supervisor = PrimitiveSupervisor();
    if (!vmObject->IsVisible()) return -1;
    if (vmObject->drawEnabled == 0) return -1;
    if (vmObject->color1Script.a == 0) return -1;
    if (anm->currentTexture != vmObject->loadedSprite->texture) {
        anm->currentTexture = reinterpret_cast<IDirect3DTexture8 *>(vmObject->loadedSprite->texture);
        this->FlushVertexBuffer();
        supervisor->d3dDevice->SetTexture(0, anm->currentTexture);
    }
    if (anm->currentVertexShader != 1) {
        this->FlushVertexBuffer();
        anm->currentVertexShader = 1;
    }
    this->SetRenderStateForVm(vmObject);
    this->AddSpriteToDrawBuffer(vertices);
    return 0;
}

int AnmManager::DrawTriangleStrip(AnmVm *vm, VertexDiffuseXyzrhw *vertices, int vertexCount)
{
    AnmManagerPrimitiveView *anm = PrimitiveManager(this);
    Supervisor *supervisor = PrimitiveSupervisor();
    if (anm->spritesToDraw != 0) this->FlushVertexBuffer();
    if (anm->currentVertexShader != 4) {
        supervisor->d3dDevice->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
        anm->currentVertexShader = 4;
    }
    this->SetRenderStateForVm(vm);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_Supervisor.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    supervisor->d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, vertexCount - 2, vertices, sizeof(VertexDiffuseXyzrhw));
    g_AnmManager->ClearVertexShader();
    g_AnmManager->ClearColorOp();
    g_AnmManager->ClearBlendMode();
    g_AnmManager->ClearZWrite();
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    return 0;
}

int AnmManager::DrawTriangleFan(AnmVm *vm, VertexDiffuseXyzrhw *vertices, int vertexCount)
{
    AnmManagerPrimitiveView *anm = PrimitiveManager(this);
    Supervisor *supervisor = PrimitiveSupervisor();
    if (anm->spritesToDraw != 0) this->FlushVertexBuffer();
    if (anm->currentVertexShader != 4) {
        supervisor->d3dDevice->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
        anm->currentVertexShader = 4;
    }
    this->SetRenderStateForVm(vm);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_Supervisor.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    supervisor->d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, vertexCount - 2, vertices, sizeof(VertexDiffuseXyzrhw));
    g_AnmManager->ClearVertexShader();
    g_AnmManager->ClearColorOp();
    g_AnmManager->ClearBlendMode();
    g_AnmManager->ClearZWrite();
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    return 0;
}

int AnmManager::DrawTexturedTriangleFan(AnmVm *vmObject, VertexTex1DiffuseXyzrhw *vertices, int vertexCount)
{
    AnmManagerPrimitiveView *anm = PrimitiveManager(this);
    Supervisor *supervisor = PrimitiveSupervisor();
    if (anm->spritesToDraw != 0) this->FlushVertexBuffer();
    if (anm->currentVertexShader != 3) {
        supervisor->d3dDevice->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
        anm->currentVertexShader = 3;
    }
    this->SetRenderStateForVm(vmObject);
    if (anm->currentTexture != vmObject->loadedSprite->texture) {
        anm->currentTexture = reinterpret_cast<IDirect3DTexture8 *>(vmObject->loadedSprite->texture);
        supervisor->d3dDevice->SetTexture(0, anm->currentTexture);
    }
    g_Supervisor.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    supervisor->d3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    supervisor->d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, vertexCount - 2, vertices, sizeof(VertexTex1DiffuseXyzrhw));
    return 0;
}

void AnmManager::SetupVertexBuffer()
{
    AnmManagerPrimitiveView *anm = PrimitiveManager(this);
    void *lockedVertexBuffer;

    anm->untexturedVector[2].pos.x = -128.0f;
    anm->untexturedVector[0].pos.x = -128.0f;
    anm->untexturedVector[3].pos.x = 128.0f;
    anm->untexturedVector[1].pos.x = 128.0f;
    anm->untexturedVector[1].pos.y = -128.0f;
    anm->untexturedVector[0].pos.y = -128.0f;
    anm->untexturedVector[3].pos.y = 128.0f;
    anm->untexturedVector[2].pos.y = 128.0f;
    anm->untexturedVector[3].pos.z = 0.0f;
    anm->untexturedVector[2].pos.z = 0.0f;
    anm->untexturedVector[1].pos.z = 0.0f;
    anm->untexturedVector[0].pos.z = 0.0f;
    anm->untexturedVector[2].textureUV.x = 0.0f;
    anm->untexturedVector[0].textureUV.x = 0.0f;
    anm->untexturedVector[3].textureUV.x = 1.0f;
    anm->untexturedVector[1].textureUV.x = 1.0f;
    anm->untexturedVector[1].textureUV.y = 0.0f;
    anm->untexturedVector[0].textureUV.y = 0.0f;
    anm->untexturedVector[3].textureUV.y = 1.0f;
    anm->untexturedVector[2].textureUV.y = 1.0f;

    g_BackgroundQuadVertices[0].pos = anm->untexturedVector[0].pos;
    g_BackgroundQuadVertices[1].pos = anm->untexturedVector[1].pos;
    g_BackgroundQuadVertices[2].pos = anm->untexturedVector[2].pos;
    g_BackgroundQuadVertices[3].pos = anm->untexturedVector[3].pos;
    g_BackgroundQuadVertices[0].textureUV = anm->untexturedVector[0].textureUV;
    g_BackgroundQuadVertices[1].textureUV = anm->untexturedVector[1].textureUV;
    g_BackgroundQuadVertices[2].textureUV = anm->untexturedVector[2].textureUV;
    g_BackgroundQuadVertices[3].textureUV = anm->untexturedVector[3].textureUV;

    PrimitiveSupervisor()->d3dDevice->CreateVertexBuffer(
        sizeof(anm->untexturedVector), 0, D3DFVF_XYZ | D3DFVF_TEX1,
        D3DPOOL_MANAGED, &anm->quadVertexBuffer);
    anm->quadVertexBuffer->Lock(0, 0, reinterpret_cast<BYTE **>(&lockedVertexBuffer), 0);
    memcpy(lockedVertexBuffer, anm->untexturedVector, sizeof(anm->untexturedVector));
    anm->quadVertexBuffer->Unlock();
    PrimitiveSupervisor()->d3dDevice->SetStreamSource(
        0, PrimitiveManager(g_AnmManager)->quadVertexBuffer,
        sizeof(VertexTex1Xyz));
}

// --- Merged from src/AnmManagerReleaseSurfaces.cpp ---

struct AnmManagerReleaseSurfacesView
{
    unsigned char unknown000[0x123FC];
    IDirect3DSurface8 *surfaces123FC[32];
};

typedef char AnmReleaseSurfacesPrimaryAt123FC[
    (offsetof(AnmManagerReleaseSurfacesView, surfaces123FC) == 0x123FC) ? 1 : -1];

void AnmManager::ReleaseSurfaces()
{
    AnmManagerReleaseSurfacesView *view =
        reinterpret_cast<AnmManagerReleaseSurfacesView *>(this);
    for (int i = 0; i < 32; ++i)
    {
        if (view->surfaces123FC[i] != 0)
        {
            view->surfaces123FC[i]->Release();
            view->surfaces123FC[i] = 0;
        }
    }
}

// --- Merged from src/AnmManagerStateReset.cpp ---

// The ANM debug counters are native members at +0x0C..+0x18; the same
// allocation's +0x12888 camera flag belongs to the shared render cache.
typedef char AnmManagerNativeFrameDebugAndCamera[
    (offsetof(AnmManager, scriptsStartedThisFrame0C) == 0x0C &&
     offsetof(AnmManager, scriptsExecutedThisFrame10) == 0x10 &&
     offsetof(AnmManager, renderStateChangesThisFrame14) == 0x14 &&
     offsetof(AnmManager, flushesThisFrame18) == 0x18 &&
     offsetof(AnmManagerRenderCacheView, cameraMode) == 0x12888) ? 1 : -1];

void AnmManager::ResetFrameDebugInfo()
{
    // Preserve the original store ordering: +0x10, +0x14, +0x0C, +0x18.
    scriptsExecutedThisFrame10 = 0;
    renderStateChangesThisFrame14 = 0;
    scriptsStartedThisFrame0C = 0;
    flushesThisFrame18 = 0;
}

void AnmManager::ClearCameraSettings()
{
    reinterpret_cast<AnmManagerRenderCacheView *>(this)->cameraMode = 0xff;
}

// --- Merged from src/AnmManagerUtility.cpp ---

// DrawTextLeft/Centered traverse the same 0x2A4 ANM VM and 0x44 sprite
// that the exact 9776-byte interpreter, loader and SetSprite already use.
typedef char AnmNativeTextSpriteAndVmOffsets[
    (sizeof(AnmVm) == 0x2A4 &&
     sizeof(AnmLoadedSprite) == 0x44 &&
     offsetof(AnmVm, flagsWord) == 0x1F8 &&
     offsetof(AnmVm, loadedSprite) == 0x224 &&
     offsetof(AnmVm, fontWidth) == 0x298 &&
     offsetof(AnmVm, fontHeight) == 0x299 &&
     offsetof(AnmLoadedSprite, startPixelX08) == 0x08 &&
     offsetof(AnmLoadedSprite, textureWidth1C) == 0x1C &&
     offsetof(AnmLoadedSprite, widthPx) == 0x34 &&
     offsetof(AnmLoadedSprite, scaleX38) == 0x38) ? 1 : -1];

struct AnmSurfaceInfoView
{
    unsigned int Width;
    unsigned int Height;
    unsigned char unknown008[0x0C];
};

typedef char AnmSurfaceInfoSizeIs14[
    (sizeof(AnmSurfaceInfoView) == 0x14) ? 1 : -1];

struct AnmManagerSurfaceView
{
    unsigned char unknown000[0x123FC];
    IDirect3DSurface8 *surfaces[32];
    IDirect3DSurface8 *surfacesBis[32];
    unsigned char *surfaceData[32];
    int surfaceDataSizes[32];
    AnmSurfaceInfoView surfaceInfo[32];
};

typedef char AnmSurfacePrimaryAt123FC[
    (offsetof(AnmManagerSurfaceView, surfaces) == 0x123FC) ? 1 : -1];
typedef char AnmSurfaceSecondaryAt1247C[
    (offsetof(AnmManagerSurfaceView, surfacesBis) == 0x1247C) ? 1 : -1];
typedef char AnmSurfaceDataAt124FC[
    (offsetof(AnmManagerSurfaceView, surfaceData) == 0x124FC) ? 1 : -1];
typedef char AnmSurfaceDataSizesAt1257C[
    (offsetof(AnmManagerSurfaceView, surfaceDataSizes) == 0x1257C) ? 1 : -1];
typedef char AnmSurfaceInfoAt125FC[
    (offsetof(AnmManagerSurfaceView, surfaceInfo) == 0x125FC) ? 1 : -1];

struct AnmSurfaceTextureEntryView
{
    IDirect3DTexture8 *texture;
    unsigned char *rawData;
    int size;
};

typedef char AnmSurfaceTextureEntrySizeIs0C[
    (sizeof(AnmSurfaceTextureEntryView) == 0x0C) ? 1 : -1];

struct AnmSurfaceSlotView
{
    unsigned char unknown000[0x38];
    AnmSurfaceTextureEntryView *textures;
    unsigned char unknown03C[0x120 - 0x3C];
};

typedef char AnmSurfaceSlotSizeIs120[
    (sizeof(AnmSurfaceSlotView) == 0x120) ? 1 : -1];
typedef char AnmSurfaceSlotTexturesAt38[
    (offsetof(AnmSurfaceSlotView, textures) == 0x38) ? 1 : -1];


static __inline AnmManagerSurfaceView *SurfaceManager(AnmManager *manager)
{
    return reinterpret_cast<AnmManagerSurfaceView *>(manager);
}

static __inline AnmSurfaceSlotView *SurfaceSlots(AnmManager *manager)
{
    return reinterpret_cast<AnmSurfaceSlotView *>(manager);
}

// The four original Manager surface arrays have different real bases and
// strides (0x04-byte pointers versus 0x14-byte D3D descriptors); the
// capture-ANM file-slot records have their own 0x120-byte stride. Keep every
// repeated live source read and use native Win32 DWORD address arithmetic
// for each signed selector, without adding bounds checks or new pools.
template <typename T>
static __forceinline T &NativeAnmSurfaceSlot(T *records, int index)
{
    return *reinterpret_cast<T *>(
        reinterpret_cast<unsigned int>(records) +
        static_cast<unsigned int>(index) * sizeof(T));
}

void AnmManager::DrawTextInner(
    IDirect3DTexture8 *outTexture, int x, int y, int width, int height,
    int fontWidth, int fontHeight, unsigned long textColor,
    unsigned long outlineColor, const char *buffer, float scaleFactorX,
    float scaleFactorY)
{
    if (fontWidth <= 0)
        fontWidth = 15;
    if (fontHeight <= 0)
        fontHeight = 15;

    if (fontWidth > 8)
    {
        TextHelper::RenderTextToTextureBold(
            x, y, width, height, fontWidth * scaleFactorX,
            fontHeight * scaleFactorY, textColor, outlineColor, buffer,
            outTexture);
    }
    else
    {
        TextHelper::RenderTextToTexture(
            x, y, width, height, 8, 8, textColor, outlineColor, buffer,
            outTexture);
    }
}

void AnmManager::DrawTextLeft(
    AnmVm *vmObject, unsigned long textColor, unsigned long shadowColor,
    const char *format, ...)
{
    char buffer[128];
    AnmVm *vm = vmObject;
    int fontWidth = vm->fontWidth;
    va_list args;

    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);

    AnmLoadedSprite *sprite = vm->loadedSprite;
    this->DrawTextInner(
        static_cast<IDirect3DTexture8 *>(sprite->texture), sprite->startPixelX08,
        sprite->startPixelY0C, sprite->textureWidth1C, sprite->textureHeight18,
        fontWidth, vm->fontHeight, textColor, shadowColor, buffer,
        sprite->scaleX38, sprite->scaleY3C);
    vm->flagsWord |= 1;
}

void AnmManager::DrawTextCentered(
    AnmVm *vmObject, unsigned long textColor, unsigned long shadowColor,
    const char *format, ...)
{
    char buffer[68];
    AnmVm *vm = vmObject;
    int fontWidth = vm->fontWidth <= 0 ? 15 : vm->fontWidth;
    va_list args;

    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);

    unsigned int textLength = strlen(buffer);
    AnmLoadedSprite *sprite = vm->loadedSprite;
    int x = sprite->startPixelX08 +
        sprite->widthPx * sprite->scaleX38 / 2.0f -
        static_cast<float>(textLength) * fontWidth *
            sprite->scaleX38 / 4.0f;
    this->DrawTextInner(
        static_cast<IDirect3DTexture8 *>(sprite->texture), x, sprite->startPixelY0C,
        sprite->textureWidth1C, sprite->textureHeight18, fontWidth, vm->fontHeight,
        textColor, shadowColor, buffer, sprite->scaleX38,
        sprite->scaleY3C);
    vm->flagsWord |= 1;
}

void AnmManager::ReleaseSurface(int surfaceIndex)
{
    AnmManagerSurfaceView *manager = SurfaceManager(this);
    if (NativeAnmSurfaceSlot(manager->surfaces, surfaceIndex) != NULL)
    {
        NativeAnmSurfaceSlot(manager->surfaces, surfaceIndex)->Release();
        NativeAnmSurfaceSlot(manager->surfaces, surfaceIndex) = NULL;
    }
    if (NativeAnmSurfaceSlot(manager->surfacesBis, surfaceIndex) != NULL)
    {
        NativeAnmSurfaceSlot(manager->surfacesBis, surfaceIndex)->Release();
        NativeAnmSurfaceSlot(manager->surfacesBis, surfaceIndex) = NULL;
    }
    if (NativeAnmSurfaceSlot(manager->surfaceData, surfaceIndex) != NULL)
        g_ZunMemory.Free(NativeAnmSurfaceSlot(manager->surfaceData, surfaceIndex));
    NativeAnmSurfaceSlot(manager->surfaceData, surfaceIndex) = NULL;
}

void AnmManager::CopySurfaceToBackbuffer(
    int surfaceIndex, int left, int top, int x, int y)
{
    if (NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfacesBis, surfaceIndex) == NULL)
        return;

    IDirect3DSurface8 *destSurface;
    if (g_Supervisor.d3dDevice->GetBackBuffer(
            0, D3DBACKBUFFER_TYPE_MONO, &destSurface) != D3D_OK)
        return;

    if (NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex) == NULL)
    {
        if (g_Supervisor.d3dDevice->CreateRenderTarget(
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Width,
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Height,
                g_Supervisor.presentParameters.BackBufferFormat,
                D3DMULTISAMPLE_NONE, TRUE,
                &NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex)) != D3D_OK)
        {
            if (g_Supervisor.d3dDevice->CreateImageSurface(
                    NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Width,
                    NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Height,
                    g_Supervisor.presentParameters.BackBufferFormat,
                    &NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex)) != D3D_OK)
            {
                destSurface->Release();
                return;
            }
        }
        if (D3DXLoadSurfaceFromSurface(
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex), NULL, NULL,
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfacesBis, surfaceIndex), NULL, NULL, 1, 0) != D3D_OK)
        {
            destSurface->Release();
            return;
        }
    }

    RECT sourceRect;
    POINT destPoint;
    sourceRect.left = left;
    sourceRect.top = top;
    sourceRect.right = NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Width;
    sourceRect.bottom = NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Height;
    destPoint.x = x;
    destPoint.y = y;
    g_Supervisor.d3dDevice->CopyRects(
        NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex), &sourceRect, 1, destSurface,
        &destPoint);
    destSurface->Release();
}

void AnmManager::CopySurfaceToBackbuffer2(
    int surfaceIndex, int rectX, int rectY, int rectLeft, int rectTop,
    int width, int height)
{
    if (NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfacesBis, surfaceIndex) == NULL)
        return;

    IDirect3DSurface8 *backbuffer;
    if (g_Supervisor.d3dDevice->GetBackBuffer(
            0, D3DBACKBUFFER_TYPE_MONO, &backbuffer) != D3D_OK)
        return;

    if (NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex) == NULL)
    {
        if (g_Supervisor.d3dDevice->CreateRenderTarget(
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Width,
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Height,
                g_Supervisor.presentParameters.BackBufferFormat,
                D3DMULTISAMPLE_NONE, TRUE,
                &NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex)) != D3D_OK)
        {
            if (g_Supervisor.d3dDevice->CreateImageSurface(
                    NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Width,
                    NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaceInfo, surfaceIndex).Height,
                    g_Supervisor.presentParameters.BackBufferFormat,
                    &NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex)) != D3D_OK)
            {
                backbuffer->Release();
                return;
            }
        }
        if (D3DXLoadSurfaceFromSurface(
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex), NULL, NULL,
                NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfacesBis, surfaceIndex), NULL, NULL, 1, 0) != D3D_OK)
        {
            backbuffer->Release();
            return;
        }
    }

    RECT rect;
    POINT point;
    rect.left = rectLeft;
    rect.top = rectTop;
    rect.right = rectLeft + width;
    rect.bottom = rectTop + height;
    point.x = rectX;
    point.y = rectY;
    g_Supervisor.d3dDevice->CopyRects(
        NativeAnmSurfaceSlot(reinterpret_cast<AnmManagerSurfaceView *>(this)->surfaces, surfaceIndex), &rect, 1, backbuffer, &point);
    backbuffer->Release();
}

void AnmManager::CaptureToTexture(
    int captureAnmIndex, int srcX, int srcY, int srcW, int srcH,
    int dstX, int dstY, int dstW, int dstH)
{
    if (NativeAnmSurfaceSlot(SurfaceSlots(this), captureAnmIndex).textures[0].texture == NULL)
        return;

    this->FlushVertexBuffer();

    IDirect3DSurface8 *backbuffer;
    if (g_Supervisor.d3dDevice->GetBackBuffer(
            0, D3DBACKBUFFER_TYPE_MONO, &backbuffer) != D3D_OK)
        return;

    IDirect3DSurface8 *textureSurface;
    if (NativeAnmSurfaceSlot(SurfaceSlots(this), captureAnmIndex).textures[0].texture->GetSurfaceLevel(
            0, &textureSurface) != D3D_OK)
    {
        backbuffer->Release();
        return;
    }

    RECT srcRect;
    RECT dstRect;
    srcRect.left = srcX;
    srcRect.top = srcY;
    srcRect.right = srcX + srcW;
    srcRect.bottom = srcY + srcH;
    dstRect.left = dstX;
    dstRect.top = dstY;
    dstRect.right = dstX + dstW;
    dstRect.bottom = dstY + dstH;

    if (D3DXLoadSurfaceFromSurface(
            textureSurface, NULL, &dstRect, backbuffer, NULL, &srcRect,
            static_cast<unsigned long>(-1), 0) != D3D_OK)
    {
        textureSurface->Release();
        backbuffer->Release();
        return;
    }

    textureSurface->Release();
    backbuffer->Release();
}

void AnmManager::CaptureToSurface(
    int captureSurfaceIndex, int srcX, int srcY, int srcW, int srcH,
    int dstX, int dstY, int dstW, int dstH)
{
    AnmManagerSurfaceView *manager = SurfaceManager(this);
    this->FlushVertexBuffer();

    if (NativeAnmSurfaceSlot(manager->surfaces, captureSurfaceIndex) != NULL)
        this->ReleaseSurface(captureSurfaceIndex);

    RECT srcRect;
    RECT dstRect;
    srcRect.left = srcX;
    srcRect.top = srcY;
    srcRect.right = srcX + srcW;
    srcRect.bottom = srcY + srcH;
    dstRect.left = dstX;
    dstRect.top = dstY;
    dstRect.right = dstX + dstW;
    dstRect.bottom = dstY + dstH;

    IDirect3DSurface8 *backbuffer;
    if (g_Supervisor.d3dDevice->GetBackBuffer(
            0, D3DBACKBUFFER_TYPE_MONO, &backbuffer) != D3D_OK)
        return;

    NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Width = dstW;
    NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Height = dstH;

    if (g_Supervisor.d3dDevice->CreateRenderTarget(
            NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Width,
            NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Height,
            g_Supervisor.presentParameters.BackBufferFormat,
            D3DMULTISAMPLE_NONE, TRUE,
            &NativeAnmSurfaceSlot(manager->surfaces, captureSurfaceIndex)) != D3D_OK)
    {
        if (g_Supervisor.d3dDevice->CreateImageSurface(
                NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Width,
                NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Height,
                g_Supervisor.presentParameters.BackBufferFormat,
                &NativeAnmSurfaceSlot(manager->surfaces, captureSurfaceIndex)) != D3D_OK)
            goto out;
    }

    if (g_Supervisor.d3dDevice->CreateImageSurface(
            NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Width,
            NativeAnmSurfaceSlot(manager->surfaceInfo, captureSurfaceIndex).Height,
            g_Supervisor.presentParameters.BackBufferFormat,
            &NativeAnmSurfaceSlot(manager->surfacesBis, captureSurfaceIndex)) != D3D_OK)
        goto out;

    if (D3DXLoadSurfaceFromSurface(
            NativeAnmSurfaceSlot(manager->surfaces, captureSurfaceIndex), NULL, &dstRect,
            backbuffer, NULL, &srcRect, static_cast<unsigned long>(-1),
            0) != D3D_OK)
        goto out;

    D3DXLoadSurfaceFromSurface(
        NativeAnmSurfaceSlot(manager->surfacesBis, captureSurfaceIndex), NULL, NULL,
        NativeAnmSurfaceSlot(manager->surfaces, captureSurfaceIndex), NULL, NULL,
        static_cast<unsigned long>(-1), 0);

out:
    if (backbuffer != NULL)
    {
        backbuffer->Release();
        backbuffer = NULL;
    }
}

// --- Merged from src/AnmManagerVertexBuffer.cpp ---

// The exact 31-byte ReleaseVertexBuffer leaf consumes the same native
// +0x12890 D3D vertex buffer as ANM primitive setup and 3D rendering.
typedef char AnmManagerVertexBufferAt12890[
    (offsetof(AnmManagerQuadCacheView, quadVertexBuffer) == 0x12890) ? 1 : -1];

void AnmManager::ReleaseVertexBuffer()
{
    AnmManagerQuadCacheView *manager =
        reinterpret_cast<AnmManagerQuadCacheView *>(this);
    if (manager->quadVertexBuffer != NULL)
    {
        manager->quadVertexBuffer->Release();
        manager->quadVertexBuffer = NULL;
    }
}

// --- Merged from src/AnmMatrixRuntime.cpp ---

AnmMatrixRuntime *AnmMatrixRuntime::SetIdentity()
{
    this->m[0][1] = this->m[0][2] = this->m[0][3] =
    this->m[1][0] = this->m[1][2] = this->m[1][3] =
    this->m[2][0] = this->m[2][1] = this->m[2][3] =
    this->m[3][0] = this->m[3][1] = this->m[3][2] = 0.0f;
    this->m[0][0] = this->m[1][1] = this->m[2][2] = this->m[3][3] = 1.0f;
    return this;
}

// --- Merged from src/AnmProjectionAbs.cpp ---

long double __stdcall AnmProjectionAbs(float value)
{
    return fabs(value);
}

// --- Merged from src/AnmTextureStrip.cpp ---

struct AnmStripVmView
{
    unsigned char unknown000[0x30];
    float uvScrollX30;
    float uvScrollY34;
    unsigned char unknown038[0x1F0 - 0x38];
    unsigned long color1F0;
    unsigned char unknown1F4[0x224 - 0x1F4];
    AnmLoadedSprite *loadedSprite224;
};

struct AnmStripVertex
{
    float x;
    float y;
    float z;
    float rhw;
    unsigned long diffuse;
    float u;
    float v;
};
typedef char AnmStripVertexSizeIs1C[
    (sizeof(AnmStripVertex) == 0x1C) ? 1 : -1];

int AnmManager::InitializeHorizontalTextureStrip(
    AnmVm *vmBase,
    VertexTex1DiffuseXyzrhw *verticesBase,
    int vertexCount)
{
    AnmStripVmView *vm = reinterpret_cast<AnmStripVmView *>(vmBase);
    AnmStripVertex *vertices =
        reinterpret_cast<AnmStripVertex *>(verticesBase);
    if (vertexCount < 3)
        return -1;

    float x = vm->loadedSprite224->uvEndX + vm->uvScrollX30;
    float xSpan =
        vm->loadedSprite224->uvEndX - vm->loadedSprite224->uvStartX;
    float y = vm->loadedSprite224->uvStartY + vm->uvScrollY34;
    AnmStripVertex *vertex = vertices;
    float step = xSpan / ((vertexCount + 1) / 2 - 1);
    int i = 0;
    float currentX = x;
    for (; i < vertexCount;
         i += 2, vertex += 2, currentX -= step)
    {
        vertex->u = currentX;
        vertex->v = y;
        vertex->diffuse = vm->color1F0;
        vertex->rhw = 1.0f;
    }

    y = vm->loadedSprite224->uvEndY + vm->uvScrollY34;
    vertex = vertices + 1;
    i = 1;
    currentX = x;
    for (; i < vertexCount;
         i += 2, vertex += 2, currentX -= step)
    {
        vertex->u = currentX;
        vertex->v = y;
        vertex->diffuse = vm->color1F0;
        vertex->rhw = 1.0f;
    }
    return 0;
}

int AnmManager::InitializeVerticalTextureStrip(
    AnmVm *vmBase,
    VertexTex1DiffuseXyzrhw *verticesBase,
    int vertexCount)
{
    AnmStripVmView *vm = reinterpret_cast<AnmStripVmView *>(vmBase);
    AnmStripVertex *vertices =
        reinterpret_cast<AnmStripVertex *>(verticesBase);
    if (vertexCount < 3)
        return -1;

    float y = vm->loadedSprite224->uvEndY + vm->uvScrollY34;
    float ySpan =
        vm->loadedSprite224->uvEndY - vm->loadedSprite224->uvStartY;
    float x = vm->loadedSprite224->uvStartX + vm->uvScrollX30;
    AnmStripVertex *vertex = vertices;
    float step = ySpan / ((vertexCount + 1) / 2 - 1);
    int i = 0;
    float currentY = y;
    for (; i < vertexCount;
         i += 2, vertex += 2, currentY -= step)
    {
        vertex->v = currentY;
        vertex->u = x;
        vertex->diffuse = vm->color1F0;
        vertex->rhw = 1.0f;
    }

    x = vm->loadedSprite224->uvEndX + vm->uvScrollX30;
    vertex = vertices + 1;
    i = 1;
    currentY = y;
    for (; i < vertexCount;
         i += 2, vertex += 2, currentY -= step)
    {
        vertex->v = currentY;
        vertex->u = x;
        vertex->diffuse = vm->color1F0;
        vertex->rhw = 1.0f;
    }
    return 0;
}

// --- Merged from src/AnmVmVisibility.cpp ---

int AnmVm::IsVisible()
{
    return this->flagsWord & 1;
}

void AnmVm::SetInvisible()
{
    this->flagsWord &= ~1u;
}
