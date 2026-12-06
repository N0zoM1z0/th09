#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "ExAttackController.hpp"
#include "ExAttackInterpolation.hpp"
#include "PlayerLifecycleView.hpp"
#include "GameManagerRuntimeView.hpp"
#include <stddef.h>
#include "EnemyManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "ExAttackType3DataView.hpp"
#include "Supervisor.hpp"
#include "ExAttackHistory32ExtraView.hpp"
#include "RuntimeAngleMath.hpp"
#include "BulletSpawnDescriptorCtorView.hpp"
#include "RuntimePolarMath.hpp"
#include "BulletManager.hpp"
#include "EffectManager.hpp"
#include "EffectIds.hpp"
#include "SoundPlayer.hpp"
#include "ExAttackType1422ExtraView.hpp"
#include "RngRuntimeLeaves.hpp"
#include "PlayerAngleView.hpp"

// --- Merged from src/ExAttackUpdateType01.cpp ---

struct ExAttackType01Extra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 point28;
    Float3 point34;
    Float3 spawnPosition40;
};

struct ExAttackType01Record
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
    ExAttackType01Extra *extra34;
};

extern GameManager g_GameManager;

int __fastcall ExAttackUpdateCallbackType01(ExAttackRecord *base)
{
    ExAttackType01Record *record =
        reinterpret_cast<ExAttackType01Record *>(base);
    ExAttackType01Extra *extra = record->extra34;
    Float3 collisionSize(24.0f, 24.0f, 0.0f);

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
    {
        if (record->timer10 > 20)
        {
            if (g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0) == 2)
            {
                extra->state00 = 2;
                record->timer10 = 0;
                reinterpret_cast<AnmVm *>(
                    record->dynamicData)->SetInterrupt(1);
                return 0;
            }

            record->position20 += extra->motion04;

            if ((extra->motion04.x < 0.0f &&
                 record->position20.x < -144.0f) ||
                (extra->motion04.x > 0.0f &&
                 record->position20.x > 144.0f))
            {
                extra->motion04.x = -extra->motion04.x;
            }

            extra->motion04.y += 0.04f;
            if (extra->motion04.y > 3.0f)
                extra->motion04.y = 3.0f;

            g_GameManager.sides[record->opponentSide]
                .playerLifecycle->collisionQuery.AppendCircleRecord(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    18.0f,
                    0);

            if (record->position20.y >= 480.0f)
                return 1;
        }
        break;
    }

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->point34.x,
            &extra->point28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData), 9);
            ++extra->state00;
            record->position20 = extra->spawnPosition40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType2.cpp ---

struct ExAttackType2Extra
{
    int state00;
    ExAttackVec3 motion04;
    ExAttackVec3 point10;
    ExAttackVec3 point1C;
    ExAttackVec3 point28;
    ExAttackVec3 point34;
    EnemyFloat3 spawnPosition40;
};
typedef char ExAttackType2ExtraSizeIs4C[
    (sizeof(ExAttackType2Extra) == 0x4C) ? 1 : -1];

struct ExAttackType2RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    void *dynamicData;
    ExAttackVec3 position20;
    int vmCount;
    int unknown30;
    ExAttackType2Extra *extra34;
};
typedef char ExAttackType2TimerAt10[
    (offsetof(ExAttackType2RecordView, timer10) == 0x10) ? 1 : -1];
typedef char ExAttackType2PositionAt20[
    (offsetof(ExAttackType2RecordView, position20) == 0x20) ? 1 : -1];
typedef char ExAttackType2ExtraAt34[
    (offsetof(ExAttackType2RecordView, extra34) == 0x34) ? 1 : -1];

extern GameManager g_GameManager;

int __fastcall ExAttackUpdateCallbackType2(ExAttackRecord *base)
{
    ExAttackType2RecordView *record =
        reinterpret_cast<ExAttackType2RecordView *>(base);
    ExAttackType2Extra *extra = record->extra34;

    if (extra->state00 == 0)
    {
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->point34.x,
            &extra->point28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            int initialVariables[30];
            initialVariables[8] = 0xBFC90FDB;
            g_GameManager.sides[record->opponentSide].enemyManager->
                SpawnEnemyUsingOpposingEcl(
                    8,
                    &extra->spawnPosition40,
                    20,
                    -2,
                    1000,
                    initialVariables);
            return 1;
        }
    }
    return 0;
}

// --- Merged from src/ExAttackUpdateType3.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/pl02.cpp UpdateExAttackType3,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.


