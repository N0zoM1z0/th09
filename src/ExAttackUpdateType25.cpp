#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "BulletManager.hpp"
#include "BulletSpawnDescriptorCtorView.hpp"
#include "ExAttackController.hpp"
#include "ExAttackInterpolation.hpp"
#include "PlayerLifecycleView.hpp"
#include "RngRuntimeLeaves.hpp"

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
    int opponentSide04;
    int side08;
    int active0C;
    ZunTimer timer10;
    void *dynamicData1C;
    Float3 position20;
    int vmCount2C;
    int unknown30;
    ExAttackType25Extra *extra34;
};

extern AsciiGameManagerView g_GameManager;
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

                g_GameManager.sides[record->opponentSide04]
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
            g_GameManager.sides[record->side08]
                .playerLifecycle->header24.anmFile98->ExecuteAnmIdx(
                    reinterpret_cast<AnmVm *>(record->dynamicData1C),
                    8);
            ++extra->state00;
            record->position20 = extra->spawn40;
            record->unknown00 = record->opponentSide04;
            record->timer10 = 0;
        }
        break;
    }

    return 0;
}
