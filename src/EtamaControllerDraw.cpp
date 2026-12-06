#include "BulletManager.hpp"
#include "AnmManager.hpp"
#include "EtamaAnmResourceSlot.hpp"
#include "EffectManager.hpp"
#include "RuntimeAngleMath.hpp"
#include "AsciiGameManagerView.hpp"
#include "Supervisor.hpp"
#include <stddef.h>
#include <d3dx8math.h>

// --- Merged from src/EtamaControllerDraw.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// OnDraw adapted from Cirno-Labs/th09 d7653152; original MIT portions retain
// their grant in LICENSE. See THIRD_PARTY_NOTICES.md.


// The native VM position consumed by the renderer begins at Laser+0x208.
typedef char EtamaDrawBodyPositionOffsetIs208[
    (offsetof(Laser, bodyVm) + offsetof(AnmVm, pos) == 0x208) ? 1 : -1];

// The native paired x87 operation stores cosine before sine. VC7.1
// homes both fastcall output pointers for the x87 block.
void __fastcall fsincos(float *sine, float *cosine, float angle)
{
    __asm
    {
        fld angle
        fsincos
        mov eax, cosine
        fstp dword ptr [eax]
        mov eax, sine
        fstp dword ptr [eax]
    }
}

// SDK conversions use the same checked three-float storage and this pointer.
typedef char EtamaSdkVectorLayoutMatchesFloat3[
    (sizeof(D3DXVECTOR3) == sizeof(Float3) && sizeof(Float3) == 12 &&
     offsetof(D3DXVECTOR3, x) == offsetof(Float3, x) &&
     offsetof(D3DXVECTOR3, y) == offsetof(Float3, y) &&
     offsetof(D3DXVECTOR3, z) == offsetof(Float3, z)) ? 1 : -1];

enum BulletRenderState
{
    BULLET_STATE_SPAWN_FAST = 2,
    BULLET_STATE_SPAWN_NORMAL = 3,
    BULLET_STATE_SPAWN_SLOW = 4,
    BULLET_STATE_DESPAWN = 5
};

static int DrawSingleBullet(Bullet *bullet)
{
    AnmVm *vm;
    switch (bullet->state)
    {
    case BULLET_STATE_SPAWN_FAST:
        vm = &bullet->sprites.spawnFastVm;
        break;
    case BULLET_STATE_SPAWN_NORMAL:
        vm = &bullet->sprites.spawnNormalVm;
        break;
    case BULLET_STATE_SPAWN_SLOW:
        vm = &bullet->sprites.spawnSlowVm;
        break;
    case BULLET_STATE_DESPAWN:
        vm = &bullet->sprites.despawnVm;
        break;
    default:
        vm = &bullet->sprites.bulletVm;
        break;
    }

    // Keep both exact SDK operator float*() calls, but access the genuine
    // three-float vectors rather than indexing past a float subobject.
    D3DXVECTOR3 *position = reinterpret_cast<D3DXVECTOR3 *>(
        reinterpret_cast<D3DXVECTOR3 &>(bullet->position).operator float *());
    D3DXVECTOR3 *vmPosition = reinterpret_cast<D3DXVECTOR3 *>(
        reinterpret_cast<D3DXVECTOR3 &>(vm->pos).operator float *());
    vmPosition->x = g_GameManager.TransformPopupX(position->x);
    vmPosition->y = g_GameManager.TransformPopupY(position->y);
    vmPosition->z = 0.05f;
    vm->color1 |= 0x00FFFFFFu;

    // VM script `type` is the real native signed 16-bit +0x1FC word;
    // it aliases unknown_01FC and the ANM interpreter's opcode field.
    if (vm->type != 0)
        vm->SetZRotation(AddNormalizeAngle(1.5707964f + bullet->angle, 0.0f));

    return g_AnmManager->Draw2D(vm);
}