typedef char ExAttackType3NativeVmPositionAt288[
    (offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];
typedef char ExAttackType3NativeVmInterruptAt1FE[
    (offsetof(AnmVm, pendingInterrupt) == 0x1FE) ? 1 : -1];

// Type3 owns 32 native 0x0C-byte history entries and the original five
// 0x2A4-byte VMs. The shared type3 record already owns vms1C as AnmVm*;
// preserve its live accesses and original collision call order.

int __fastcall ExAttackUpdateCallbackType3(ExAttackRecord *base)
{
    ExAttackType3UpdateRecord *attack = reinterpret_cast<ExAttackType3UpdateRecord *>(base);
    ExAttackType3UpdateExtra *data = (ExAttackType3UpdateExtra *)attack->extra34;
    PlayerPosition pos0;
    PlayerPosition pos1;
    PlayerPosition pos2;
    int i;

    switch (data->state00)
    {
    case 0:
    {
        for (i = 0x1f; i > 0; i--)
        {
            data->history10[i] = data->history10[(i) - 1];
        }
        data->history10[0] = attack->position20;
        attack->vms1C[1].pos2 = data->history10[6] - attack->position20;
        attack->vms1C[2].pos2 = data->history10[12] - attack->position20;
        attack->vms1C[3].pos2 = data->history10[18] - attack->position20;
        attack->vms1C[4].pos2 = data->history10[24] - attack->position20;
        PlayerPosition size;
        float *s = size;
        s[0] = 12.0f;
        s[1] = 12.0f;
        s[2] = 0.0f;
        g_Supervisor.SelectSide(attack->opponentSide);
        pos0.x = g_GameManager.InverseTransformPopupX(attack->position20.x);
        pos0.y = g_GameManager.InverseTransformPopupY(attack->position20.y);
        pos0.z = 0.0f;
        pos1.x = g_GameManager.InverseTransformPopupX(data->history10[12].x);
        pos1.y = g_GameManager.InverseTransformPopupY(data->history10[12].y);
        pos1.z = 0.0f;
        pos2.x = g_GameManager.InverseTransformPopupX(data->history10[24].x);
        pos2.y = g_GameManager.InverseTransformPopupY(data->history10[24].y);
        pos2.z = 0.0f;
        if (reinterpret_cast<Player *>(g_GameManager.sides[attack->opponentSide].player)->CheckBulletCollision(&pos0, &size, NULL) == 2 ||
            reinterpret_cast<Player *>(g_GameManager.sides[attack->opponentSide].player)->CheckBulletCollision(&pos1, &size, NULL) == 2 ||
            reinterpret_cast<Player *>(g_GameManager.sides[attack->opponentSide].player)->CheckBulletCollision(&pos2, &size, NULL) == 2)
        {
            attack->timer10 = 0;
            data->state00 = 1;
            attack->vms1C[0].SetInterrupt(1);
            attack->vms1C[1].SetInterrupt(1);
            attack->vms1C[2].SetInterrupt(1);
            attack->vms1C[3].SetInterrupt(1);
            attack->vms1C[4].SetInterrupt(1);
            break;
        }
        if (attack->timer10 >= 30)
        {
            attack->position20 += data->motion04;
            if (data->history10[0x1f].x < -32.0f || data->history10[0x1f].x > 672.0f || data->history10[0x1f].y < -32.0f ||
                data->history10[0x1f].y > 512.0f)
            {
                return 1;
            }
        }
        break;
    }
    case 1:
        if (attack->timer10 >= 15)
        {
            return 1;
        }
        break;
    }
    return 0;
}

// --- Merged from src/ExAttackUpdateType4.cpp ---

// Source attacks use the real ExAttackRecord and its shared +0x34
// type-specific extra pointer, not a padded pseudo source record.
typedef char ExAttackType4SourceExtraAt34[
    (offsetof(ExAttackRecord, extraData) == 0x34) ? 1 : -1];

// Both the +0x288 position and the actual interrupt method belong to
// the already reconstructed native 0x2A4-byte AnmVm, not a local VM shadow.
typedef char ExAttackType4NativeVmLayout[
    (sizeof(AnmVm) == 0x2A4 && offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];

struct ExAttackType4UpdateRecord
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    AnmVm *vms1C;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType4UpdateExtra *extra34;
    ExAttackRecord *parameter38;
};



// Player's real collision query is embedded at +0x36C; the query's own
// exact append method is shared with the other ExAttack callbacks.
typedef char ExAttackType4NativePlayerQueryLayout[
    (offsetof(Player, collisionQuery) == 0x36C &&
     sizeof(PlayerCollisionQueryState) == 0x1808) ? 1 : -1];

extern GameManager g_GameManager;

// Type4 walks the original 32-element trail history and five genuine
// 0x2A4-byte VMs. Its two playable opponent sides use the same native
// 0x38-byte GameManager records without any copied lookup tables.

int __fastcall ExAttackUpdateCallbackType4(ExAttackRecord *base)
{
    ExAttackType4UpdateRecord *record =
        reinterpret_cast<ExAttackType4UpdateRecord *>(base);
    ExAttackType4UpdateExtra *extra = record->extra34;

    switch (extra->state00)
    {
    case 1:
        if (record->timer10 >= 15)
            return 1;
        break;

    case 0:
    {
        int historyIndex = 31;
        do
        {
            (extra->history10[historyIndex]) =
                (extra->history10[historyIndex - 1]);
        }
        while (--historyIndex != 0);

        Float3 *position = &record->position20;
        extra->history10[0] = *position;

        Float3 *history6 = &extra->history10[6];
        (record->vms1C[1]).pos2 = *history6 - *position;

        Float3 *history12 = &extra->history10[12];
        (record->vms1C[2]).pos2 = *history12 - *position;

        Float3 *history18 = &extra->history10[18];
        (record->vms1C[3]).pos2 = *history18 - *position;

        Float3 *history24 = &extra->history10[24];
        (record->vms1C[4]).pos2 = *history24 - *position;

        ExAttackRecord *sourceRecord =
            record->parameter38;
        // The source attack is another native 0x4C-byte record; its
        // type-specific extra pointer occupies the real +0x34 member.
        ExAttackType4SourceExtra *sourceExtra =
            reinterpret_cast<ExAttackType4UpdateRecord *>(sourceRecord)->extra34;

        PlayerPosition collisionSize;
        // Retain the exact conversion's call and write through the actual
        // three-float PlayerPosition, not its x-float subobject.
        PlayerPosition *collision = reinterpret_cast<PlayerPosition *>(
            collisionSize.operator float *());
        collision->x = 12.0f;
        collision->y = 12.0f;
        collision->z = 0.0f;

        if (sourceExtra == 0 || sourceExtra->state00 != 0)
        {
            record->timer10 = 0;
            extra->state00 = 1;
            (record->vms1C[0]).SetInterrupt(1);
            (record->vms1C[1]).SetInterrupt(1);
            (record->vms1C[2]).SetInterrupt(1);
            (record->vms1C[3]).SetInterrupt(1);
            (record->vms1C[4]).SetInterrupt(1);
        }
        else if (record->timer10 >= 30)
        {
            *position += extra->motion04;

            (g_GameManager.sides[record->opponentSide])
                .playerLifecycle->collisionQuery.AppendCircleRecord(
                    reinterpret_cast<const PlayerPosition *>(position),
                    12.0f,
                    0);
            (g_GameManager.sides[record->opponentSide])
                .playerLifecycle->collisionQuery.AppendCircleRecord(
                    reinterpret_cast<const PlayerPosition *>(history6),
                    12.0f,
                    0);
            (g_GameManager.sides[record->opponentSide])
                .playerLifecycle->collisionQuery.AppendCircleRecord(
                    reinterpret_cast<const PlayerPosition *>(history12),
                    12.0f,
                    0);
            (g_GameManager.sides[record->opponentSide])
                .playerLifecycle->collisionQuery.AppendCircleRecord(
                    reinterpret_cast<const PlayerPosition *>(history18),
                    12.0f,
                    0);
            (g_GameManager.sides[record->opponentSide])
                .playerLifecycle->collisionQuery.AppendCircleRecord(
                    reinterpret_cast<const PlayerPosition *>(history24),
                    12.0f,
                    0);

            const Float3 *sourceTail = &sourceExtra->history10[24];
            if (sourceTail->x < -32.0f ||
                sourceTail->x > 672.0f ||
                sourceTail->y < -32.0f ||
                sourceTail->y > 512.0f)
            {
                return 1;
            }
        }
        break;
    }

    default:
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType5.cpp ---

struct ExAttackType5UpdateExtra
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

struct ExAttackType5UpdateRecord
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
    ExAttackType5UpdateExtra *extra34;
};

extern GameManager g_GameManager;

int __fastcall ExAttackUpdateCallbackType5(ExAttackRecord *base)
{
    ExAttackType5UpdateRecord *record =
        reinterpret_cast<ExAttackType5UpdateRecord *>(base);
    ExAttackType5UpdateExtra *extra = record->extra34;
    Float3 collisionSize(6.0f, 32.0f, 0.0f);

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 12)
            return 1;
        break;

    case 1:
        if (record->timer10 > 12)
        {
            if (g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0) == 2)
            {
                extra->state00 = 2;
                record->timer10 = 0;
                reinterpret_cast<AnmVm *>(
                    record->dynamicData)->SetInterrupt(1);
                return 0;
            }

            record->position20 += extra->vector04;
            extra->vector04 += extra->vector10;

            if (extra->vector04.y > 4.5f)
                extra->vector04.y = 4.5f;

            g_GameManager.sides[record->opponentSide]
                .playerLifecycle->collisionQuery.AppendBoxRecord(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0);

            if (record->position20.y >= 480.0f)
                return 1;
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point28.x,
            &extra->point1C.x,
            &extra->control40.x,
            &extra->control34.x,
            record->timer10,
            40.0f);

        if (record->timer10 > 40)
        {
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData), 9);
            ++extra->state00;
            record->position20 = extra->spawn4C;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType6.cpp ---

