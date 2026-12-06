#include "RuntimePolarMath.hpp"
#include "AnmManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "ExAttackController.hpp"
#include "ExAttackRecordRuntimeView.hpp"
#include "RngRuntimeLeaves.hpp"
#include "Supervisor.hpp"
#include <stddef.h>
#include "ExAttackType3DataView.hpp"
#include "PlayerLifecycleView.hpp"
#include "AsciiManager.hpp"
#include "ExAttackHistory32ExtraView.hpp"
#include "ZunMemory.hpp"
#include "ExAttackType1422ExtraView.hpp"

// --- Merged from src/ExAttackInitType0.cpp ---

struct ExAttackType2InitExtra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};
typedef char ExAttackType2InitExtraSizeIs4C[
    (sizeof(ExAttackType2InitExtra) == 0x4C) ? 1 : -1];

struct ExAttackType0InitRecord
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2InitExtra *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType0(ExAttackRecord *base)
{
    ExAttackType0InitRecord *record =
        reinterpret_cast<ExAttackType0InitRecord *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType2InitExtra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType2InitExtra *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawnPosition40.y =
        g_ReplayRng.GetRandomF32InRange(128.0f);
    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType1.cpp ---

struct ExAttackType2InitExtra_ExAttackInitType1
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};
typedef char ExAttackType2InitExtraSizeIs4C_ExAttackInitType1[
    (sizeof(ExAttackType2InitExtra_ExAttackInitType1) == 0x4C) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType1
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2InitExtra_ExAttackInitType1 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType1(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType1 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType1 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType2InitExtra_ExAttackInitType1));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType2InitExtra_ExAttackInitType1 *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->timer10 = 90;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(64.0f) +
        record->position20.x;
    extra->spawnPosition40.y =
        g_ReplayRng.GetRandomF32SignedInRange(64.0f) +
        record->position20.x;
    extra->spawnPosition40.z = 0.0f;

    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;

    return 0;
}

// --- Merged from src/ExAttackInitType2.cpp ---

struct ExAttackType2InitExtra_ExAttackInitType2
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};
typedef char ExAttackType2InitExtraSizeIs4C_ExAttackInitType2[
    (sizeof(ExAttackType2InitExtra_ExAttackInitType2) == 0x4C) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType2
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2InitExtra_ExAttackInitType2 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType2(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType2 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType2 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType2InitExtra_ExAttackInitType2));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType2InitExtra_ExAttackInitType2 *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawnPosition40.y = 448.0f;
    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType3.cpp ---

namespace Th09EclRunControl {
float __stdcall VectorAngle(float y, float x);
}

int __fastcall ExAttackInitializeCallbackType3(ExAttackRecord *base)
{
    ExAttackType3RecordView *record =
        reinterpret_cast<ExAttackType3RecordView *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(5, sizeof(ExAttackType3Extra));

    ExAttackType3Extra *extra = record->extra34;

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->playerLifecycle->header.anmFile->ExecuteAnmIdx(
            record->vms1C + 0, 9);
    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->playerLifecycle->header.anmFile->ExecuteAnmIdx(
            record->vms1C + 1, 10);
    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->playerLifecycle->header.anmFile->ExecuteAnmIdx(
            record->vms1C + 2, 11);
    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->playerLifecycle->header.anmFile->ExecuteAnmIdx(
            record->vms1C + 3, 12);
    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->playerLifecycle->header.anmFile->ExecuteAnmIdx(
            record->vms1C + 4, 13);

    g_Supervisor.SelectSide(record->opponentSide);
    Player *opponent =
        g_GameManager.sides[record->opponentSide].playerLifecycle;
    ExAttackVec3 opponentPosition;
    opponentPosition.x =
        g_GameManager.TransformPopupX(opponent->position.x);
    opponentPosition.y =
        g_GameManager.TransformPopupY(opponent->position.y);

    g_Supervisor.SelectSide(record->side);
    ExAttackVec3 spawnPosition;
    spawnPosition.x = g_GameManager.TransformPopupX(record->position20.x);
    spawnPosition.y = g_GameManager.TransformPopupY(record->position20.y);
    spawnPosition.z = 0.0f;

    record->position20 =
        *reinterpret_cast<Float3 *>(&spawnPosition);
    record->unknown00 = 2;

    float angle = Th09EclRunControl::VectorAngle(
        opponentPosition.y - spawnPosition.y,
        opponentPosition.x - spawnPosition.x);
    record->angle3C = angle;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 3.5f);
    extra->state00 = 0;

    g_GameManager.exAttackController->Spawn(
        4,
        reinterpret_cast<const Float3 *>(&spawnPosition),
        record->side,
        reinterpret_cast<int>(base));

    Float3 *history = extra->history10;
    int remaining = 32;
    do
    {
        *history++ = record->position20;
    }
    while (--remaining != 0);

    return 0;
}