int EtamaController::OnDraw(EtamaController *mgr)
{
    int i;
    float s;
    float ca;
    Laser *laser;
    float len;
    float scale;
    Bullet *bullet;

    g_Supervisor.ConfigureGameplayViewport(mgr->sideIndex);
    laser = mgr->lasers;
    for (i = 0x30; i != 0; i--, laser++)
    {
        if (!laser->inUse)
        {
            continue;
        }
        fsincos(&s, &ca, laser->angle);
        len = (laser->endOffset - laser->startOffset) / 2.0f + laser->startOffset;
        reinterpret_cast<D3DXVECTOR3 &>(laser->bodyVm.pos)[0] = g_GameManager.TransformPopupX(len * ca + reinterpret_cast<D3DXVECTOR3 &>(laser->position)[0]);
        reinterpret_cast<D3DXVECTOR3 &>(laser->bodyVm.pos)[1] = g_GameManager.TransformPopupY(len * s + reinterpret_cast<D3DXVECTOR3 &>(laser->position)[1]);
        reinterpret_cast<D3DXVECTOR3 &>(laser->bodyVm.pos)[2] = 0.07f;
        laser->color = laser->color & 0xff000000 | 0xffffff;
        g_AnmManager->Draw2D(&laser->bodyVm);
        if ((laser->startOffset < 16.0f || laser->speed == 0.0f) && (laser->hideCapDuringStartup == 0 || laser->state != 0))
        {
            reinterpret_cast<D3DXVECTOR3 &>(laser->startCapVm.pos)[0] = g_GameManager.TransformPopupX(ca * laser->startOffset + reinterpret_cast<D3DXVECTOR3 &>(laser->position)[0]);
            reinterpret_cast<D3DXVECTOR3 &>(laser->startCapVm.pos)[1] = g_GameManager.TransformPopupY(s * laser->startOffset + reinterpret_cast<D3DXVECTOR3 &>(laser->position)[1]);
            reinterpret_cast<D3DXVECTOR3 &>(laser->startCapVm.pos)[2] = 0.05f;
            laser->startCapVm.color1 = laser->bodyVm.color1;
            laser->startCapVm.flag6 = 1;
            laser->startCapVm.color1 = laser->startCapVm.color1 & 0xffffff | 0xff000000;
            scale = laser->width / 10.0f;
            laser->startCapVm.scale.y = laser->startCapVm.scale.x = scale * ((16.0f - laser->startOffset) / 16.0f);
            if (laser->startCapVm.scale.x <= 0.0f)
            {
                laser->startCapVm.scale.y = laser->startCapVm.scale.x = scale;
            }
            g_AnmManager->Draw2D(&laser->startCapVm);
        }
    }
    for (i = 0; i < 6; i++)
    {
        // The six draw heads are the native EtamaController::drawBuckets array.
        bullet = mgr->drawBuckets[i];
        while (bullet != NULL)
        {
            DrawSingleBullet(bullet);
            bullet = bullet->nextInDrawBucket;
        }
    }
    mgr->sideState->effectManager->DrawBulletLayerEffects();
    return 1;
}

namespace
{

// This is the native 0x44-byte sprite owned by the ANM loader, not an
// Etama-only 0x34-byte approximation. The exact sprite-assignment leaf and
// Enemy's 3,900-byte OnUpdate independently bind this height at +0x30.
typedef char EtamaNativeSpriteHeightAt30[
    (sizeof(AnmLoadedSprite) == 0x44 &&
     offsetof(AnmLoadedSprite, heightPx) == 0x30) ? 1 : -1];

static const int kBulletSpriteScripts[23][5] = {
    {0, 18, 19, 20, 15}, {1, 21, 22, 23, 16}, {2, 21, 22, 23, 16},
    {3, 21, 22, 23, 16}, {4, 21, 22, 23, 16}, {5, 21, 22, 23, 16},
    {6, 21, 22, 23, 16}, {7, 24, 24, 24, 17}, {8, 24, 24, 24, 17},
    {9, 24, 24, 24, 17}, {25, 27, 27, 27, 26}, {96, 21, 22, 23, 16},
    {97, 21, 22, 23, 16}, {98, 21, 22, 23, 16}, {99, 24, 24, 24, 17},
    {100, 24, 24, 24, 17}, {101, 21, 22, 23, 16}, {102, 21, 22, 23, 16},
    {103, 24, 24, 24, 17}, {104, 24, 24, 24, 17}, {105, 24, 24, 24, 17},
    {106, 21, 22, 23, 16}, {107, 24, 24, 24, 17},
};



} // namespace