struct ExAttackType6Extra
{
    int state00;
    float unknown04;
    float angle08;
    float angle0C;
    float angularVelocity10;
    Float3 motion14;
    Float3 point20;
    Float3 point2C;
    Float3 control38;
    Float3 control44;
    Float3 spawn50;
};
typedef char ExAttackType6ExtraSizeIs5C[
    (sizeof(ExAttackType6Extra) == 0x5C) ? 1 : -1];

struct ExAttackType6Record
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
    ExAttackType6Extra *extra34;
    int parameter38;
    float rotation3C;
};

typedef char ExAttackType6NativeDescriptorSizeIs214[
    (sizeof(BulletSpawnDescriptorCtorView) == 0x214) ? 1 : -1];
typedef char ExAttackType6NativePlayerAnmAtBC[
    (offsetof(Player, header) +
     offsetof(PlayerHeaderState, anmFile) == 0xBC) ? 1 : -1];



int __fastcall ExAttackUpdateCallbackType6(ExAttackRecord *base)
{
    ExAttackType6Record *record =
        reinterpret_cast<ExAttackType6Record *>(base);
    ExAttackType6Extra *extra = record->extra34;
    Float3 collisionSize(24.0f, 24.0f, 0.0f);

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (record->timer10 > 20)
        {
            if (record->timer10.HasTickedEvery(
                    20 - g_GameManager.rankLevel / 8))
            {
                BulletSpawnDescriptorCtorView storage;
                BulletSpawnDescriptor *descriptor = &storage.descriptor;

                descriptor->position = record->position20;
                descriptor->bulletType = 6;
                descriptor->color = 6;
                descriptor->aimMode = 5;
                descriptor->count1 = 2;
                descriptor->count2 = 1;
                descriptor->angle = extra->angle08;
                descriptor->speed1 = 0.0f;

                descriptor->InstallWaitTransform(0, 0, 80);
                descriptor->InstallVectorAccelerationTransform(
                    1, 0, 120,
                    g_GameManager.rankLevel * 0.00037878787f +
                        0.015833333f,
                    -999.0f);

                descriptor->angleStep = 0.0f;
                descriptor->speed2 = 0.0f;
                descriptor->unknown1FA = 0;
                descriptor->transformFlags = 0x00020014;

                g_GameManager.sides[record->opponentSide]
                    .etama->SpawnBulletPatternPrimary(descriptor);
            }

            if (g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(
                        &record->position20),
                    reinterpret_cast<PlayerPosition *>(
                        &collisionSize),
                    0) == 2)
            {
                extra->state00 = 2;
                record->timer10 = 0;
                reinterpret_cast<AnmVm *>(
                    record->dynamicData)->SetInterrupt(1);
            }
            else
            {
                SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion14)),
                    extra->angle08, 1.5f);
                extra->angle08 = AddNormalizeAngle(
                    extra->angle08, extra->angularVelocity10);
                record->position20 += extra->motion14;

                if (record->position20.y >= 480.0f ||
                    record->position20.y <= -32.0f ||
                    record->position20.x >= 176.0f ||
                    record->position20.x <= -176.0f)
                {
                    return 1;
                }
            }
        }

        record->rotation3C = extra->angle08;
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point2C.x,
            &extra->point20.x,
            &extra->control44.x,
            &extra->control38.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    9);
            ++extra->state00;
            record->position20 = extra->spawn50;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType13.cpp ---

