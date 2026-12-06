#include "Background.hpp"
#include "GameManagerRuntimeView.hpp"
#include "AnmManager.hpp"
#include "AnmManagerRenderCacheView.hpp"
#include "AnmManagerFileSlotView.hpp"
#include "FileSystem.hpp"
#include "GameErrorContext.hpp"
#include "ScreenEffect.hpp"
#include "StageResourcePolicy.hpp"
#include "Supervisor.hpp"
#include "ZunMemory.hpp"
#include <windows.h>
#include <d3d8.h>
#include <new>
#include <string.h>
#include "AnmCameraProjectionViews.hpp"
#include "AnmMatrixRuntime.hpp"
#include "Float3.hpp"
#include <d3dx8math.h>
#include <math.h>
#include <stddef.h>

// --- Merged from src/Background.cpp ---

extern Chain g_Chain;
extern ZunMemory g_ZunMemory;
extern GameErrorContext g_GameErrorContext;
char g_BackgroundStageMissingMessage[] = "\x83\x58\x83\x65\x81\x5B\x83\x57\x83\x66\x81\x5B\x83\x5E\x82\xAA\x8C\xA9\x82\xC2\x82\xA9\x82\xE8\x82\xDC\x82\xB9\x82\xF1\x81\x42\x83\x66\x81\x5B\x83\x5E\x82\xAA\x89\xF3\x82\xEA\x82\xC4\x82\xA2\x82\xDC\x82\xB7\r\n"; // ステージデータが見つかりません。データが壊れています\r\n

// Runtime reads the authentic game manager and its two 0x38-byte side records.
typedef char BackgroundNativeGameManagerLayout[
    (offsetof(GameManager, valueF4) == 0xF4 &&
     offsetof(GameManager, flags) == 0x134 &&
     sizeof(GameManagerSide) == 0x38) ? 1 : -1];
extern GameManager g_GameManager;

struct BackgroundStageFiles
{
    const char *anmPath;
    const char *stdPath;
};
BackgroundStageFiles g_BackgroundStageFiles[16] = {
    { "world01.anm", "world01.std" },
    { "world00.anm", "world00.std" },
    { "world03.anm", "world03.std" },
    { "world04.anm", "world04.std" },
    { "world05.anm", "world05.std" },
    { "world06.anm", "world06.std" },
    { "world07.anm", "world07.std" },
    { "world01.anm", "world01.std" },
    { "world09.anm", "world09.std" },
    { "world10.anm", "world10.std" },
    { "world11.anm", "world11.std" },
    { "world12.anm", "world12.std" },
    { "world13.anm", "world13.std" },
    { "world09.anm", "world09m.std" },
    { "world11.anm", "world11m.std" },
    { "world13.anm", "world13m.std" },
};

// Spell and stage VM indices select the real 0x2A4-byte ANM allocations.
// Stage visibility checks use the original VM's +0x214 activeSpriteIndex,
// not a fabricated scriptIndex projection onto the wrong native field.
typedef char BackgroundNativeStageFileRowSizeIs08[
    sizeof(BackgroundStageFiles) == 0x08 ? 1 : -1];

struct BackgroundTintColorView
{
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    unsigned char alpha;
};

union BackgroundRenderColor
{
    unsigned int value;
    BackgroundTintColorView channels;
};

typedef char BackgroundRenderColorSizeIs4[
    (sizeof(BackgroundRenderColor) == 4) ? 1 : -1];
typedef char BackgroundAnmManagerUseMixColorAt4[
    (offsetof(AnmManagerRenderCacheView, useMixColor) == 4) ? 1 : -1];

static unsigned char MixRenderColor(
    unsigned char color, unsigned char mixColor)
{
    unsigned int result = ((color * mixColor) / 128U);
    if (result >= 256)
        result = 255;
    return static_cast<unsigned char>(result);
}

extern void BackgroundRunStageScriptPhase(Background *background);
extern void BackgroundUpdateRuntimePhase(Background *background);

Background::Background()
{
    memset(this, 0, sizeof(Background));
}

Background *Background::Create(int viewportIndex)
{
    Background *background = static_cast<Background *>(
        g_ZunMemory.AddToRegistry(new Background, sizeof(Background), "BGScrollInf"));

    background->sideState = &g_GameManager.sides[viewportIndex];
    background->frameCounter = 0;
    background->viewportIndex = viewportIndex;
    background->otherSideState = &g_GameManager.sides[
        1 - viewportIndex];

    background->calcChain = g_Chain.CreateElem((ChainCallback)Background::OnUpdate);
    background->calcChain->arg = background;
    background->calcChain->addedCallback = (ChainLifetimeCallback)Background::AddedCallback;
    background->calcChain->deletedCallback = (ChainLifetimeCallback)Background::DeletedCallback;
    if (g_Chain.AddToCalcChain(background->calcChain, viewportIndex + 8) != 0)
        return NULL;

    background->drawHighChain = g_Chain.CreateElem((ChainCallback)Background::OnDrawHighPrio);
    background->drawLowChain = g_Chain.CreateElem((ChainCallback)Background::OnDrawLowPrio);
    background->drawHighChain->arg = background;
    background->drawLowChain->arg = background;
    g_Chain.AddToDrawChain(background->drawHighChain, viewportIndex + 6);
    g_Chain.AddToDrawChain(background->drawLowChain, viewportIndex + 8);
    return background;
}