// --- Merged from src/ExAttackInitType4.cpp ---

struct ExAttackType4ParameterSource
{
    unsigned char unknown00[0x34];
    unsigned char *vectorOwner34;
    unsigned char unknown38[4];
    int value3C;
};

struct ExAttackType4RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType4Extra *extra34;
    ExAttackType4ParameterSource *parameter38;
    int unknown3C;
};

struct ExAttackType4PlayerView
{
    unsigned char unknown000[0xBC];
    AnmLoaded *anmFileBC;
};
typedef char ExAttackType4PlayerAnmAtBC[
    (offsetof(ExAttackType4PlayerView, anmFileBC) == 0xBC) ? 1 : -1];

int __fastcall ExAttackInitializeCallbackType4(ExAttackRecord *base)
{
    ExAttackType4RecordView *record =
        reinterpret_cast<ExAttackType4RecordView *>(base);

    record->vmCount = 5;
    record->dynamicData =
        g_ZunMemory.Alloc(5 * sizeof(AnmVm), "./system\\global.h");

    reinterpret_cast<ExAttackType4PlayerView *>(g_GameManager.sides[record->side].player)->anmFileBC->ExecuteAnmIdx(
        reinterpret_cast<AnmVm *>(record->dynamicData) + 0, 14);
    reinterpret_cast<ExAttackType4PlayerView *>(g_GameManager.sides[record->side].player)->anmFileBC->ExecuteAnmIdx(
        reinterpret_cast<AnmVm *>(record->dynamicData) + 1, 15);
    reinterpret_cast<ExAttackType4PlayerView *>(g_GameManager.sides[record->side].player)->anmFileBC->ExecuteAnmIdx(
        reinterpret_cast<AnmVm *>(record->dynamicData) + 2, 16);
    reinterpret_cast<ExAttackType4PlayerView *>(g_GameManager.sides[record->side].player)->anmFileBC->ExecuteAnmIdx(
        reinterpret_cast<AnmVm *>(record->dynamicData) + 3, 17);
    reinterpret_cast<ExAttackType4PlayerView *>(g_GameManager.sides[record->side].player)->anmFileBC->ExecuteAnmIdx(
        reinterpret_cast<AnmVm *>(record->dynamicData) + 4, 18);

    Float3 *position;
    ExAttackType4Extra *extra = static_cast<ExAttackType4Extra *>(
        g_ZunMemory.Alloc(sizeof(ExAttackType4Extra), "./system\\global.h"));
    record->extra34 = extra;

    g_Supervisor.SelectSide(record->opponentSide);
    position = &record->position20;
    position->x = g_GameManager.InverseTransformPopupX(position->x);
    // Preserve the observed owner-relative Y access; the position view remains
    // useful for X and the history copies below. Both refer to the same vector.
    record->position20.y = g_GameManager.InverseTransformPopupY(record->position20.y);

    record->unknown00 = record->opponentSide;
    record->unknown3C = record->parameter38->value3C;

    Float3 *parameterVector =
        reinterpret_cast<Float3 *>(record->parameter38->vectorOwner34 + 4);
    extra->motion04 = *parameterVector;
    extra->state00 = 0;

    Float3 *history = extra->history10;
    int remaining = 32;
    do
    {
        *history++ = *position;
    }
    while (--remaining != 0);

    return 0;
}

// --- Merged from src/ExAttackInitType5.cpp ---