struct ExAttackType13UpdateExtra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
};
typedef char ExAttackType13UpdateExtraSizeIs4C[
    (sizeof(ExAttackType13UpdateExtra) == 0x4C) ? 1 : -1];

struct ExAttackType13UpdateRecord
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
    ExAttackType13UpdateExtra *extra34;
};

extern GameManager g_GameManager;

int __fastcall ExAttackUpdateCallbackType13(ExAttackRecord *base)
{
    ExAttackType13UpdateRecord *record =
        reinterpret_cast<ExAttackType13UpdateRecord *>(base);
    ExAttackType13UpdateExtra *extra = record->extra34;
    Float3 collisionSize(24.0f, 24.0f, 0.0f);

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (record->timer10.HasTickedEvery(2))
        {
            g_GameManager.sides[record->opponentSide]
                .effectManager->SpawnEffect(
                    TH09_EFFECT_SPECIAL_ATTACK_TRAIL,
                    reinterpret_cast<EffectFloat3 *>(&record->position20),
                    1,
                    0xFFFFFFFFU);
        }

        if (record->timer10 > 20)
        {
            if (g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0) == 2)
            {
                extra->state00 = 2;
                record->timer10 = 0;
                reinterpret_cast<AnmVm *>(
                    record->dynamicData)->SetInterrupt(1);
            }
            else
            {
                g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->collisionQuery.AppendCircleRecord(
                        reinterpret_cast<PlayerPosition *>(&record->position20),
                        14.0f,
                        0);
            }

            if (record->timer10 > 300)
            {
                extra->state00 = 2;
                record->timer10 = 0;
                reinterpret_cast<AnmVm *>(
                    record->dynamicData)->SetInterrupt(1);
                return 0;
            }
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->control34.x,
            &extra->control28.x,
            record->timer10,
            180.0f);

        if (record->timer10 > 180)
        {
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    9);
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType14Type22.cpp ---

// The source VM is the same native AnmVm reconstructed by ANM.
typedef char Type1422VmNativeLayout[
    (offsetof(AnmVm, color1) == 0x1F0 &&
     offsetof(AnmVm, flagsWord) == 0x1F8 &&
     offsetof(AnmVm, currentInstruction) == 0x220) ? 1 : -1];

extern GameManager g_GameManager;
extern RngRuntimeView g_ReplayRng;

// The Type14/22 extra owns four native 33-vertex fan rows and
// four native 33-float random rows. Real GameManager side records
// are selected with the original unsigned index expressions.