int Background::LoadStageData(const char *path)
{
    RawStageObject *currentObject;
    RawStageQuadBasic *currentQuad;
    int objectIndex;
    int vmIndex;

    this->stageData = reinterpret_cast<RawStageHeader *>(
        FileSystem::OpenFile(path, NULL, 0));
    if (this->stageData == NULL)
    {
        g_GameErrorContext.Log(g_BackgroundStageMissingMessage);
        return -1;
    }

    this->stageObjectCount = this->stageData->objectCount;
    this->stageQuadCount = this->stageData->quadCount;
    this->stageObjectInstances = reinterpret_cast<RawStageObjectInstance *>(
        reinterpret_cast<unsigned char *>(this->stageData) + this->stageData->objectInstancesOffset);
    this->stageScript = reinterpret_cast<RawStageInstr *>(
        reinterpret_cast<unsigned char *>(this->stageData) + this->stageData->scriptOffset);
    this->stageObjects = reinterpret_cast<RawStageObject **>(
        reinterpret_cast<unsigned char *>(this->stageData) + sizeof(RawStageHeader));

    for (objectIndex = 0; objectIndex < this->stageObjectCount; objectIndex++)
    {
        // Each STD object-pointer slot holds a serialized byte offset.
        // Resolve it inside the original loaded stage-file buffer.
        this->stageObjects[objectIndex] = reinterpret_cast<RawStageObject *>(
            reinterpret_cast<unsigned char *>(this->stageData) +
            reinterpret_cast<unsigned int>(this->stageObjects[objectIndex]));
    }

    this->stageObjectVms = reinterpret_cast<AnmVm *>(
        g_ZunMemory.Alloc(this->stageQuadCount * sizeof(AnmVm), "bgscroll"));

    for (objectIndex = 0, vmIndex = 0;
         objectIndex < this->stageObjectCount; objectIndex++)
    {
        currentObject = this->stageObjects[objectIndex];
        currentObject->flags = 1;
        currentQuad = &currentObject->firstQuad;
        while (currentQuad->type >= 0)
        {
            this->stageAnm->ExecuteAnmIdx(
                &this->stageObjectVms[vmIndex], currentQuad->anmScript);
            currentQuad->vmIndex = static_cast<short>(vmIndex++);
            currentQuad = reinterpret_cast<RawStageQuadBasic *>(
                reinterpret_cast<unsigned char *>(currentQuad) +
                currentQuad->byteSize);
        }
    }
    return 0;
}

int Background::DeletedCallback(Background *background)
{
    if (ShouldReleaseStageResources())
        g_AnmManager->ReleaseAnm(4);

    if (background->stageObjectVms != NULL)
    {
        g_ZunMemory.Free(background->stageObjectVms);
        background->stageObjectVms = NULL;
    }

    if (background->stageData != NULL)
    {
        g_ZunMemory.Free(background->stageData);
        background->stageData = NULL;
    }
    return 0;
}

int Background::AddedCallback(Background *background)
{
    background->stageScriptTimer = 0;
    background->stageScriptInstructionIndex = 0;
    background->stagePosition.x = 0.0f;
    background->stagePosition.y = 0.0f;
    background->stagePosition.z = 0.0f;
    background->skyFogInterpolationDuration = 0;
    background->spellVmScriptBase = 0;
    background->spellVmCount = 2;

    AnmManagerReadSlotView *loaded =
        reinterpret_cast<AnmManagerReadSlotView *>(g_AnmManager->GetAnm(4));
    if (loaded->loaded.rawData04 != NULL &&
        strcmp(loaded->path,
               g_BackgroundStageFiles[
                   static_cast<unsigned int>(g_GameManager.valueF4)].anmPath) == 0)
    {
        background->stageAnm = &loaded->loaded;
    }
    else
    {
        background->stageAnm = g_AnmManager->PreloadAnm(
            4, g_BackgroundStageFiles[
                   static_cast<unsigned int>(g_GameManager.valueF4)].anmPath);
        if (background->stageAnm == NULL)
            return -1;
    }

    background->sideAnm = g_AnmManager->GetAnm(background->viewportIndex + 5);
    if (background->LoadStageData(
            g_BackgroundStageFiles[
                static_cast<unsigned int>(g_GameManager.valueF4)].stdPath) != 0)
        return -1;

    background->skyFog.color = 0xFF000000;
    background->skyFog.nearPlane = 200.0f;
    background->skyFog.farPlane = 500.0f;
    background->cameraMotionMode = BACKGROUND_CAMERA_MOTION_DISABLED;

    for (int i = 0; i < 4; i++)
    {
        background->interpolationDuration[i] = 0;
        background->interpolationTimers[i] = 0;
    }

    background->pendingStageLabel18 = 0;
    background->cullingDistanceSq = 1822500.0f;
    if (g_GameManager.valueF4 == 5)
    {
        background->cullingDistanceSq = 3062500.0f;
    }
    else if (g_GameManager.valueF4 == 9)
    {
        background->cullingDistanceSq = 3062500.0f;
    }
    else if (g_GameManager.valueF4 == 11)
    {
        background->cullingDistanceSq = 4202500.0f;
    }
    else if (g_GameManager.valueF4 == 12 ||
             g_GameManager.valueF4 == 15)
    {
        background->cullingDistanceSq = 6002500.0f;
    }

    background->ClearSpellBackgroundState();
    return 0;
}

void Background::ClearSpellBackgroundState()
{
    this->spellBackgroundState = 0;
}