struct ExAttackType5Extra
{
    int state00;
    Float3 vector04;
    Float3 vector10;
    Float3 point1C;
    Float3 point28;
    Float3 control34;
    Float3 control40;
    Float3 spawn4C;
};
typedef char ExAttackType5ExtraSizeIs58[
    (sizeof(ExAttackType5Extra) == 0x58) ? 1 : -1];

struct ExAttackType5RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType5Extra *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType5(ExAttackRecord *base)
{
    ExAttackType5RecordView *record =
        reinterpret_cast<ExAttackType5RecordView *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(1, sizeof(ExAttackType5Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->effectManager->effectAnm->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType5Extra *extra = record->extra34;
    extra->vector04.x = 0.0f;
    extra->vector04.y = 0.0f;
    extra->vector04.z = 0.0f;
    extra->vector10.x = 0.0f;
    extra->vector10.y = 0.028f;
    extra->vector10.z = 0.0f;
    extra->state00 = 0;
    record->unknown00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control40)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point1C.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point1C.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point1C.z = 0.0f;

    extra->spawn4C.x =
        g_ReplayRng.GetRandomF32SignedInRange(32.0f) +
        g_GameManager.sides[record->opponentSide].playerLifecycle->position.x;
    extra->spawn4C.y = 16.0f;
    extra->spawn4C.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point28.x = g_GameManager.TransformPopupX(extra->spawn4C.x);
    extra->point28.y = g_GameManager.TransformPopupY(extra->spawn4C.y);
    extra->point28.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType10.cpp ---

struct ExAttackType10Extra
{
    int state00;
    Float3 vector04;
    Float3 vector10;
    Float3 point1C;
    Float3 point28;
    Float3 control34;
    Float3 control40;
    Float3 spawn4C;
};
typedef char ExAttackType10ExtraSizeIs58[
    (sizeof(ExAttackType10Extra) == 0x58) ? 1 : -1];

struct ExAttackType10RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType10Extra *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType10(ExAttackRecord *base)
{
    ExAttackType10RecordView *record =
        reinterpret_cast<ExAttackType10RecordView *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(1, sizeof(ExAttackType10Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->effectManager->effectAnm->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType10Extra *extra = record->extra34;
    extra->vector04.x = 0.0f;
    extra->vector04.y = 0.0f;
    extra->vector04.z = 0.0f;
    extra->vector10.x = g_ReplayRng.GetRandomF32SignedInRange(0.001f);
    extra->vector10.y = 0.025f;
    extra->vector10.z = 0.0f;
    extra->state00 = 0;
    record->timer10 = 40;
    record->unknown00 = 2;

    extra->point1C.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point1C.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point1C.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control40)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->spawn4C.x = record->position20.x;
    extra->spawn4C.y = record->position20.y;
    extra->spawn4C.z = 0.0f;

    extra->point28.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point28.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point28.z = 0.0f;

    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType11Type12.cpp ---

struct ExAttackType1112Extra
{
    int state00;
    float unknown04;
    float angle08;
    float angle0C;
    float unknown10;
    Float3 motion14;
    Float3 point20;
    Float3 point2C;
    Float3 control38;
    Float3 control44;
    Float3 spawn50;
};
typedef char ExAttackType1112ExtraSizeIs5C[
    (sizeof(ExAttackType1112Extra) == 0x5C) ? 1 : -1];

struct ExAttackType1112RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType1112Extra *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType11And12(ExAttackRecord *base)
{
    ExAttackType1112RecordView *record =
        reinterpret_cast<ExAttackType1112RecordView *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(1, sizeof(ExAttackType1112Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->effectManager->effectAnm->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType1112Extra *extra = record->extra34;

    g_ReplayRng.GetRandomF32InRange(-3.1415927f);

    extra->motion14.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion14)), record->position20.z, 2.0f);
    extra->angle08 = record->position20.z;
    extra->state00 = 0;

    record->unknown00 = 2;
    record->timer10 = 90;
    record->position20.z = 0.0f;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control38)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control44)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point20.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point20.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point20.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);

    extra->spawn50.x = record->position20.x;
    extra->spawn50.y = record->position20.y;
    extra->spawn50.z = 0.0f;

    extra->point2C.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point2C.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point2C.z = 0.0f;