int __fastcall ExAttackUpdateCallbackType14_22(ExAttackRecord *base)
{
    ExAttackType1422Record *record =
        reinterpret_cast<ExAttackType1422Record *>(base);
    ExAttackType1422Extra *extra = record->extra34;
    Float3 collisionSize(24.0f, 24.0f, 0.0f);

    switch (extra->state00)
    {
    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->point34.x,
            &extra->point28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            g_GameManager.sides[static_cast<unsigned int>(record->side)]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    9);
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;

    case 1:
    {
        PlayerPosition delta;
        delta = g_GameManager.sides[static_cast<unsigned int>(record->opponentSide)]
                    .playerLifecycle->position -
                *reinterpret_cast<PlayerPosition *>(&record->position20);

        record->position20 += extra->motion04;

        if (g_GameManager.sides[static_cast<unsigned int>(record->opponentSide)]
                .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0) == 2 ||
            record->position20.y > 480.0f)
        {
            return 1;
        }

        if (delta.x * delta.x + delta.y * delta.y < 9216.0f)
        {
            g_SoundPlayer.PlaySoundByIdx(
                SOUND_LASER_0,
                record->opponentSide != 0 ? 500 : -500);

            static_cast<AnmVm *>(record->dynamicData)->visible = 0;
            static_cast<AnmVm *>(record->dynamicData)->currentInstruction = NULL;
            static_cast<AnmVm *>(record->dynamicData)->color1 = 0xFFFFFFFFu;

            ++extra->state00;
            record->timer10 = 0;
        }
        break;
    }

    case 2:
    {
        float t = record->timer10;
        float remaining = 1.0f - t * 0.020833334f;
        extra->value50 =
            (1.0f - remaining * remaining) * 64.0f;

        if (record->timer10 > 1)
        {
            if (g_GameManager.sides[static_cast<unsigned int>(record->opponentSide)]
                    .playerLifecycle->CheckBulletCollision(
                        reinterpret_cast<PlayerPosition *>(&record->position20),
                        reinterpret_cast<PlayerPosition *>(&collisionSize),
                        0) == 2)
            {
                ++extra->state00;
                record->timer10 = 0;
            }
            else
            {
                g_GameManager.sides[static_cast<unsigned int>(record->opponentSide)]
                    .playerLifecycle->collisionQuery.AppendCircleRecord(
                        reinterpret_cast<PlayerPosition *>(&record->position20),
                        extra->value50 * 0.80000001f,
                        0);
            }
            if (record->timer10 >= 30)
            {
                ++extra->state00;
                record->timer10 = 0;
            }
        }
        break;
    }

    case 3:
    {
        float angle = -3.1415927f;
        for (int group = 0; group < 4; ++group)
        {
            for (int i = 0; i < 32; ++i)
            {
                if (angle >= 3.1415927f)
                    angle -= 6.2831855f;

                extra->fanGroups2E8[static_cast<unsigned int>(group)][0].pos.z = 0.0f;
                extra->randomD38[static_cast<unsigned int>(group)][static_cast<unsigned int>(i)] =
                    g_ReplayRng.GetRandomF32SignedInRange(
                        record->timer10);
                angle += 0.2026834f;
            }

            angle += 0.050670851f;
        }

        if (record->timer10 >= 30)
            return 1;
        break;
    }

    default:
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType15.cpp ---

struct ExAttackType15Extra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
};
typedef char ExAttackType15ExtraSizeIs4C[
    (sizeof(ExAttackType15Extra) == 0x4C) ? 1 : -1];

struct ExAttackType15Record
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
    ExAttackType15Extra *extra34;
};

extern GameManager g_GameManager;
extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackUpdateCallbackType15(ExAttackRecord *base)
{
    ExAttackType15Record *record =
        reinterpret_cast<ExAttackType15Record *>(base);
    ExAttackType15Extra *extra = record->extra34;

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (record->timer10 > 20)
        {
            BulletSpawnDescriptorCtorView storage;
            BulletSpawnDescriptor *descriptor = &storage.descriptor;

            descriptor->position = record->position20;
            descriptor->bulletType = 19;
            descriptor->aimMode = 5;
            descriptor->count1 = 8;
            descriptor->count2 = 1;
            descriptor->color = 0;
            descriptor->angle =
                g_ReplayRng.GetRandomF32SignedInRange(3.1415927f);
            descriptor->speed1 = 0.2f;

            descriptor->InstallVectorAccelerationTransform(
                0,
                0,
                120,
                0.016666668f,
                -999.0f);

            descriptor->angleStep = 0.0f;
            descriptor->speed2 = 0.0f;
            descriptor->unknown1FA = 0;
            descriptor->transformFlags = 0x10;

            g_GameManager.sides[record->opponentSide]
                .etama->SpawnBulletPatternPrimary(descriptor);

            descriptor->aimMode = 3;
            descriptor->color = 4;
            descriptor->InstallVectorAccelerationTransform(
                0,
                0,
                100,
                0.016f,
                -999.0f);

            g_GameManager.sides[record->opponentSide]
                .etama->SpawnBulletPatternPrimary(descriptor);
            return 1;
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->control34.x,
            &extra->control28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    8);
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType16Type23.cpp ---

struct ExAttackType16UpdateExtra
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
typedef char ExAttackType16UpdateExtraSizeIs50[
    (sizeof(ExAttackType16UpdateExtra) == 0x50) ? 1 : -1];

struct ExAttackType16UpdateRecord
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
    ExAttackType16UpdateExtra *extra34;
};

extern GameManager g_GameManager;