int Background::OnUpdate(Background *background)
{
    // Native stage, spell and transition counters are signed DWORD storage.
    // The original i386 INC/DEC wraps their live physical words at 32 bits.
    if (background->transitionMode != 0)
    {
        --background->transitionFrames;
        if (background->transitionFrames <= 0)
        {
            background->transitionMode = 0;
            background->transitionFrames = 0;
        }
        else
        {
            switch (background->transitionMode)
            {
            case 1:
                background->tintColor = 0x80F00000;
                break;
            case 2:
                background->tintColor = 0x80303040;
                break;
            }
        }
    }

    if ((g_GameManager.flags & 0x1800) != 0)
        return CHAIN_CALLBACK_RESULT_CONTINUE;

    GameManagerSide *side =
        static_cast<GameManagerSide *>(background->sideState);
    if ((side->flags & 1) != 0)
    {
        background->tintColor = 0x40303030;
        return CHAIN_CALLBACK_RESULT_CONTINUE;
    }

    g_Supervisor.SelectSide(background->viewportIndex);

    if (background->stageData == NULL)
        return CHAIN_CALLBACK_RESULT_CONTINUE;

    background->ApplyPendingStageLabel();
    BackgroundRunStageScriptPhase(background);

    RawStageInstr *currentInstruction =
        &background->stageScript[background->stageScriptInstructionIndex];
    if (currentInstruction->opcode != 3)
        background->stageScriptTimer++;

    background->UpdateStageObjectVms();

    if (background->spellBackgroundState >= 1)
    {
        if (background->spellBackgroundFrame == 60)
            ++background->spellBackgroundState;
        ++background->spellBackgroundFrame;
        for (int i = 0; i < background->spellVmCount; i++)
            g_AnmManager->ExecuteScript(&background->spellVms[i]);
    }

    if (background->stageVm0.activeSpriteIndex > 0)
        g_AnmManager->ExecuteScript(&background->stageVm0);

    if (background->stageVm1.activeSpriteIndex > 0)
        g_AnmManager->ExecuteScript(&background->stageVm1);

    if (background->stageVm2.activeSpriteIndex > 0)
    {
        g_AnmManager->ExecuteScript(&background->stageVm2);
        background->clearColor =
            background->stageVm2.color1;
    }

    ++background->frameCounter;
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

int Background::OnDrawHighPrio(Background *background)
{
    Supervisor *supervisor = &g_Supervisor;
    BackgroundTintColorView *tint =
        reinterpret_cast<BackgroundTintColorView *>(&background->tintColor);

    if (!g_Supervisor.IsFogDisabled())
        g_Supervisor.DisableFog();
    g_AnmManager->FlushVertexBuffer();
    g_AnmManager->ClearTexture();
    g_Supervisor.ConfigureGameplayViewport(background->viewportIndex);

    if (background->clearPending != 0)
    {
        supervisor->d3dDevice->Clear(
            0, NULL, D3DCLEAR_TARGET, 0xFF000000, 1.0f, 0);
        background->clearPending = 0;
    }

    if (tint->alpha > 0)
        g_AnmManager->SetMixColor(background->tintColor);

    if ((background->clearColor & 0xFF000000) == 0xFF000000)
    {
        unsigned int color = background->skyFog.color;
        if (reinterpret_cast<AnmManagerRenderCacheView *>(g_AnmManager)
                ->useMixColor != 0)
        {
            BackgroundTintColorView *colorChannels =
                reinterpret_cast<BackgroundTintColorView *>(&color);
            BackgroundTintColorView *mixChannels =
                reinterpret_cast<BackgroundTintColorView *>(
                    &reinterpret_cast<AnmManagerRenderCacheView *>(g_AnmManager)
                         ->mixColor);
            colorChannels->red =
                MixRenderColor(colorChannels->red, mixChannels->red);
            colorChannels->green =
                MixRenderColor(colorChannels->green, mixChannels->green);
            colorChannels->blue =
                MixRenderColor(colorChannels->blue, mixChannels->blue);
            colorChannels->alpha =
                MixRenderColor(colorChannels->alpha, mixChannels->alpha);
        }
        supervisor->d3dDevice->Clear(
            0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
            color, 1.0f, 0);
    }
    else
    {
        if (background->clearColor != 0)
        {
            ScreenEffectRect rect = {32.0f, 16.0f, 416.0f, 464.0f};
            ScreenEffect::DrawSquare(&rect, background->skyFog.color);
            supervisor->d3dDevice->Clear(
                0, NULL, D3DCLEAR_ZBUFFER, background->clearColor, 1.0f, 0);
        }
        else
        {
            supervisor->d3dDevice->Clear(
                0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
        }
    }

    if (background->spellBackgroundState <= 1)
    {
        if (background->stageVm0.activeSpriteIndex > 0)
        {
            GameManager *gameManager =
                reinterpret_cast<GameManager *>(&g_GameManager);
            background->stageVm0.pos.x =
                gameManager->TransformPopupX(-144.0f);
            background->stageVm0.pos.z = 0.99f;
            g_AnmManager->Draw2DAndFlush(&background->stageVm0);
        }

        if (background->stageVm1.activeSpriteIndex > 0)
            g_AnmManager->Draw2DAndFlush(&background->stageVm1);
    }

    g_Supervisor.SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    if (reinterpret_cast<AnmManagerRenderCacheView *>(g_AnmManager)
            ->useMixColor == 0)
    {
        g_Supervisor.SetRenderState(
            D3DRS_FOGCOLOR, background->skyFog.color);
    }
    else
    {
        BackgroundRenderColor fogColor;
        fogColor.value = background->skyFog.color;
        BackgroundTintColorView *mixChannels =
            reinterpret_cast<BackgroundTintColorView *>(
                &reinterpret_cast<AnmManagerRenderCacheView *>(g_AnmManager)
                     ->mixColor);
        fogColor.channels.red =
            MixRenderColor(fogColor.channels.red, mixChannels->red);
        fogColor.channels.green =
            MixRenderColor(fogColor.channels.green, mixChannels->green);
        fogColor.channels.blue = MixRenderColor(
            fogColor.channels.blue, mixChannels->blue);
        g_Supervisor.SetRenderState(D3DRS_FOGCOLOR, fogColor.value);
    }
    g_Supervisor.SetRenderState(
        D3DRS_FOGSTART, *reinterpret_cast<int *>(&background->skyFog.nearPlane));
    g_Supervisor.SetRenderState(
        D3DRS_FOGEND, *reinterpret_cast<int *>(&background->skyFog.farPlane));
    if (!g_Supervisor.IsFogDisabled())
        g_Supervisor.EnableFog();

    if (background->spellBackgroundState <= 1)
    {
        background->RenderObjects(0);
        background->RenderObjects(1);
    }
    if (!background->retainTint)
        g_AnmManager->SetMixColorDefault();
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

int Background::OnDrawLowPrio(Background *background)
{
    g_Supervisor.ConfigureGameplayViewport(background->viewportIndex);
    if (background->spellBackgroundState <= 1)
    {
        background->RenderObjects(2);
        background->RenderObjects(3);
        if (!g_Supervisor.IsFogDisabled())
            g_Supervisor.DisableFog();
    }

    BackgroundTintColorView *tint =
        reinterpret_cast<BackgroundTintColorView *>(&background->tintColor);
    if (tint->alpha > 0)
        g_AnmManager->SetMixColor(background->tintColor);
    tint->alpha = 0;
    tint->red = 0x80;
    tint->green = 0x80;
    tint->blue = 0x80;

    g_AnmManager->FlushVertexBuffer();
    g_Supervisor.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    if (!g_Supervisor.IsFogDisabled())
        g_Supervisor.DisableFog();

    if (background->spellBackgroundState >= 1)
    {
        for (int i = 0; i < background->spellVmCount; i++)
        {
            AnmVm *vm = &background->spellVms[i];
            GameManager *gameManager =
                reinterpret_cast<GameManager *>(&g_GameManager);
            vm->pos.x =
                gameManager->TransformPopupX(vm->pos2.x);
            vm->pos.y =
                gameManager->TransformPopupY(vm->pos2.y);
            vm->pos.z = vm->pos2.z;
            g_AnmManager->Draw2DAndFlush(&background->spellVms[i]);
        }
        if (background->spellBackgroundDrawCallback != NULL)
            background->spellBackgroundDrawCallback();
    }

    g_AnmManager->SetCameraMode(0);
    g_Supervisor.ApplyCameraMode0();
    float zValue = 1000.0f;
    g_Supervisor.SetRenderState(
        D3DRS_FOGSTART, *reinterpret_cast<int *>(&zValue));
    zValue = 2000.0f;
    g_Supervisor.SetRenderState(
        D3DRS_FOGEND, *reinterpret_cast<int *>(&zValue));
    if (!background->retainTint)
        g_AnmManager->SetMixColorDefault();
    background->retainTint = 0;
    background->collectSpecialEffectPoints = 0;
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

// --- Merged from src/BackgroundRender.cpp ---

typedef unsigned char u8;
typedef unsigned int u32;


typedef char BackgroundRenderFloat2SizeIs08[
    (sizeof(Float2) == 0x08) ? 1 : -1];
typedef char BackgroundRenderFloat3SizeIs0C[
    (sizeof(Float3) == 0x0C) ? 1 : -1];

typedef char BackgroundRenderContextViewAt4C[
    (offsetof(AnmProjectionContextView, viewMatrix) == 0x4C) ? 1 : -1];
typedef char BackgroundRenderContextProjectionAt8C[
    (offsetof(AnmProjectionContextView, projectionMatrix) == 0x8C) ? 1 : -1];
typedef char BackgroundRenderContextViewportAtCC[
    (offsetof(AnmProjectionContextView, viewport) == 0xCC) ? 1 : -1];

// Use the constructed Supervisor's real 0xF0-byte viewport array.
typedef char BackgroundRenderNativeSupervisorCameraAt78[
    (offsetof(Supervisor, cameras) == 0x78 &&
     offsetof(SupervisorCtorArrayElement, cameraPosition) == 0x00 &&
     offsetof(SupervisorCtorArrayElement, cameraForward) == 0x24 &&
     offsetof(SupervisorCtorArrayElement, cameraPositionOffset) == 0x3C)
         ? 1 : -1];

// Borrow the true 0x2A4-byte ANM VM already constructed by ANM.
typedef char BackgroundRenderNativeVmFields[
    (sizeof(AnmVm) == 0x2A4 &&
     offsetof(AnmVmBase, scale) == 0x18 &&
     offsetof(AnmVmBase, spriteSize) == 0x28 &&
     offsetof(AnmVmBase, uvScrollPos) == 0x30 &&
     offsetof(AnmVmBase, color1) == 0x1F0 &&
     offsetof(AnmVmBase, unknown_01FC) == 0x1FC &&
     offsetof(AnmVmBase, pos) == 0x208 &&
     offsetof(AnmVmBase, loadedSprite) == 0x224 &&
     offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];

// The loader and renderer consume the real 0x44-byte sprite.
typedef char BackgroundRenderNativeSpritePixelAndUvOffsets[
    (sizeof(AnmLoadedSprite) == 0x44 &&
     offsetof(AnmLoadedSprite, uvStartX) == 0x20 &&
     offsetof(AnmLoadedSprite, uvStartY) == 0x24 &&
     offsetof(AnmLoadedSprite, uvEndX) == 0x28 &&
     offsetof(AnmLoadedSprite, uvEndY) == 0x2C &&
     offsetof(AnmLoadedSprite, heightPx) == 0x30 &&
     offsetof(AnmLoadedSprite, widthPx) == 0x34) ? 1 : -1];

// Stage fog and ANM VM colors are the original packed 32-bit words.
// Their BGRA byte lanes are accessed through the same packed word storage.
// Keep each original VM/fog channel read and write in its native order.


union BackgroundRenderColorBGRA
{
    u32 value;
    struct
    {
        u8 b;
        u8 g;
        u8 r;
        u8 a;
    };
};

// The four on-wire color components are the exact bytes of one DWORD.
typedef char BackgroundRenderNativeColorWord[
    (sizeof(BackgroundRenderColorBGRA) == sizeof(u32) &&
     offsetof(BackgroundRenderColorBGRA, b) == 0 &&
     offsetof(BackgroundRenderColorBGRA, g) == 1 &&
     offsetof(BackgroundRenderColorBGRA, r) == 2 &&
     offsetof(BackgroundRenderColorBGRA, a) == 3) ? 1 : -1];

struct RawStageQuadType1
{
    short type;
    short byteSize;
    short anmScript;
    short vmIndex;
    BackgroundPoint position1;
    BackgroundPoint position2;
    float width;
};
typedef char BackgroundRenderQuad1SizeIs24[
    (sizeof(RawStageQuadType1) == 0x24) ? 1 : -1];

struct BackgroundStageVertex
{
    BackgroundStageVertex();
    Float3 pos;
    float w;
    BackgroundRenderColorBGRA diffuse;
    Float2 textureUV;
};
typedef char BackgroundStageVertexSizeIs1C[
    (sizeof(BackgroundStageVertex) == 0x1C) ? 1 : -1];

int Background::RenderObjects(int mode)
{
    RawStageQuadType1 *quadType1;
    AnmVm *quadVm;
    RawStageObjectInstance *instance;
    int fogState;
    RawStageObject *object;
    float objectDistance;
    RawStageQuadBasic *quad;
    float radius;
    float quadWidth;
    BackgroundRenderColorBGRA originalColor;

    instance = this->stageObjectInstances;

    Float3 quadPosition;
    Float3 cameraVector;
    Float3 projectedSecond;
    Float3 projectSource(0.0f, 0.0f, 0.0f);
    AnmMatrixRuntime worldMatrix;

    fogState = 255;

    g_Supervisor.ApplyCameraMode1();
    g_AnmManager->SetCameraMode(1);
    worldMatrix.SetIdentity();

    cameraVector.x = g_AnmProjectionContext->viewMatrix._11;
    cameraVector.y = g_AnmProjectionContext->viewMatrix._12;
    cameraVector.z = g_AnmProjectionContext->viewMatrix._13;
    D3DXVec3Normalize(
        reinterpret_cast<D3DXVECTOR3 *>(&cameraVector),
        reinterpret_cast<D3DXVECTOR3 *>(&cameraVector));

    // Stage instances form a real file-loaded array terminated by a
    // negative object ID. Advance the native record pointer directly.
    for (; instance->objectId >= 0;
         ++instance)
    {
        // The nonnegative original object ID selects the native object table.
        object = this->stageObjects[instance->objectId];
        if (object->zLevel == mode)
        {
            quad = &object->firstQuad;

            quadPosition.x =
                object->position.x + instance->position.x -
                this->stagePosition.x + object->size.x * 0.5f;
            quadPosition.y =
                object->position.y + instance->position.y -
                this->stagePosition.y + object->size.y * 0.5f;
            quadPosition.z =
                object->position.z + instance->position.z -
                this->stagePosition.z + object->size.z * 0.5f;

            quadPosition =
                quadPosition -
                (g_Supervisor.cameras[0].cameraPosition +
                 g_Supervisor.cameras[0].cameraPositionOffset);

            if (D3DXVec3LengthSq(
                    reinterpret_cast<D3DXVECTOR3 *>(&quadPosition)) >
                this->cullingDistanceSq)
            {
                continue;
            }

            objectDistance = D3DXVec3Dot(
                reinterpret_cast<D3DXVECTOR3 *>(&quadPosition),
                reinterpret_cast<D3DXVECTOR3 *>(
                    &g_Supervisor.cameras[0].cameraForward));
            radius =
                D3DXVec3Length(
                    reinterpret_cast<D3DXVECTOR3 *>(
                        &object->size)) *
                    0.5f +
                1280.0f;
            if (objectDistance > radius || objectDistance < 80.0f)
                continue;

            object->flags |= 2;

            // Stage quads are variable-length wire records. Advance their
            // true byte pointer by the signed 16-bit encoded size.
            for (; quad->type >= 0;
                 quad = reinterpret_cast<RawStageQuadBasic *>(reinterpret_cast<unsigned char *>(quad) + quad->byteSize))
            {
                // Select the original 0x2A4-byte ANM VM by its wire ID.
                quadVm = &this->stageObjectVms[quad->vmIndex];

                switch (quad->type)
                {
                case 0:
                {
                    quadVm->pos.x =
                        quadVm->pos2.x + quad->position.x +
                        instance->position.x - this->stagePosition.x;
                    quadVm->pos.y =
                        quadVm->pos2.y + quad->position.y +
                        instance->position.y - this->stagePosition.y;
                    quadVm->pos.z =
                        quadVm->pos2.z + quad->position.z +
                        instance->position.z - this->stagePosition.z;

                    if (quad->width != 0.0f)
                        quadVm->scale.x = quad->width / quadVm->loadedSprite->widthPx;
                    if (quad->height != 0.0f)
                        quadVm->scale.y = quad->height / quadVm->loadedSprite->heightPx;

                    if ((quadVm->unknown_01FC[0] & 0x0F) == 2)
                    {
                        // The source still executes the native Float3
                        // conversion but reads actual position members,
                        // not an out-of-subobject float[3] projection.
                        float *vmPositionWords = quadVm->pos.operator float *();
                        const Float3 &vmPosition =
                            *reinterpret_cast<const Float3 *>(vmPositionWords);
                        worldMatrix.m[3][0] = vmPosition.x;
                        worldMatrix.m[3][1] = vmPosition.y;
                        worldMatrix.m[3][2] = vmPosition.z;

                        D3DXVec3Project(
                            reinterpret_cast<D3DXVECTOR3 *>(&quadPosition),
                            reinterpret_cast<D3DXVECTOR3 *>(&projectSource),
                            &g_AnmProjectionContext->viewport,
                            &g_AnmProjectionContext->projectionMatrix,
                            &g_AnmProjectionContext->viewMatrix,
                            reinterpret_cast<D3DXMATRIX *>(&worldMatrix));

                        if (quad->width != 0.0f)
                            quadWidth = quad->width;
                        else
                            quadWidth = quadVm->loadedSprite->widthPx;

                        worldMatrix.m[3][0] =
                            cameraVector.x * quadWidth * quadVm->scale.x +
                            worldMatrix.m[3][0];
                        worldMatrix.m[3][1] =
                            cameraVector.y * quadWidth * quadVm->scale.x +
                            worldMatrix.m[3][1];
                        worldMatrix.m[3][2] =
                            cameraVector.z * quadWidth * quadVm->scale.x +
                            worldMatrix.m[3][2];

                        D3DXVec3Project(
                            reinterpret_cast<D3DXVECTOR3 *>(&projectedSecond),
                            reinterpret_cast<D3DXVECTOR3 *>(&projectSource),
                            &g_AnmProjectionContext->viewport,
                            &g_AnmProjectionContext->projectionMatrix,
                            &g_AnmProjectionContext->viewMatrix,
                            reinterpret_cast<D3DXMATRIX *>(&worldMatrix));

                        projectedSecond = projectedSecond - quadPosition;
                        quadVm->scale.x =
                            D3DXVec3Length(
                                reinterpret_cast<D3DXVECTOR3 *>(
                                    &projectedSecond)) /
                            quadWidth;
                        quadVm->scale.y = quadVm->scale.x;
                        if (quadWidth < 0.0f)
                            quadVm->scale.y = -quadVm->scale.y;

                        projectedSecond =
                            quadVm->pos -
                            (g_AnmProjectionContext->cameraPosition +
                             g_AnmProjectionContext->cameraPositionOffset);
                        quadWidth = D3DXVec3Length(
                            reinterpret_cast<D3DXVECTOR3 *>(&projectedSecond));

                        originalColor.value = quadVm->color1;
                        if (this->skyFog.nearPlane < quadWidth)
                        {
                            quadWidth =
                                (this->skyFog.nearPlane - quadWidth) /
                                (this->skyFog.nearPlane -
                                 this->skyFog.farPlane);
                            if (quadWidth >= 1.0f)
                                continue;

                            // Mutate the actual VM color word's four byte lanes
                            // without treating its DWORD as a separate union.
                            BackgroundRenderColorBGRA &color = reinterpret_cast<BackgroundRenderColorBGRA &>(quadVm->color1);
                            color.b = color.b -
                                static_cast<u8>(
                                    (color.b - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).b) * quadWidth);
                            color.g = color.g -
                                static_cast<u8>(
                                    (color.g - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).g) * quadWidth);
                            color.r = color.r -
                                static_cast<u8>(
                                    (color.r - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).r) * quadWidth);
                            color.a = static_cast<u8>(
                                color.a * (1.0f - quadWidth));
                        }

                        quadVm->pos = quadPosition;
                        if (quadVm->pos.z < 0.0f ||
                            quadVm->pos.z > 1.0f)
                        {
                            goto restoreColor;
                        }

                        if (fogState != 0)
                        {
                            if (!g_Supervisor.IsFogDisabled())
                                g_Supervisor.DisableFog();
                            fogState = 0;
                        }

                        g_AnmManager->DrawNoRotationNoRound(quadVm);
                        g_AnmManager->ClearTexture();

                        if ((quadVm->unknown_01FC[0] & 0xF0) == 0x10 &&
                            this->skyFog.nearPlane > quadWidth &&
                            this->collectSpecialEffectPoints != 0)
                        {
                            this->specialEffectPoints[this->specialEffectPointCount].point =
                                    *reinterpret_cast<BackgroundPoint *>(
                                        &quadPosition);
                            this->specialEffectPoints[this->specialEffectPointCount].point.z = 0.0f;
                            ++this->specialEffectPointCount;
                        }

                    restoreColor:
                        quadVm->color1 = originalColor.value;
                    }
                    else
                    {
                        if (!g_Supervisor.IsFogDisabled() && fogState != 1)
                        {
                            if (!g_Supervisor.IsFogDisabled())
                                g_Supervisor.EnableFog();
                            fogState = 1;
                        }
                        g_AnmManager->Draw3D(quadVm);
                    }
                    break;
                }

                case 1:
                {
                    quadType1 =
                        reinterpret_cast<RawStageQuadType1 *>(quad);
                    Float3 type1World;
                    Float3 type1ProjectedSecond;
                    BackgroundStageVertex vertices[4];
                    float halfWidthFirst;
                    float halfWidthSecond;
                    float type1Width;

                    type1World.x =
                        quadType1->position1.x + instance->position.x -
                        this->stagePosition.x;
                    type1World.y =
                        quadType1->position1.y + instance->position.y -
                        this->stagePosition.y;
                    type1World.z =
                        quadType1->position1.z + instance->position.z -
                        this->stagePosition.z;

                    worldMatrix.m[3][0] = type1World.x;
                    worldMatrix.m[3][1] = type1World.y;
                    worldMatrix.m[3][2] = type1World.z;

                    D3DXVec3Project(
                        reinterpret_cast<D3DXVECTOR3 *>(&quadPosition),
                        reinterpret_cast<D3DXVECTOR3 *>(&projectSource),
                        &g_AnmProjectionContext->viewport,
                        &g_AnmProjectionContext->projectionMatrix,
                        &g_AnmProjectionContext->viewMatrix,
                        reinterpret_cast<D3DXMATRIX *>(&worldMatrix));

                    if (quadType1->width != 0.0f)
                        type1Width = quadType1->width;
                    else
                        type1Width =
                            quadVm->loadedSprite->widthPx;

                    worldMatrix.m[3][0] =
                        cameraVector.x * type1Width +
                        worldMatrix.m[3][0];
                    worldMatrix.m[3][1] =
                        cameraVector.y * type1Width +
                        worldMatrix.m[3][1];
                    worldMatrix.m[3][2] =
                        cameraVector.z * type1Width +
                        worldMatrix.m[3][2];

                    D3DXVec3Project(
                        reinterpret_cast<D3DXVECTOR3 *>(&projectedSecond),
                        reinterpret_cast<D3DXVECTOR3 *>(&projectSource),
                        &g_AnmProjectionContext->viewport,
                        &g_AnmProjectionContext->projectionMatrix,
                        &g_AnmProjectionContext->viewMatrix,
                        reinterpret_cast<D3DXMATRIX *>(&worldMatrix));

                    projectedSecond = projectedSecond - quadPosition;
                    halfWidthFirst =
                        D3DXVec3Length(
                            reinterpret_cast<D3DXVECTOR3 *>(&projectedSecond)) *
                        0.5f;

                    projectedSecond =
                        type1World -
                        (g_AnmProjectionContext->cameraPosition +
                         g_AnmProjectionContext->cameraPositionOffset);
                    type1Width = D3DXVec3Length(
                        reinterpret_cast<D3DXVECTOR3 *>(&projectedSecond));

                    if (this->skyFog.nearPlane < type1Width)
                    {
                        float fogRatio =
                            (this->skyFog.nearPlane - type1Width) /
                            (this->skyFog.nearPlane -
                             this->skyFog.farPlane);
                        if (fogRatio < 1.0f)
                        {
                            vertices[1].diffuse.b =
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).b - static_cast<u8>(
                                    (reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).b - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).b) * fogRatio);
                            vertices[0].diffuse.b =
                                vertices[1].diffuse.b;
                            vertices[1].diffuse.g =
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).g - static_cast<u8>(
                                    (reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).g - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).g) * fogRatio);
                            vertices[0].diffuse.g =
                                vertices[1].diffuse.g;
                            vertices[1].diffuse.r =
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).r - static_cast<u8>(
                                    (reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).r - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).r) * fogRatio);
                            vertices[0].diffuse.r =
                                vertices[1].diffuse.r;
                            vertices[1].diffuse.a = static_cast<u8>(
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).a * (1.0f - fogRatio));
                            vertices[0].diffuse.a =
                                vertices[1].diffuse.a;
                        }
                        else
                        {
                            vertices[1].diffuse.a = 0;
                            vertices[0].diffuse.a = 0;
                        }
                    }
                    else
                    {
                        vertices[1].diffuse.value = quadVm->color1;
                        vertices[0].diffuse.value = quadVm->color1;
                    }

                    type1World.x =
                        quadType1->position2.x + instance->position.x -
                        this->stagePosition.x;
                    type1World.y =
                        quadType1->position2.y + instance->position.y -
                        this->stagePosition.y;
                    type1World.z =
                        quadType1->position2.z + instance->position.z -
                        this->stagePosition.z;

                    worldMatrix.m[3][0] = type1World.x;
                    worldMatrix.m[3][1] = type1World.y;
                    worldMatrix.m[3][2] = type1World.z;

                    D3DXVec3Project(
                        reinterpret_cast<D3DXVECTOR3 *>(&type1ProjectedSecond),
                        reinterpret_cast<D3DXVECTOR3 *>(&projectSource),
                        &g_AnmProjectionContext->viewport,
                        &g_AnmProjectionContext->projectionMatrix,
                        &g_AnmProjectionContext->viewMatrix,
                        reinterpret_cast<D3DXMATRIX *>(&worldMatrix));

                    if (quadType1->width != 0.0f)
                        type1Width = quadType1->width;
                    else
                        type1Width =
                            quadVm->loadedSprite->widthPx;

                    worldMatrix.m[3][0] =
                        cameraVector.x * type1Width +
                        worldMatrix.m[3][0];
                    worldMatrix.m[3][1] =
                        cameraVector.y * type1Width +
                        worldMatrix.m[3][1];
                    worldMatrix.m[3][2] =
                        cameraVector.z * type1Width +
                        worldMatrix.m[3][2];

                    D3DXVec3Project(
                        reinterpret_cast<D3DXVECTOR3 *>(&projectedSecond),
                        reinterpret_cast<D3DXVECTOR3 *>(&projectSource),
                        &g_AnmProjectionContext->viewport,
                        &g_AnmProjectionContext->projectionMatrix,
                        &g_AnmProjectionContext->viewMatrix,
                        reinterpret_cast<D3DXMATRIX *>(&worldMatrix));

                    projectedSecond =
                        projectedSecond - type1ProjectedSecond;
                    halfWidthSecond =
                        D3DXVec3Length(
                            reinterpret_cast<D3DXVECTOR3 *>(
                                &projectedSecond)) *
                        0.5f;

                    projectedSecond =
                        type1World -
                        (g_AnmProjectionContext->cameraPosition +
                         g_AnmProjectionContext->cameraPositionOffset);
                    type1Width = D3DXVec3Length(
                        reinterpret_cast<D3DXVECTOR3 *>(
                            &projectedSecond));

                    if (this->skyFog.nearPlane < type1Width)
                    {
                        float fogRatio =
                            (this->skyFog.nearPlane - type1Width) /
                            (this->skyFog.nearPlane -
                             this->skyFog.farPlane);
                        if (fogRatio < 1.0f)
                        {
                            vertices[3].diffuse.b =
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).b - static_cast<u8>(
                                    (reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).b - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).b) * fogRatio);
                            vertices[2].diffuse.b =
                                vertices[3].diffuse.b;
                            vertices[3].diffuse.g =
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).g - static_cast<u8>(
                                    (reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).g - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).g) * fogRatio);
                            vertices[2].diffuse.g =
                                vertices[3].diffuse.g;
                            vertices[3].diffuse.r =
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).r - static_cast<u8>(
                                    (reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).r - reinterpret_cast<const BackgroundRenderColorBGRA &>(this->skyFog.color).r) * fogRatio);
                            vertices[2].diffuse.r =
                                vertices[3].diffuse.r;
                            vertices[3].diffuse.a = static_cast<u8>(
                                reinterpret_cast<const BackgroundRenderColorBGRA &>(quadVm->color1).a * (1.0f - fogRatio));
                            vertices[2].diffuse.a =
                                vertices[3].diffuse.a;
                        }
                        else
                        {
                            vertices[3].diffuse.a = 0;
                            vertices[2].diffuse.a = 0;
                        }
                    }
                    else
                    {
                        vertices[3].diffuse.value = quadVm->color1;
                        vertices[2].diffuse.value = quadVm->color1;
                    }

                    projectSource = type1ProjectedSecond - quadPosition;
                    type1Width = sqrtf(
                        projectSource.x * projectSource.x +
                        projectSource.y * projectSource.y);
                    if (type1Width < 0.00001f)
                        continue;

                    projectSource /= type1Width;

                    if (quadPosition.z < 0.0f ||
                        quadPosition.z > 1.0f ||
                        type1ProjectedSecond.z < 0.0f ||
                        type1ProjectedSecond.z > 1.0f)
                        continue;

                    vertices[0].pos.x =
                        projectSource.y * halfWidthFirst +
                        quadPosition.x;
                    vertices[0].pos.y =
                        quadPosition.y -
                        projectSource.x * halfWidthFirst;
                    vertices[0].pos.z = quadPosition.z;
                    vertices[1].pos.x =
                        quadPosition.x -
                        projectSource.y * halfWidthFirst;
                    vertices[1].pos.y =
                        projectSource.x * halfWidthFirst +
                        quadPosition.y;
                    vertices[1].pos.z = quadPosition.z;
                    vertices[2].pos.x =
                        projectSource.y * halfWidthSecond +
                        type1ProjectedSecond.x;
                    vertices[2].pos.y =
                        type1ProjectedSecond.y -
                        projectSource.x * halfWidthSecond;
                    vertices[2].pos.z = type1ProjectedSecond.z;
                    vertices[3].pos.x =
                        type1ProjectedSecond.x -
                        projectSource.y * halfWidthSecond;
                    vertices[3].pos.y =
                        projectSource.x * halfWidthSecond +
                        type1ProjectedSecond.y;
                    vertices[3].pos.z = type1ProjectedSecond.z;

                    vertices[2].textureUV.x =
                        quadVm->loadedSprite->uvStartX + quadVm->uvScrollPos.x;
                    vertices[0].textureUV.x =
                        vertices[2].textureUV.x;
                    vertices[3].textureUV.x =
                        quadVm->loadedSprite->uvEndX + quadVm->uvScrollPos.x;
                    vertices[1].textureUV.x =
                        vertices[3].textureUV.x;
                    vertices[1].textureUV.y =
                        quadVm->loadedSprite->uvStartY + quadVm->uvScrollPos.y;
                    vertices[0].textureUV.y =
                        vertices[1].textureUV.y;
                    vertices[3].textureUV.y =
                        quadVm->loadedSprite->uvEndY + quadVm->uvScrollPos.y;
                    vertices[2].textureUV.y =
                        vertices[3].textureUV.y;
                    vertices[0].w =
                        vertices[1].w =
                        vertices[2].w =
                        vertices[3].w = 1.0f;

                    if (fogState != 0)
                    {
                        if (!g_Supervisor.IsFogDisabled())
                            g_Supervisor.DisableFog();
                        fogState = 0;
                    }

                    g_AnmManager->QueueSpriteQuad(
                        quadVm,
                        reinterpret_cast<VertexTex1DiffuseXyzrhw *>(
                            vertices));
                    break;
                }

                default:
                    break;
                }

            }
        }
    }

    return 0;
}