    g_Supervisor.SelectSide(record->side);

    extra->angle0C =
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f);

    return 0;
}

// --- Merged from src/ExAttackInitType13.cpp ---

struct ExAttackType2InitExtra_ExAttackInitType13
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};
typedef char ExAttackType2InitExtraSizeIs4C_ExAttackInitType13[
    (sizeof(ExAttackType2InitExtra_ExAttackInitType13) == 0x4C) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType13
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2InitExtra_ExAttackInitType13 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType13(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType13 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType13 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType2InitExtra_ExAttackInitType13));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType2InitExtra_ExAttackInitType13 *extra = record->extra34;

    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(128.0f) +
        g_GameManager
            .sides[record->opponentSide].playerLifecycle->position.x;
    extra->spawnPosition40.y =
        g_ReplayRng.GetRandomF32SignedInRange(128.0f) +
        g_GameManager
            .sides[record->opponentSide].playerLifecycle->position.y;

    if (extra->spawnPosition40.y > 432.0f)
        extra->spawnPosition40.y = 432.0f;

    if (extra->spawnPosition40.x < -128.0f)
        extra->spawnPosition40.x = -128.0f;
    else if (extra->spawnPosition40.x > 128.0f)
        extra->spawnPosition40.x = 128.0f;

    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType14.cpp ---

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType14(ExAttackRecord *base)
{
    ExAttackType2InitRecord *record =
        reinterpret_cast<ExAttackType2InitRecord *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType14Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType14Extra *extra = record->extra34;

    float angle =
        g_ReplayRng.GetRandomF32InRange(0.19634955f) + 1.5707964f;
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawn40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawn40.y =
        g_ReplayRng.GetRandomF32InRange(128.0f);
    extra->spawn40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawn40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawn40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);
    extra->value50 = 4.0f;

    return 0;
}

// --- Merged from src/ExAttackInitType15.cpp ---

struct ExAttackType2InitExtra_ExAttackInitType15
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};
typedef char ExAttackType2InitExtraSizeIs4C_ExAttackInitType15[
    (sizeof(ExAttackType2InitExtra_ExAttackInitType15) == 0x4C) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType15
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2InitExtra_ExAttackInitType15 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType15(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType15 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType15 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType2InitExtra_ExAttackInitType15));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType2InitExtra_ExAttackInitType15 *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawnPosition40.y =
        g_ReplayRng.GetRandomF32InRange(200.0f) + 128.0f;
    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType16Type23.cpp ---

struct ExAttackType16Extra
{
    int state00;
    Float3 motion04;
    float scalar10;
    Float3 point14;
    Float3 point20;
    Float3 control2C;
    Float3 control38;
    Float3 spawn44;
};
typedef char ExAttackType16ExtraSizeIs50[
    (sizeof(ExAttackType16Extra) == 0x50) ? 1 : -1];

struct ExAttackType16RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType16Extra *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType16(ExAttackRecord *base)
{
    ExAttackType16RecordView *record =
        reinterpret_cast<ExAttackType16RecordView *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(1, sizeof(ExAttackType16Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->effectManager->effectAnm->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType16Extra *extra = record->extra34;
    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->unknown00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control2C)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control38)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point14.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point14.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point14.z = 0.0f;

    extra->spawn44.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 64.0f);
    extra->spawn44.y = g_ReplayRng.GetRandomF32InRange(128.0f);
    extra->spawn44.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point20.x = g_GameManager.TransformPopupX(extra->spawn44.x);
    extra->point20.y = g_GameManager.TransformPopupY(extra->spawn44.y);
    extra->point20.z = 0.0f;
    g_Supervisor.SelectSide(record->side);
    return 0;
}

int __fastcall ExAttackInitializeCallbackType23(ExAttackRecord *base)
{
    ExAttackType16RecordView *record =
        reinterpret_cast<ExAttackType16RecordView *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(1, sizeof(ExAttackType16Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->effectManager->effectAnm->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType16Extra *extra = record->extra34;
    record->timer10 = 90;
    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->unknown00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control2C)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control38)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point14.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point14.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point14.z = 0.0f;

    extra->spawn44.x = record->position20.x;
    extra->spawn44.y = record->position20.y;
    extra->spawn44.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point20.x = g_GameManager.TransformPopupX(extra->spawn44.x);
    extra->point20.y = g_GameManager.TransformPopupY(extra->spawn44.y);
    extra->point20.z = 0.0f;
    g_Supervisor.SelectSide(record->side);
    return 0;
}