int __fastcall ExAttackUpdateCallbackType16_23(ExAttackRecord *base)
{
    ExAttackType16UpdateRecord *record =
        reinterpret_cast<ExAttackType16UpdateRecord *>(base);
    ExAttackType16UpdateExtra *extra = record->extra34;
    Float3 collisionSize(24.0f, 24.0f, 0.0f);

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (record->timer10 > 20)
        {
            if (g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0) == 2)
            {
                extra->state00 = 2;
                record->timer10 = 0;
                reinterpret_cast<AnmVm *>(
                    record->dynamicData)->SetInterrupt(1);
                return 0;
            }

            record->position20 += extra->motion04;
            extra->motion04.x += extra->scalar10;

            if (record->position20.x < -144.0f ||
                record->position20.x > 144.0f)
            {
                extra->motion04.x *= -1.0f;
            }

            if (record->position20.y >= 464.0f)
                return 1;

            g_GameManager.sides[record->opponentSide]
                .playerLifecycle->collisionQuery.AppendCircleRecord(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    13.0f,
                    0);
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point20.x,
            &extra->point14.x,
            &extra->control38.x,
            &extra->control2C.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            ++extra->state00;
            record->position20 = extra->spawn44;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;

            if (record->position20.x < 0.0f)
            {
                g_GameManager.sides[record->side]
                    .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    11);
                extra->scalar10 = -0.03f;
            }
            else
            {
                g_GameManager.sides[record->side]
                    .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    12);
                extra->scalar10 = 0.03f;
            }

            extra->motion04.y = 2.0f;
            extra->motion04.x = 0.0f;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType17.cpp ---

struct ExAttackType17UpdateExtra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
    short variant4C;
    unsigned char unknown4E[2];
};
typedef char ExAttackType17UpdateExtraSizeIs50[
    (sizeof(ExAttackType17UpdateExtra) == 0x50) ? 1 : -1];

struct ExAttackType17UpdateRecord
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
    ExAttackType17UpdateExtra *extra34;
};

extern GameManager g_GameManager;
extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackUpdateCallbackType17(ExAttackRecord *base)
{
    ExAttackType17UpdateRecord *record =
        reinterpret_cast<ExAttackType17UpdateRecord *>(base);
    ExAttackType17UpdateExtra *extra = record->extra34;
    Float3 collisionSize(24.0f, 24.0f, 0.0f);

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (record->timer10 > 20)
        {
            if (g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0) == 2)
            {
                extra->state00 = 2;
                record->timer10 = 0;
                reinterpret_cast<AnmVm *>(
                    record->dynamicData)->SetInterrupt(1);
                return 0;
            }

            record->position20 += extra->motion04;

            if (extra->variant4C < 2)
            {
                g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->collisionQuery.AppendCircleRecord(
                        reinterpret_cast<PlayerPosition *>(&record->position20),
                        28.0f,
                        0);
            }
            else
            {
                g_GameManager.sides[record->opponentSide]
                    .playerLifecycle->collisionQuery.AppendCircleRecord(
                        reinterpret_cast<PlayerPosition *>(&record->position20),
                        18.0f,
                        0);
            }

            if (record->position20.y >= 512.0f)
                return 1;
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->control34.x,
            &extra->control28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            extra->variant4C =
                static_cast<short>(g_ReplayRng.GetRandomU16InRange(4));
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    extra->variant4C + 9);
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType18Type24.cpp ---

struct ExAttackType1824UpdateExtra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
    float angle4C;
    float speed50;
    int reflected54;
    Float3 trailPositions58[16];
    float trailAngles118[16];
};
typedef char ExAttackType1824UpdateExtraSizeIs158[
    (sizeof(ExAttackType1824UpdateExtra) == 0x158) ? 1 : -1];
typedef char ExAttackType1824TrailPositionsAt58[
    (offsetof(ExAttackType1824UpdateExtra, trailPositions58) == 0x58) ? 1 : -1];
typedef char ExAttackType1824TrailAnglesAt118[
    (offsetof(ExAttackType1824UpdateExtra, trailAngles118) == 0x118) ? 1 : -1];

struct ExAttackType1824RecordView
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    PlayerAnmVm *dynamicData;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType1824UpdateExtra *extra34;
    int parameter38;
    float rotation3C;
};



// The original +0xBC ANM resource and +0x36C collision query are members
// of the same native Player allocation as the other ExAttack receivers.
typedef char ExAttackType1824NativePlayerFields[
    (offsetof(Player, collisionQuery) == 0x36C &&
     offsetof(Player, header) +
         offsetof(PlayerHeaderState, anmFile) == 0xBC) ? 1 : -1];
// The older 101-byte angle helper's receiver/operand projections share
// the same X/Y coordinates as the genuine Player and 12-byte Float3.
typedef char ExAttackType1824NativeAngleStorage[
    (offsetof(Player, position) ==
         offsetof(PlayerAngleView, position) &&
     sizeof(PlayerAngleFloat3View) == sizeof(PlayerPosition) &&
     offsetof(PlayerAngleFloat3View, x) == offsetof(PlayerPosition, x) &&
     offsetof(PlayerAngleFloat3View, y) == offsetof(PlayerPosition, y)) ? 1 : -1];

// Both native attack variants own four contiguous 0x2A4-byte PlayerAnmVm
// records through dynamicData, not an independent byte/void allocation.
typedef char ExAttackType1824NativeVmLayout[
    (sizeof(PlayerAnmVm) == 0x2A4 &&
     sizeof(AnmVm) == sizeof(PlayerAnmVm) &&
     offsetof(AnmVm, pos2) == 0x288) ? 1 : -1];

extern GameManager g_GameManager;

// Both ExAttack sides are the existing native GameManager 0x38-byte
// side records, selected directly by the original side indices.




// The extra record owns the sixteen trail positions/angles; the
// dynamically allocated VMs are real PlayerAnmVm elements.