int EtamaController::AddedCallback(EtamaController *controller)
{
    {
        AnmManager *anmManager = g_AnmManager;
        AnmLoaded *anm = anmManager->GetAnm(ANM_FILE_SLOT_ETAMA);
        if (anm->rawData04 == NULL)
            anm = anmManager->PreloadAnm(ANM_FILE_SLOT_ETAMA, const_cast<char *>("etama.anm"));
        controller->bulletAnm = anm;
        if (anm == NULL)
            return -1;
    }

    // Each of the 23 native script-table rows owns five original integers;
    // live script reads retain their original call and switch order.
    for (unsigned int i = 0; i < sizeof(kBulletSpriteScripts) / sizeof(kBulletSpriteScripts[0]); ++i)
    {
        // The active template is the genuine 0xD48-byte indexed record.
        BulletTypeSprites *sprites = &controller->bulletTypeSprites[i];
        controller->bulletAnm
            ->SetAndExecuteScriptIdx(&sprites->bulletVm, kBulletSpriteScripts[i][0]);
        controller->bulletAnm
            ->SetAndExecuteScriptIdx(&sprites->spawnFastVm, kBulletSpriteScripts[i][1]);
        // Preserve the original element lvalue across the VM script call.
        const int &normalScript = kBulletSpriteScripts[i][2];
        controller->bulletAnm
            ->SetAndExecuteScriptIdx(&sprites->spawnNormalVm, normalScript);
        controller->bulletAnm
            ->SetAndExecuteScriptIdx(&sprites->spawnSlowVm, kBulletSpriteScripts[i][3]);
        controller->bulletAnm
            ->SetAndExecuteScriptIdx(&sprites->despawnVm, kBulletSpriteScripts[i][4]);

        sprites->bulletVm.disableZWrite = 1;
        sprites->spawnFastVm.disableZWrite = 1;
        sprites->spawnNormalVm.disableZWrite = 1;
        sprites->spawnSlowVm.disableZWrite = 1;
        sprites->despawnVm.disableZWrite = 1;

        sprites->unknownD44 = sprites->bulletVm.activeSpriteIndex;
        sprites->bulletVm.baseSpriteIndex = sprites->bulletVm.activeSpriteIndex;
        sprites->spriteHeightPx =
            static_cast<unsigned char>(sprites->bulletVm.loadedSprite->heightPx);

        if (sprites->bulletVm.loadedSprite->heightPx <= 8.0f)
        {
            sprites->collisionSize.x = 4.0f;
            sprites->collisionSize.y = 4.0f;
            sprites->drawBucketIndex = 5;
        }
        else if (sprites->bulletVm.loadedSprite->heightPx <= 16.0f)
        {
            switch (kBulletSpriteScripts[i][0])
            {
            case 2: case 4: case 6: case 96: case 97: case 98:
            case 101: case 102:
                sprites->collisionSize.x = 4.0f;
                sprites->collisionSize.y = 4.0f;
                sprites->drawBucketIndex = 4;
                break;
            case 5:
                sprites->collisionSize.x = 4.0f;
                sprites->collisionSize.y = 4.0f;
                sprites->drawBucketIndex = 3;
            case 106:
                sprites->collisionSize.x = 4.0f;
                sprites->collisionSize.y = 4.0f;
                sprites->drawBucketIndex = 4;
                break;
            default:
                sprites->collisionSize.x = 6.0f;
                sprites->collisionSize.y = 6.0f;
                sprites->drawBucketIndex = 3;
                break;
            }
        }
        else if (sprites->bulletVm.loadedSprite->heightPx <= 32.0f)
        {
            switch (kBulletSpriteScripts[i][0])
            {
            case 8: case 103: case 104: case 105: case 107:
                sprites->collisionSize.x = 5.0f;
                sprites->collisionSize.y = 5.0f;
                sprites->drawBucketIndex = 2;
                break;
            case 9: case 99: case 100:
                sprites->collisionSize.x = 8.0f;
                sprites->collisionSize.y = 8.0f;
                sprites->drawBucketIndex = 1;
                break;
            default:
                sprites->collisionSize.x = 10.0f;
                sprites->collisionSize.y = 10.0f;
                sprites->drawBucketIndex = 1;
                break;
            }
        }
        else
        {
            sprites->drawBucketIndex = 0;
            sprites->collisionSize.x = 24.0f;
            sprites->collisionSize.y = 24.0f;
        }
    }

    return 0;
}

// --- Merged from src/EtamaControllerCtor.cpp ---

EtamaController::EtamaController()
{
    this->Initialize();
}

// --- Merged from src/BulletNativeConstructors.cpp ---

// Original TH09 constructor semantics arise from the actual native members:
// AnmVm groups, Bullet's ZunTimer pair and transform-state array, and Laser's
// two AnmVm members plus its timer. The Bullet carrier is /Ob0: VC7.1 then
// emits the native EH vector-constructor call for its seven 0x2C states;
// /Ob1 instead expands that array into a loop and misses the retail body.
BulletTypeSprites::BulletTypeSprites()
{
}

Bullet::Bullet()
{
}

Laser::Laser()
{
}

// These physical offsets are proved independently by the exact Etama
// constructor and the original Bullet/Laser caller operands.
typedef char BulletNativeConstructionMembersAtTargetOffsets[
    (sizeof(BulletTypeSprites) == 0xD48 &&
     offsetof(BulletTypeSprites, bulletVm) == 0x00 &&
     offsetof(BulletTypeSprites, spawnFastVm) == 0x2A4 &&
     offsetof(BulletTypeSprites, spawnNormalVm) == 0x548 &&
     offsetof(BulletTypeSprites, spawnSlowVm) == 0x7EC &&
     offsetof(BulletTypeSprites, despawnVm) == 0xA90 &&
     sizeof(Bullet) == 0x10C4 &&
     offsetof(Bullet, sprites) == 0x04 &&
     offsetof(Bullet, stateTimer) == 0xD88 &&
     offsetof(Bullet, activeTimer) == 0xD94 &&
     offsetof(Bullet, exStates) == 0xF88 &&
     sizeof(BulletExState) == 0x2C &&
     offsetof(BulletExState, timer) == 0x00 &&
     sizeof(Laser) == 0x59C &&
     offsetof(Laser, startCapVm) == 0x2A4 &&
     offsetof(Laser, timer) == 0x588) ? 1 : -1];