// --- Merged from src/ExAttackInitType17.cpp ---

struct ExAttackType17Extra
{
    int state00;
    float scalar04;
    float scalar08;
    float scalar0C;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
    float unknown4C;
};
typedef char ExAttackType17ExtraSizeIs50[
    (sizeof(ExAttackType17Extra) == 0x50) ? 1 : -1];

struct ExAttackType17RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType17Extra *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType17(ExAttackRecord *base)
{
    ExAttackType17RecordView *record =
        reinterpret_cast<ExAttackType17RecordView *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(1, sizeof(ExAttackType17Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()->effectManager->effectAnm->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType17Extra *extra = record->extra34;

    g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->state00 = 0;
    record->unknown00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawn40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawn40.y = g_ReplayRng.GetRandomF32InRange(128.0f);
    extra->spawn40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x = g_GameManager.TransformPopupX(extra->spawn40.x);
    extra->point1C.y = g_GameManager.TransformPopupY(extra->spawn40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    extra->scalar04 = 0.0f;
    float scalar = g_ReplayRng.GetRandomF32InRange(2.0f);
    extra->scalar0C = 0.0f;
    extra->scalar08 = scalar + 0.5f;

    return 0;
}

// --- Merged from src/ExAttackInitType18.cpp ---

struct ExAttackType18Extra_ExAttackInitType18
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
    unsigned char unknown4C[0x158 - 0x4C];
};
typedef char ExAttackType18ExtraSizeIs158_ExAttackInitType18[
    (sizeof(ExAttackType18Extra_ExAttackInitType18) == 0x158) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType18
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType18Extra_ExAttackInitType18 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType18(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType18 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType18 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(4, sizeof(ExAttackType18Extra_ExAttackInitType18));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType18Extra_ExAttackInitType18 *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawnPosition40.y =
        g_ReplayRng.GetRandomF32InRange(128.0f);
    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType20.cpp ---

struct ExAttackType20InitExtra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
    float speed4C;
    float angle50;
    float angleStep54;
    int counter58;
};
typedef char ExAttackType20InitExtraSizeIs5C[
    (sizeof(ExAttackType20InitExtra) == 0x5C) ? 1 : -1];

struct ExAttackType20InitRecord
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType20InitExtra *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType20(ExAttackRecord *base)
{
    ExAttackType20InitRecord *record =
        reinterpret_cast<ExAttackType20InitRecord *>(base);

    reinterpret_cast<ExAttackRecord *>(record)
        ->AllocateDynamicData(1, sizeof(ExAttackType20InitExtra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType20InitExtra *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->control34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawn40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawn40.y =
        g_ReplayRng.GetRandomF32InRange(144.0f) + 32.0f;
    extra->spawn40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x = g_GameManager.TransformPopupX(extra->spawn40.x);
    extra->point1C.y = g_GameManager.TransformPopupY(extra->spawn40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    extra->speed4C = 1.0f;
    extra->angle50 =
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f);
    float angleStep;
    if (g_ReplayRng.GetRandomU16InRange(2))
        angleStep = 0.10471976f;
    else
        angleStep = -0.10471976f;
    extra->counter58 = 0;
    extra->angleStep54 = angleStep;

    return 0;
}

// --- Merged from src/ExAttackInitType22.cpp ---

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType22(ExAttackRecord *base)
{
    ExAttackType22Record *record =
        reinterpret_cast<ExAttackType22Record *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType22Extra));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->common00.dynamicData), 37);

    Float3 parameter = *record->parameter38;
    ExAttackType22Extra *extra = record->common00.extra34;

    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), parameter.z, 2.0f);
    extra->state00 = 0;
    record->common00.state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->common00.position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->common00.position20.y);
    extra->point10.z = 0.0f;

    extra->spawn40.x = parameter.x;
    extra->spawn40.y = parameter.y;
    extra->spawn40.z = 0.0f;

    g_Supervisor.SelectSide(record->common00.opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawn40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawn40.y);
    extra->point1C.z = 0.0f;

    extra->value50 = 4.0f;
    return 0;
}