int __fastcall ExAttackUpdateCallbackType18_24(ExAttackRecord *base)
{
    ExAttackType1824RecordView *record =
        reinterpret_cast<ExAttackType1824RecordView *>(base);
    ExAttackType1824UpdateExtra *extra = record->extra34;
    Float3 collisionSize(24.0f, 24.0f, 0.0f);
    Float3 collisionPoint;

    switch (extra->state00)
    {
    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->control34.x,
            &extra->control28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            g_GameManager.sides[record->side].playerLifecycle->header.anmFile->ExecuteAnmIdx(
                &record->dynamicData[0], 9);
            g_GameManager.sides[record->side].playerLifecycle->header.anmFile->ExecuteAnmIdx(
                &record->dynamicData[1], 10);
            g_GameManager.sides[record->side].playerLifecycle->header.anmFile->ExecuteAnmIdx(
                &record->dynamicData[2], 10);
            g_GameManager.sides[record->side].playerLifecycle->header.anmFile->ExecuteAnmIdx(
                &record->dynamicData[3], 10);

            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;

            extra->angle4C =
                reinterpret_cast<PlayerAngleView *>(
                    g_GameManager.sides[record->opponentSide].playerLifecycle)
                    ->AngleToPoint(
                        reinterpret_cast<PlayerAngleFloat3View *>(&record->position20));
            extra->speed50 = 0.2f;
            extra->reflected54 = 0;

            for (int i = 0; i < 16; ++i)
            {
                extra->trailPositions58[i] = record->position20;
                extra->trailAngles118[i] = record->rotation3C;
            }
        }
        return 0;

    case 1:
        break;

    case 2:
        if (record->timer10 > 20)
            return 1;

    default:
        return 0;
    }

    for (int i = 15; i > 0; --i)
    {
        extra->trailPositions58[i] = extra->trailPositions58[(i) - 1];
        extra->trailAngles118[i] = extra->trailAngles118[i - 1];
    }

    extra->trailPositions58[0] = record->position20;
    extra->trailAngles118[0] = extra->angle4C;

    record->dynamicData[0].SetZRotation(extra->angle4C);

    // The original VM update pairs each trail position with its rotation.
    // Keep each consecutive publication in native script execution order.
    record->dynamicData[1].pos2 =
        extra->trailPositions58[1] - record->position20,
    record->dynamicData[1].SetZRotation(extra->trailAngles118[1]),

    record->dynamicData[2].pos2 =
        extra->trailPositions58[3] - record->position20,
    record->dynamicData[2].SetZRotation(extra->trailAngles118[3]),

    record->dynamicData[3].pos2 =
        extra->trailPositions58[5] - record->position20,
    record->dynamicData[3].SetZRotation(extra->trailAngles118[5]);

    if (record->timer10 > 20)
    {
        SetPolar2D(reinterpret_cast<Float2 *>(&(extra->motion04)),
            extra->angle4C, extra->speed50);
        extra->speed50 += 0.1f;

        if (g_GameManager.sides[record->opponentSide]
                .playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&record->position20),
                    reinterpret_cast<PlayerPosition *>(&collisionSize),
                    0) == 2)
        {
            extra->state00 = 2;
            record->timer10 = 0;
            record->dynamicData[0].SetInterrupt(1);
            record->dynamicData[1].SetInterrupt(1);
            record->dynamicData[2].SetInterrupt(1);
            record->dynamicData[3].SetInterrupt(1);
            return 0;
        }

        record->position20 += extra->motion04;

        if (extra->reflected54 == 0)
        {
            if (record->position20.x < -144.0f)
            {
                extra->motion04.x = -extra->motion04.x;
                extra->angle4C = 3.1415927f - extra->angle4C;
                extra->angle4C = AddNormalizeAngle(extra->angle4C, 0.0f);
                extra->reflected54 = 1;
            }

            else if (record->position20.x > 144.0f)
            {
                extra->motion04.x = -extra->motion04.x;
                extra->angle4C = 3.1415927f - extra->angle4C;
                extra->angle4C = AddNormalizeAngle(extra->angle4C, 0.0f);
                extra->reflected54 = 1;
            }
        }

        SetPolar2D(reinterpret_cast<Float2 *>(&(collisionPoint)),
            extra->angle4C, extra->speed50);
        collisionPoint += record->position20;
        g_GameManager.sides[record->opponentSide]
            .playerLifecycle->collisionQuery.AppendCircleRecord(
                reinterpret_cast<PlayerPosition *>(&collisionPoint),
                12.0f,
                0);

        if (record->position20.y >= 480.0f)
            return 1;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType20.cpp ---

struct ExAttackType20Extra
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
typedef char ExAttackType20ExtraSizeIs5C[
    (sizeof(ExAttackType20Extra) == 0x5C) ? 1 : -1];

struct ExAttackType20Record
{
    int unknown00;
    int opponentSide;
    int side;
    int active0C;
    ZunTimer timer10;
    AnmVm *vm1C;
    Float3 position20;
    int vmCount;
    int unknown30;
    ExAttackType20Extra *extra34;
};

extern GameManager g_GameManager;

