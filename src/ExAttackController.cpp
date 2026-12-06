#include "ExAttackController.hpp"
#include "ZunMemory.hpp"
#include "SoundPlayer.hpp"
#include <new>
#include <string.h>
#include "GameManagerRuntimeView.hpp"
#include <stddef.h>
#include "AsciiManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "AnmManager.hpp"
#include "Supervisor.hpp"
#include "ExAttackType19ExtraView.hpp"
#include "ExAttackInterpolation.hpp"

// --- Merged from src/ExAttackController.cpp ---

extern Chain g_Chain;
extern ZunMemory g_ZunMemory;

extern int __fastcall PlayerCheckState2();
extern int __fastcall ExAttackInitializeCallbackType0(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType1(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType2(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType3(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType4(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType5(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType6(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType7(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType8(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType9(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType10(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType11And12(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType13(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType14(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType15(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType16(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType17(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType18(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType19(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType20(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType21(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType22(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType23(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType24(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType25(ExAttackRecord *record);
extern int __fastcall ExAttackInitializeCallbackType26(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType01(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType2(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType3(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType4(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType5(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType6(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType7(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType8_9(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType11(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType12(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType13(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType14_22(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType15(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType16_23(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType17(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType18_24(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType19(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType20(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType21(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType25(ExAttackRecord *record);
extern int __fastcall ExAttackUpdateCallbackType26(ExAttackRecord *record);
extern int __fastcall ExAttackDrawCallbackType14_22(ExAttackRecord *record);
extern int __fastcall ExAttackDrawCallbackType19_21(ExAttackRecord *record);
extern int __fastcall ExAttackReleaseCallbackType4(ExAttackRecord *record);

ExAttackTemplate g_ExAttackTemplates[27] = {
    { ExAttackInitializeCallbackType0, ExAttackUpdateCallbackType01,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType1, ExAttackUpdateCallbackType01,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType2, ExAttackUpdateCallbackType2,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType3, ExAttackUpdateCallbackType3,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType4, ExAttackUpdateCallbackType4,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      ExAttackReleaseCallbackType4 },
    { ExAttackInitializeCallbackType5, ExAttackUpdateCallbackType5,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType6, ExAttackUpdateCallbackType6,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType7, ExAttackUpdateCallbackType7,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType8, ExAttackUpdateCallbackType8_9,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType9, ExAttackUpdateCallbackType8_9,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType10, ExAttackUpdateCallbackType5,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType11And12, ExAttackUpdateCallbackType11,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType11And12, ExAttackUpdateCallbackType12,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType13, ExAttackUpdateCallbackType13,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType14, ExAttackUpdateCallbackType14_22,
      ExAttackDrawCallbackType14_22,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType15, ExAttackUpdateCallbackType15,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType16, ExAttackUpdateCallbackType16_23,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType17, ExAttackUpdateCallbackType17,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType18, ExAttackUpdateCallbackType18_24,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType19, ExAttackUpdateCallbackType19,
      ExAttackDrawCallbackType19_21,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType20, ExAttackUpdateCallbackType20,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType21, ExAttackUpdateCallbackType21,
      ExAttackDrawCallbackType19_21,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType22, ExAttackUpdateCallbackType14_22,
      ExAttackDrawCallbackType14_22,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType23, ExAttackUpdateCallbackType16_23,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType24, ExAttackUpdateCallbackType18_24,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType25, ExAttackUpdateCallbackType25,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
    { ExAttackInitializeCallbackType26, ExAttackUpdateCallbackType26,
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2),
      reinterpret_cast<ExAttackRecordCallback>(PlayerCheckState2) },
};

// The original callback table is indexed as a signed native DWORD with
// 0x10-byte template stride; a C++ array bound is not a retail condition.
static inline ExAttackTemplate &NativeExAttackTemplate(int type)
{
    return *reinterpret_cast<ExAttackTemplate *>(
        reinterpret_cast<unsigned int>(&g_ExAttackTemplates[0]) +
        static_cast<unsigned int>(type) * sizeof(g_ExAttackTemplates[0]));
}


ExAttackRecord::ExAttackRecord()
{
}

ExAttackController::ExAttackController()
{
}

static int ReleaseExAttackRecords(ExAttackController *controller)
{
    ExAttackRecord *record = controller->records;
    for (int i = 0; i < 256; ++i, ++record)
    {
        if (record->active)
        {
            if (record->releaseCallback != NULL)
                record->releaseCallback(record);
            if (record->dynamicData != NULL)
            {
                g_ZunMemory.Free(record->dynamicData);
                record->dynamicData = NULL;
            }
        }
    }
    return 0;
}

void ExAttackController::Release(ExAttackController *controller)
{
    if (controller == NULL)
        return;
    ReleaseExAttackRecords(controller);
    g_Chain.Cut(controller->drawChain1);
    g_Chain.Cut(controller->drawChain0);
    g_Chain.Cut(controller->calcChain);
    delete controller;
}

ExAttackRecord *ExAttackController::Spawn(
    int type, const Float3 *position, int side, int parameter)
{
    ExAttackRecord *record = this->records;
    int activeForSide = 0;
    int i;
    for (i = 0; i < 256; ++i, ++record)
    {
        if (record->active && record->side == side)
            activeForSide++;
    }
    if (activeForSide >= *reinterpret_cast<const int *>(
        reinterpret_cast<unsigned int>(&this->sideLimits[0]) +
        static_cast<unsigned int>(side) * sizeof(this->sideLimits[0])))
        return &this->records[256];

    g_SoundPlayer.PlaySoundByIdx(SOUND_EX_ATTACK, side != 0 ? 500 : -500);
    record = this->records;
    i = 0;
    do
    {
        if (!record->active)
            goto found_slot;
        i++;
        record++;
    }
    while (i < 256);
    return record;

found_slot:
    memset(record, 0, sizeof(ExAttackRecord));
    record->active = 1;
    record->position = *reinterpret_cast<const ExAttackVec3 *>(position);
    record->side = side;
    record->opponentSide = static_cast<int>(
        1u - static_cast<unsigned int>(side));
    record->parameter = parameter;
    record->updateCallback = NativeExAttackTemplate(type).updateCallback;
    record->drawCallback = NativeExAttackTemplate(type).drawCallback;
    record->releaseCallback = NativeExAttackTemplate(type).releaseCallback;
    record->timer = 0;
    if (NativeExAttackTemplate(type).initializeCallback(record) != 0)
        record->active = 0;
    return record;
}

ExAttackController *ExAttackController::Register()
{
    ExAttackController *controller = new ExAttackController;
    controller = static_cast<ExAttackController *>(g_ZunMemory.AddToRegistry(
        controller, sizeof(ExAttackController), const_cast<char *>("ExAttackCtrlInf")));
    memset(controller, 0, sizeof(ExAttackController));

    controller->calcChain = g_Chain.CreateElem(
        reinterpret_cast<ChainCallback>(ExAttackController::OnUpdate));
    controller->calcChain->arg = controller;
    controller->calcChain->addedCallback =
        reinterpret_cast<ChainLifetimeCallback>(ExAttackController::AddedCallback);
    if (g_Chain.AddToCalcChain(controller->calcChain, 14) != 0)
        return NULL;

    controller->drawChain0 = g_Chain.CreateElem(
        reinterpret_cast<ChainCallback>(ExAttackController::OnDraw0));
    controller->drawChain0->arg = controller;
    g_Chain.AddToDrawChain(controller->drawChain0, 16);

    controller->drawChain1 = g_Chain.CreateElem(
        reinterpret_cast<ChainCallback>(ExAttackController::OnDraw1));
    controller->drawChain1->arg = controller;
    g_Chain.AddToDrawChain(controller->drawChain1, 29);
    return controller;
}

// --- Merged from src/ExAttackAddedCallback.cpp ---

typedef char ExAttackSide0CharacterAt20[
    ((offsetof(GameManager, sides) +
      offsetof(GameManagerSide, characterId)) == 0x20) ? 1 : -1];
typedef char ExAttackSide1CharacterAt58[
    ((offsetof(GameManager, sides) +
      sizeof(GameManagerSide) +
      offsetof(GameManagerSide, characterId)) == 0x58) ? 1 : -1];
typedef char ExAttackDifficultyAt11C[
    (offsetof(GameManager, difficulty) == 0x11C) ? 1 : -1];

int g_ExAttackBaseLimitTable[21] = {
    9, 8, 11, 20, 15, 25, 9, 9, 10, 10, 20, 10, 9, 10, 10, 10, 20, 20, 20, 20, 20,
};
int g_ExAttackDifficultyScaleTable[15] = {
    1, 1, 1, 2, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};
extern ZunMemory g_ZunMemory;

// The base-limit and difficulty-scale data are original DWORD arrays.
// Keep each side selector and the live difficulty read unmodified.

void __fastcall ResetExAttackRecords(ExAttackController *controller)
{
    ExAttackRecord *record = controller->records;
    for (int i = 0; i < 256; ++i, ++record)
    {
        if (record->active)
        {
            if (record->releaseCallback != NULL)
                record->releaseCallback(record);
            if (record->dynamicData != NULL)
            {
                g_ZunMemory.Free(record->dynamicData);
                record->dynamicData = NULL;
            }
            memset(record, 0, sizeof(ExAttackRecord));
        }
    }
}

int ExAttackController::AddedCallback(ExAttackController *controller)
{
    int selector = g_GameManager.sides[0].characterId;
    controller->sideLimits[0] =
        static_cast<int>(
            static_cast<unsigned int>(g_ExAttackDifficultyScaleTable[selector]) *
            static_cast<unsigned int>(g_GameManager.difficulty) +
            static_cast<unsigned int>(g_ExAttackBaseLimitTable[selector]));

    selector = g_GameManager.sides[1].characterId;
    controller->sideLimits[1] =
        static_cast<int>(
            static_cast<unsigned int>(g_ExAttackDifficultyScaleTable[selector]) *
            static_cast<unsigned int>(g_GameManager.difficulty) +
            static_cast<unsigned int>(g_ExAttackBaseLimitTable[selector]));

    ResetExAttackRecords(controller);
    return 0;
}

// --- Merged from src/ExAttackAllocateDynamicData.cpp ---

void ExAttackRecord::AllocateDynamicData(
    int vmCount, int extraBytes)
{
    this->vmCount = vmCount;
    extraBytes += vmCount * 0x2A4;
    dynamicData = g_ZunMemory.Alloc(
        extraBytes, "./system\\global.h");
    memset(dynamicData, 0, extraBytes);
    extraData =
        reinterpret_cast<unsigned char *>(dynamicData) + vmCount * 0x2A4;
}

// --- Merged from src/ExAttackDraw.cpp ---

typedef char ExAttackNativeVmTypeAndStride[
    (offsetof(ExAttackRecord, vms) == 0x1C &&
     offsetof(AnmVmBase, type) == 0x1FC &&
     sizeof(AnmVm) == 0x2A4) ? 1 : -1];

// ExAttack draw callbacks traverse the genuine contiguous AnmVm array.
// Each VM member remains read independently in the original draw order.

int ExAttackController::OnDraw0(ExAttackController *controller)
{
    int side = 0;
    ExAttackRecord **head = controller->draw0Heads;

    do
    {
        g_Supervisor.ConfigureScreenViewport(side);

        ExAttackRecord *record = *head;
        while (record != 0)
        {
            int vmIndex = 0;
            if (record->vmCount > 0)
            {
                do
                {
                    if (record->vms[vmIndex].type != 0)
                    {
                        record->vms[vmIndex].SetZRotation(record->rotation);
                    }

                    record->vms[vmIndex].pos.x =
                        g_GameManager.TransformPopupX(
                            record->vms[vmIndex].pos2.x +
                            record->position.x);
                    record->vms[vmIndex].pos.y =
                        g_GameManager.TransformPopupY(
                            record->vms[vmIndex].pos2.y +
                            record->position.y);
                    record->vms[vmIndex].pos.z = 0.06f;
                    g_AnmManager->Draw2D(
                        &record->vms[vmIndex]);

                    ++vmIndex;
                }
                while (vmIndex < record->vmCount);
            }

            if (record->drawCallback != 0)
                record->drawCallback(record);
            record = record->next;
        }

        ++side;
        ++head;
    }
    while (side < 2);

    return 1;
}

int ExAttackController::OnDraw1(ExAttackController *controller)
{
    g_Supervisor.ConfigureScreenViewport(2);

    ExAttackRecord *record = controller->draw1Head;
    while (record != 0)
    {
        int vmIndex = 0;
        if (record->vmCount > 0)
        {
            do
            {
                if (record->vms[vmIndex].type != 0)
                {
                    record->vms[vmIndex].SetZRotation(record->rotation);
                }

                record->vms[vmIndex].pos.x =
                    record->vms[vmIndex].pos2.x +
                    record->position.x;
                record->vms[vmIndex].pos.y =
                    record->vms[vmIndex].pos2.y +
                    record->position.y;
                record->vms[vmIndex].pos.z = 0.06f;
                g_AnmManager->Draw2D(
                    &record->vms[vmIndex]);

                ++vmIndex;
            }
            while (vmIndex < record->vmCount);
        }

        if (record->drawCallback != 0)
            record->drawCallback(record);
        record = record->next;
    }

    return 1;
}

// --- Merged from src/ExAttackDrawType19_21.cpp ---

// Both Type19 and Type21 draw routes use the target-proven common prefix
// of the Type19 initializer/update dynamic data record (through +0x684).
// Type21 also owns an extra angle at +0x688, unused by this draw callback.
typedef ExAttackType19Vertex ExAttackTrailVertex;
typedef ExAttackType19Extra ExAttackTrailExtra;
// This callback reads the alpha channel of the native VM ARGB color at +0x1F3.
typedef char ExAttackNativeTrailAlphaAt1F3[
    (offsetof(AnmVmBase, color1Script) +
     offsetof(AnmVmScriptColor, a) == 0x1F3) ? 1 : -1];

struct ExAttackTrailRecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    AnmVm *vms1C;
    Float3 position20;
    int vmCount;
    void *next30;
    ExAttackTrailExtra *extra34;
};

int __fastcall ExAttackDrawCallbackType19_21(ExAttackRecord *base)
{
    ExAttackTrailRecordView *record =
        reinterpret_cast<ExAttackTrailRecordView *>(base);
    ExAttackTrailExtra *extra = record->extra34;

    if (extra->state00 >= 1)
    {
        unsigned char alpha =
            record->vms1C->color1Script.a;

        ExAttackTrailVertex *vertex = &extra->vertices4C[0];
        vertex->pos = extra->history3E8[0];
        float angle = -3.1415927f;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->diffuse =
            (static_cast<unsigned long>(alpha) << 24) | 0x00FFFFFFUL;

        ++vertex;
        Float3 *history = &extra->history3E8[1];
        int remaining = 31;
        do
        {
            if (angle >= 3.1415927f)
                angle -= 6.2831855f;

            vertex->pos.z = 0.0f;
            vertex->pos = *history;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            vertex->diffuse = 0x008080FFUL;

            ++vertex;
            ++history;
            angle += 0.2026834f;
        }
        while (--remaining != 0);

        *vertex = extra->vertices4C[1];

        g_AnmManager->DrawTexturedTriangleFan(
            record->vms1C,
            reinterpret_cast<VertexTex1DiffuseXyzrhw *>(
                extra->vertices4C),
            33);
    }

    extra->drawPending684 = 0;
    return 0;
}

// --- Merged from src/ExAttackInterpolation.cpp ---

void __fastcall ExAttackInterpolate2D(
    float *out,
    float *endPoint,
    float *startPoint,
    float *endTangent,
    float *startTangent,
    float time,
    float duration)
{
    float t = time / duration;
    float startWeight =
        (t - 1.0f) * (t - 1.0f) * (2.0f * t + 1.0f);
    float endWeight = t * t * (3.0f - 2.0f * t);
    float startTangentWeight = (1.0f - t) * (1.0f - t) * t;
    float endTangentWeight = (t - 1.0f) * t * t;

    out[0] =
        endWeight * endPoint[0] + startWeight * startPoint[0] +
        endTangentWeight * endTangent[0] +
        startTangentWeight * startTangent[0];
    out[1] =
        endWeight * endPoint[1] + startWeight * startPoint[1] +
        endTangentWeight * endTangent[1] +
        startTangentWeight * startTangent[1];
}

// --- Merged from src/ExAttackRecordSideState.cpp ---

GameManagerSide *ExAttackRecord::GetSideState()
{
    // Retail scales the signed side DWORD by the real GameManager
    // 0x38-byte side record stride, without a C++ array-bounds check.
    return reinterpret_cast<GameManagerSide *>(
        reinterpret_cast<unsigned int>(&g_GameManager.sides[0]) +
        static_cast<unsigned int>(side) * sizeof(g_GameManager.sides[0]));
}

// --- Merged from src/ExAttackReleaseType4.cpp ---

extern ZunMemory g_ZunMemory;

int __fastcall ExAttackReleaseCallbackType4(ExAttackRecord *record)
{
    if (record->extraData != 0)
        g_ZunMemory.Free(record->extraData);
    record->extraData = 0;
    return 0;
}

// --- Merged from src/ExAttackUpdate.cpp ---

extern ZunMemory g_ZunMemory;

int ExAttackController::OnUpdate(ExAttackController *controller)
{
    ExAttackRecord *record = controller->records;

    if ((g_GameManager.flags & 0x1800u) == 0 &&
        (g_GameManager.sides[0].flags & 1u) == 0)
    {
        controller->drawTails[0] = 0;
        controller->drawTails[1] = 0;
        controller->drawTails[2] = 0;
        controller->drawHeads[0] = 0;
        controller->drawHeads[1] = 0;
        controller->drawHeads[2] = 0;
        controller->activeCounts[1] = 0;
        controller->activeCounts[0] = 0;

        int remaining = 256;
        do
        {
            if (record->active)
            {
                if (record->updateCallback(record))
                {
                    if (record->releaseCallback != 0)
                        record->releaseCallback(record);

                    if (record->dynamicData != 0)
                    {
                        g_ZunMemory.Free(record->dynamicData);
                        record->dynamicData = 0;
                    }
                    record->active = 0;
                }
                else
                {
                    int vmIndex = 0;
                    if (record->vmCount > 0)
                    {
                        int vmOffset = 0;
                        do
                        {
                            g_AnmManager->ExecuteScript(
                                reinterpret_cast<AnmVm *>(
                                    reinterpret_cast<unsigned char *>(
                                        record->dynamicData) + vmOffset));
                            ++vmIndex;
                            vmOffset += sizeof(AnmVm);
                        }
                        while (vmIndex < record->vmCount);
                    }

                    if (controller->drawTails[record->drawListIndex] != 0)
                    {
                        controller->drawTails[record->drawListIndex]->next =
                            record;
                    }
                    else
                    {
                        controller->drawHeads[record->drawListIndex] = record;
                    }

                    ++controller->activeCounts[record->side];
                    controller->drawTails[record->drawListIndex] = record;
                    record->next = 0;
                    record->timer++;
                }
            }

            ++record;
            --remaining;
        }
        while (remaining != 0);
    }

    return 1;
}