// --- Merged from src/ExAttackInitType24.cpp ---

struct ExAttackType18Extra_ExAttackInitType24
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
    unsigned char unknown4C[0x158 - 0x4C];
};
typedef char ExAttackType18ExtraSizeIs158_ExAttackInitType24[
    (sizeof(ExAttackType18Extra_ExAttackInitType24) == 0x158) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType24
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType18Extra_ExAttackInitType24 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType24(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType24 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType24 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(4, sizeof(ExAttackType18Extra_ExAttackInitType24));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType18Extra_ExAttackInitType24 *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->timer10 = 90;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x = record->position20.x;
    extra->spawnPosition40.y = record->position20.y;
    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType25.cpp ---

struct ExAttackType2InitExtra_ExAttackInitType25
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};
typedef char ExAttackType2InitExtraSizeIs4C_ExAttackInitType25[
    (sizeof(ExAttackType2InitExtra_ExAttackInitType25) == 0x4C) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType25
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2InitExtra_ExAttackInitType25 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType25(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType25 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType25 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType2InitExtra_ExAttackInitType25));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType2InitExtra_ExAttackInitType25 *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawnPosition40.y =
        g_ReplayRng.GetRandomF32InRange(128.0f) + 32.0f;
    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}

// --- Merged from src/ExAttackInitType26.cpp ---

struct ExAttackType2InitExtra_ExAttackInitType26
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};
typedef char ExAttackType2InitExtraSizeIs4C_ExAttackInitType26[
    (sizeof(ExAttackType2InitExtra_ExAttackInitType26) == 0x4C) ? 1 : -1];

struct ExAttackType2InitRecord_ExAttackInitType26
{
    int state00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2InitExtra_ExAttackInitType26 *extra34;
};

extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackInitializeCallbackType26(ExAttackRecord *base)
{
    ExAttackType2InitRecord_ExAttackInitType26 *record =
        reinterpret_cast<ExAttackType2InitRecord_ExAttackInitType26 *>(base);

    reinterpret_cast<ExAttackRecord *>(record)->
        AllocateDynamicData(1, sizeof(ExAttackType2InitExtra_ExAttackInitType26));

    reinterpret_cast<ExAttackRecord *>(record)
        ->GetSideState()
        ->effectManager
        ->effectAnm
        ->ExecuteAnmIdx(
            reinterpret_cast<AnmVm *>(record->dynamicData), 37);

    ExAttackType2InitExtra_ExAttackInitType26 *extra = record->extra34;

    float angle = g_ReplayRng.GetRandomF32InRange(-3.1415927f);
    extra->motion04.z = 0.0f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)), angle, 2.0f);
    extra->state00 = 0;
    record->state00 = 2;

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point28)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    SetPolar2D(reinterpret_cast<Float2 *>(&(extra->point34)),
        g_ReplayRng.GetRandomF32SignedInRange(3.1415927f),
        g_ReplayRng.GetRandomF32InRange(192.0f));

    extra->point10.x = g_GameManager.TransformPopupX(record->position20.x);
    extra->point10.y = g_GameManager.TransformPopupY(record->position20.y);
    extra->point10.z = 0.0f;

    extra->spawnPosition40.x =
        g_ReplayRng.GetRandomF32SignedInRange(
            g_GameManager.playfieldWidth * 0.5f - 8.0f);
    extra->spawnPosition40.y =
        g_ReplayRng.GetRandomF32InRange(128.0f) + 200.0f;
    extra->spawnPosition40.z = 0.0f;

    g_Supervisor.SelectSide(record->opponentSide);
    extra->point1C.x =
        g_GameManager.TransformPopupX(extra->spawnPosition40.x);
    extra->point1C.y =
        g_GameManager.TransformPopupY(extra->spawnPosition40.y);
    extra->point1C.z = 0.0f;
    g_Supervisor.SelectSide(record->side);

    return 0;
}