int __fastcall ExAttackUpdateCallbackType20(ExAttackRecord *base)
{
    ExAttackType20Record *record =
        reinterpret_cast<ExAttackType20Record *>(base);
    ExAttackType20Extra *extra = record->extra34;

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (!(record->timer10 < 30))
            return 1;

        if (record->timer10.HasTickedEvery(2))
        {
            BulletSpawnDescriptorCtorView storage;
            BulletSpawnDescriptor *descriptor = &storage.descriptor;

            descriptor->position = record->position20;
            descriptor->color =
                static_cast<short>(extra->counter58 % 3);
            descriptor->angle = extra->angle50;
            descriptor->speed1 = extra->speed4C;
            descriptor->bulletType = 21;
            descriptor->aimMode = 5;
            descriptor->count1 = 8;
            descriptor->count2 = 1;
            descriptor->angleStep = 0.0f;
            descriptor->speed2 = 0.0f;
            descriptor->unknown1FA = 0;
            descriptor->transformFlags = 0;

            g_GameManager.sides[record->opponentSide]
                .etama->SpawnBulletPatternSecondary(descriptor);

            extra->angle50 += extra->angleStep54;
            ++extra->counter58;
            extra->speed4C += 0.2f;
            return 0;
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->control34.x,
            &extra->control28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
            record->vm1C->flagsWord &= ~2U;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType25.cpp ---

struct ExAttackType25Extra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
};
typedef char ExAttackType25ExtraSizeIs4C[
    (sizeof(ExAttackType25Extra) == 0x4C) ? 1 : -1];

struct ExAttackType25Record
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
    ExAttackType25Extra *extra34;
};

extern GameManager g_GameManager;
extern RngRuntimeView g_ReplayRng;

int __fastcall ExAttackUpdateCallbackType25(ExAttackRecord *base)
{
    ExAttackType25Record *record =
        reinterpret_cast<ExAttackType25Record *>(base);
    ExAttackType25Extra *extra = record->extra34;

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (record->timer10 > 20)
        {
            if (record->timer10.HasTickedEvery(3))
            {
                BulletSpawnDescriptorCtorView storage;
                BulletSpawnDescriptor *descriptor = &storage.descriptor;

                descriptor->position = record->position20;
                descriptor->position.y += 24.0f;
                descriptor->bulletType = 19;
                descriptor->aimMode = 3;
                descriptor->count1 = 1;
                descriptor->count2 = 1;
                descriptor->color = 1;
                descriptor->angle = 1.57079637f;
                descriptor->speed1 = 1.2f;

                descriptor->InstallPolarAccelerationTransform(
                    0,
                    0,
                    120,
                    g_ReplayRng.GetRandomF32SignedInRange(0.015707964f),
                    0.010833333f);

                descriptor->angleStep = 0.0f;
                descriptor->speed2 = 0.0f;
                descriptor->unknown1FA = 0;
                descriptor->transformFlags = 0x20;

                g_GameManager.sides[record->opponentSide]
                    .etama->SpawnBulletPatternPrimary(descriptor);
            }

            if (record->timer10 > 60)
                return 1;
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->control34.x,
            &extra->control28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    8);
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}

// --- Merged from src/ExAttackUpdateType26.cpp ---

struct ExAttackType26Extra
{
    int state00;
    Float3 motion04;
    Float3 point10;
    Float3 point1C;
    Float3 control28;
    Float3 control34;
    Float3 spawn40;
};
typedef char ExAttackType26ExtraSizeIs4C[
    (sizeof(ExAttackType26Extra) == 0x4C) ? 1 : -1];

struct ExAttackType26Record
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
    ExAttackType26Extra *extra34;
};

extern GameManager g_GameManager;

int __fastcall ExAttackUpdateCallbackType26(ExAttackRecord *base)
{
    ExAttackType26Record *record =
        reinterpret_cast<ExAttackType26Record *>(base);
    ExAttackType26Extra *extra = record->extra34;

    switch (extra->state00)
    {
    case 2:
        if (record->timer10 > 20)
            return 1;
        break;

    case 1:
        if (record->timer10 > 20)
        {
            if (record->timer10.HasTickedEvery(3))
            {
                BulletSpawnDescriptorCtorView storage;
                BulletSpawnDescriptor *descriptor = &storage.descriptor;

                descriptor->position = record->position20;
                descriptor->bulletType = 19;
                descriptor->aimMode = 2;
                descriptor->count1 = 1;
                descriptor->count2 = 1;
                descriptor->color = 2;
                descriptor->angle = 0.0f;
                descriptor->speed1 = 0.2f;

                descriptor->InstallVectorAccelerationTransform(
                    0,
                    0,
                    120,
                    0.0066666668f,
                    -999.0f);

                descriptor->angleStep = 0.0f;
                descriptor->speed2 = 0.0f;
                descriptor->unknown1FA = 0;
                descriptor->transformFlags = 0x10;

                g_GameManager.sides[record->opponentSide]
                    .etama->SpawnBulletPatternPrimary(descriptor);
            }

            if (record->timer10 > 50)
                return 1;
        }
        break;

    case 0:
        ExAttackInterpolate2D(
            &record->position20.x,
            &extra->point1C.x,
            &extra->point10.x,
            &extra->control34.x,
            &extra->control28.x,
            record->timer10,
            90.0f);

        if (record->timer10 > 90)
        {
            g_GameManager.sides[record->side]
                .playerLifecycle->header.anmFile->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData),
                    8);
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}
