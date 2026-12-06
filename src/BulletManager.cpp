#include "RuntimePolarMath.hpp"
#include "BulletManager.hpp"
#include "EtamaNativePoolLimits.hpp"
#include "ZunMemory.hpp"
#include "SoundPlayer.hpp"
#include "RuntimeAngleMath.hpp"
#include "AnmManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "PlayerLifecycleView.hpp"
#include "PlayerAngleView.hpp"
#include "RngRuntimeLeaves.hpp"
#include "Supervisor.hpp"
#include <math.h>
#include <new>
#include <string.h>
#include "BulletSpawnDescriptorCtorView.hpp"
#include "EtamaAnmResourceSlot.hpp"
#include <stddef.h>

// --- Merged from src/BulletManager.cpp ---

extern Chain g_Chain;
extern long double __stdcall AnmProjectionAbs(float value);
namespace Th09EclRunControl
{
float __stdcall VectorAngle(float y, float x);
}

// The source's old private sprite view misnamed two original fields.
// The original +0x30 belongs to native heightPx and +0x34 to widthPx;
// preserve observed PE displacement addresses when adopting the native type.
typedef char BulletNativeAnmLoadedSpriteDimensions[
    (sizeof(AnmLoadedSprite) == 0x44 &&
     offsetof(AnmLoadedSprite, heightPx) == 0x30 &&
     offsetof(AnmLoadedSprite, widthPx) == 0x34) ? 1 : -1];

extern RngRuntimeView g_ReplayRng;

// Bullet collisions use the constructed Player. The separately
// exact angle receiver is a projection onto that same Player allocation,
// with both native position types sharing their full XYZ layout.
typedef char BulletNativePlayerAngleStorage[
    (offsetof(PlayerAngleView, position) == offsetof(Player, position) &&
     sizeof(PlayerAngleFloat3View) == sizeof(Float3) &&
     sizeof(PlayerPosition) == sizeof(Float3)) ? 1 : -1];

// The retained Bullet side subview is physically one native GameManager
// side slot; the original world flags and playfield callee belong to the
// canonical 0x4A7D90 GameManager allocation, not a second root.
// The laser and bullet append receivers are the real Player's collision
// subobject at +0x36C, not four synthetic byte-offset pointers.
typedef char BulletNativePlayerCollisionQueryAt36C[
    (offsetof(Player, collisionQuery) == 0x36C &&
     sizeof(PlayerCollisionQueryState) == 0x1808) ? 1 : -1];

typedef char BulletNativeGameManagerOwner[
    (offsetof(GameManager, sides) == 0 &&
     sizeof(GameManagerSide) == 0x38 &&
     offsetof(GameManager, flags) == 0x134 &&
     offsetof(GameManagerSide, playerLifecycle) == 0x04 &&
     offsetof(GameManagerSide, effectManager) == 0x0C &&
     offsetof(GameManagerSide, player) == 0x04 &&
     offsetof(GameManagerSide, effectManager) == 0x0C) ? 1 : -1];

int g_BulletSpriteOffsetSmall[16] = {
    0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 0,
};
int g_BulletSpriteOffsetMedium[8] = { 0, 1, 1, 2, 2, 3, 4, 0 };


static const float kPi = 3.1415927f;
static const float kTwoPi = 6.2831855f;

enum BulletState
{
    BULLET_STATE_UNUSED = 0,
    BULLET_STATE_FIRED = 1,
    BULLET_STATE_SPAWNING_FAST = 2,
    BULLET_STATE_SPAWNING_NORMAL = 3,
    BULLET_STATE_SPAWNING_SLOW = 4,
    BULLET_STATE_DESPAWNING = 5,
    BULLET_STATE_SENTINEL = 6,
};

enum BulletTransformFlags
{
    BULLET_TRANSFORM_DECELERATE = 0x1,
    BULLET_TRANSFORM_SPAWN_FAST = 0x2,
    BULLET_TRANSFORM_SPAWN_NORMAL = 0x4,
    BULLET_TRANSFORM_SPAWN_SLOW = 0x8,
    BULLET_TRANSFORM_ACCELERATE_VECTOR = 0x10,
    BULLET_TRANSFORM_ACCELERATE_POLAR = 0x20,
    BULLET_TRANSFORM_CHANGE_DIRECTION_RELATIVE = 0x40,
    BULLET_TRANSFORM_CHANGE_DIRECTION_AIMED = 0x80,
    BULLET_TRANSFORM_CHANGE_DIRECTION_ABSOLUTE = 0x100,
    BULLET_TRANSFORM_PLAY_SPAWN_SOUND = 0x200,
    BULLET_TRANSFORM_BOUNCE_ALL_EDGES = 0x400,
    BULLET_TRANSFORM_BOUNCE_EXCEPT_BOTTOM = 0x800,
    BULLET_TRANSFORM_CANCEL_IMMUNE = 0x1000,
    BULLET_TRANSFORM_WAIT = 0x20000,
    BULLET_TRANSFORM_WRAP_X = 0x400000,
    BULLET_TRANSFORM_WRAP_Y = 0x800000,
};

enum BulletAimMode
{
    BULLET_AIM_FAN_AIMED = 0,
    BULLET_AIM_FAN = 1,
    BULLET_AIM_CIRCLE_AIMED = 2,
    BULLET_AIM_CIRCLE = 3,
    BULLET_AIM_OFFSET_CIRCLE_AIMED = 4,
    BULLET_AIM_OFFSET_CIRCLE = 5,
    BULLET_AIM_RANDOM_ANGLE = 6,
    BULLET_AIM_RANDOM_SPEED = 7,
    BULLET_AIM_RANDOM = 8,
};

// Etama's playable sides use real 0x38-byte GameManager records.
// The two sprite-offset tables likewise contain native DWORD elements;
// retain the original index expressions without extra range checks.
static AnmLoadedSprite *GetLoadedSprite(const AnmVm *vm)
{
    return vm->loadedSprite;
}

static const AnmVm *CopyBulletAnmVmCore(const AnmVm *src, AnmVm *dst)
{
    *dst = *src;
    return src;
}

// Original signed sprite IDs and script-selected offsets are added as
// native i386 DWORD words, including the full signed-overflow boundary.
#define TH09_ETAMA_NATIVE_SPRITE_ID(baseId, delta) \
    static_cast<int>(static_cast<unsigned int>(baseId) + \
                     static_cast<unsigned int>(delta))

void EtamaController::SelectBulletSprite(
    AnmVm *dst, const AnmVm *base, const AnmVm *sizeSource, int offset)
{
    int baseSprite = base->activeSpriteIndex;
    if (dst->activeSpriteIndex != TH09_ETAMA_NATIVE_SPRITE_ID(baseSprite, offset))
    {
        AnmLoadedSprite *sprite =
            sizeSource->loadedSprite;
        if (sprite->heightPx <= 16.0f)
        {
            this->bulletAnm->SetSprite(
                dst, TH09_ETAMA_NATIVE_SPRITE_ID(baseSprite, g_BulletSpriteOffsetSmall[offset]));
            return;
        }
        else if (sprite->heightPx <= 32.0f)
        {
            this->bulletAnm->SetSprite(
                dst, TH09_ETAMA_NATIVE_SPRITE_ID(baseSprite, g_BulletSpriteOffsetMedium[offset]));
            return;
        }
        else
        {
            this->bulletAnm->SetSprite(dst, TH09_ETAMA_NATIVE_SPRITE_ID(baseSprite, offset));
            return;
        }
    }
}

#undef TH09_ETAMA_NATIVE_SPRITE_ID

void Bullet::Deactivate()
{
    this->state = BULLET_STATE_UNUSED;
    this->stateTimer = 0;
    this->activeTimer = 0;
}

static void UpdateBulletDeceleration(Bullet *bullet)
{
    float magnitude;
    BulletExState &state = bullet->exStates[0];
    if (state.timer <= 16)
    {
        magnitude = 5.0f - (float)state.timer * (5.0f / 16.0f);
        SetPolar2D(reinterpret_cast<Float2 *>(&(bullet->velocity)),
            bullet->angle, (magnitude + bullet->speed) * g_Supervisor.framerateMultiplier);
    }
    else
    {
        bullet->activeTransformFlags ^= BULLET_TRANSFORM_DECELERATE;
    }
    state.timer++;
}

static void UpdateBulletVectorAcceleration(Bullet *bullet)
{
    BulletExState &state = bullet->exStates[1];
    if (state.timer >= state.durationFrames)
    {
        bullet->activeTransformFlags &= ~BULLET_TRANSFORM_ACCELERATE_VECTOR;
    }
    else
    {
        bullet->velocity += bullet->exStates[1].vector * g_Supervisor.framerateMultiplier;
        if ((float)AnmProjectionAbs(bullet->velocity.x) > 0.0001f ||
            (float)AnmProjectionAbs(bullet->velocity.y) > 0.0001f)
            bullet->angle = Th09EclRunControl::VectorAngle(
                bullet->velocity.y, bullet->velocity.x);
    }
    state.timer++;
}

static void UpdateBulletPolarAcceleration(Bullet *bullet)
{
    BulletExState &state = bullet->exStates[2];
    if (state.timer >= state.durationFrames)
    {
        bullet->activeTransformFlags &= ~BULLET_TRANSFORM_ACCELERATE_POLAR;
    }
    else
    {
        bullet->angle = AddNormalizeAngle(
            bullet->angle,
            g_Supervisor.framerateMultiplier * bullet->exStates[2].angleDelta);
        bullet->speed +=
            g_Supervisor.framerateMultiplier * bullet->exStates[2].speedDelta;
        SetPolar2D(reinterpret_cast<Float2 *>(&(bullet->velocity)),
            bullet->angle, g_Supervisor.framerateMultiplier * bullet->speed);
    }
    state.timer++;
}

static void UpdateBulletRelativeDirectionChange(Bullet *bullet)
{
    float magnitude;
    BulletExState &state = bullet->exStates[3];
    int interval = bullet->exStates[3].directionChangeIntervalFrames;
    if (state.timer >= interval)
    {
        if (bullet->transformSound >= 0)
            g_SoundPlayer.PlaySoundByIdx(bullet->transformSound, 0);
        bullet->exStates[3].directionChangesCompleted = static_cast<int>(
            static_cast<unsigned int>(
                bullet->exStates[3].directionChangesCompleted) + 1u);
        if (bullet->exStates[3].directionChangesCompleted >=
            bullet->exStates[3].directionChangeRepeatCount)
            bullet->activeTransformFlags &= ~BULLET_TRANSFORM_CHANGE_DIRECTION_RELATIVE;
        bullet->angle += bullet->exStates[3].directionChangeAngle;
        bullet->speed = bullet->exStates[3].directionChangeSpeed;
        magnitude = bullet->speed;
        state.timer = 0;
    }
    else
    {
        magnitude = bullet->speed -
                    ((float)state.timer * bullet->speed) / interval;
    }
    SetPolar2D(reinterpret_cast<Float2 *>(&(bullet->velocity)),
        bullet->angle, magnitude * g_Supervisor.framerateMultiplier);
    state.timer++;
}

static void UpdateBulletAbsoluteDirectionChange(Bullet *bullet)
{
    float magnitude;
    BulletExState &state = bullet->exStates[3];
    int interval = bullet->exStates[3].directionChangeIntervalFrames;
    if (state.timer >= interval)
    {
        if (bullet->transformSound >= 0)
            g_SoundPlayer.PlaySoundByIdx(bullet->transformSound, 0);
        bullet->exStates[3].directionChangesCompleted = static_cast<int>(
            static_cast<unsigned int>(
                bullet->exStates[3].directionChangesCompleted) + 1u);
        if (bullet->exStates[3].directionChangesCompleted >=
            bullet->exStates[3].directionChangeRepeatCount)
            bullet->activeTransformFlags &= ~BULLET_TRANSFORM_CHANGE_DIRECTION_ABSOLUTE;
        bullet->angle = bullet->exStates[3].directionChangeAngle;
        bullet->speed = bullet->exStates[3].directionChangeSpeed;
        magnitude = bullet->speed;
        state.timer = 0;
    }
    else
    {
        magnitude = bullet->speed -
                    ((float)state.timer * bullet->speed) / interval;
    }
    SetPolar2D(reinterpret_cast<Float2 *>(&(bullet->velocity)),
        bullet->angle, magnitude * g_Supervisor.framerateMultiplier);
    state.timer++;
}

static void UpdateBulletAimedDirectionChange(Bullet *bullet)
{
    float magnitude;
    BulletExState &state = bullet->exStates[3];
    int interval = bullet->exStates[3].directionChangeIntervalFrames;
    if (state.timer >= interval)
    {
        if (bullet->transformSound >= 0)
            g_SoundPlayer.PlaySoundByIdx(bullet->transformSound, 0);
        bullet->exStates[3].directionChangesCompleted = static_cast<int>(
            static_cast<unsigned int>(
                bullet->exStates[3].directionChangesCompleted) + 1u);
        if (bullet->exStates[3].directionChangesCompleted >=
            bullet->exStates[3].directionChangeRepeatCount)
            bullet->activeTransformFlags &= ~BULLET_TRANSFORM_CHANGE_DIRECTION_AIMED;
        bullet->angle = AddNormalizeAngle(
            reinterpret_cast<PlayerAngleView *>(bullet->controller->sideState->playerLifecycle)->AngleToPoint(reinterpret_cast<PlayerAngleFloat3View *>(&bullet->position)),
            bullet->exStates[3].directionChangeAngle);
        bullet->speed = bullet->exStates[3].directionChangeSpeed;
        magnitude = bullet->speed;
        state.timer = 0;
    }
    else
    {
        magnitude = bullet->speed -
                    ((float)state.timer * bullet->speed) / interval;
    }
    SetPolar2D(reinterpret_cast<Float2 *>(&(bullet->velocity)),
        bullet->angle, magnitude * g_Supervisor.framerateMultiplier);
    state.timer++;
}

static void UpdateBulletBoundaryBounce(Bullet *bullet)
{
    float magnitude;
    AnmLoadedSprite *sprite = bullet->sprites.bulletVm.loadedSprite;
    Float3 *position = reinterpret_cast<Float3 *>(
        bullet->position.operator float *());
    if (!g_GameManager.IsWithinPlayfield(
            position->x, position->y, sprite->widthPx, sprite->heightPx))
    {
        if (bullet->transformSound >= 0)
            g_SoundPlayer.PlaySoundByIdx(bullet->transformSound, 0);
        if (bullet->position.x < -144.0f || bullet->position.x >= 144.0f)
        {
            bullet->angle = -bullet->angle - kPi;
            bullet->angle = AddNormalizeAngle(bullet->angle, 0.0f);
        }
        if (bullet->position.y < 0.0f ||
            (bullet->position.y >= 448.0f &&
             (bullet->activeTransformFlags & BULLET_TRANSFORM_BOUNCE_ALL_EDGES) != 0))
            bullet->angle = -bullet->angle;
        bullet->speed = bullet->exStates[4].bounceSpeed;
        magnitude = bullet->speed;
        SetPolar2D(reinterpret_cast<Float2 *>(&(bullet->velocity)),
            bullet->angle, magnitude * g_Supervisor.framerateMultiplier);
        bullet->exStates[4].bouncesCompleted = static_cast<int>(
            static_cast<unsigned int>(
                bullet->exStates[4].bouncesCompleted) + 1u);
        if (bullet->exStates[4].bouncesCompleted >= bullet->exStates[4].bounceLimit)
            bullet->activeTransformFlags &=
                ~(BULLET_TRANSFORM_BOUNCE_ALL_EDGES | BULLET_TRANSFORM_BOUNCE_EXCEPT_BOTTOM);
    }
}

static void UpdateBulletHorizontalWrap(Bullet *bullet)
{
    if (bullet->position.x < 0.0)
        bullet->position.x += 384.0f;
    else if (bullet->position.x > 384.0)
        bullet->position.x -= 384.0f;
    if (bullet->exStates[6].timer <= 0)
        bullet->activeTransformFlags ^= BULLET_TRANSFORM_WRAP_X;
    else
        bullet->exStates[6].timer--;
}

static void UpdateBulletVerticalWrap(Bullet *bullet)
{
    if (bullet->position.y < 0.0)
        bullet->position.y += 448.0f;
    else if (bullet->position.y > 448.0)
        bullet->position.y -= 448.0f;
    if (bullet->exStates[6].timer <= 0)
        bullet->activeTransformFlags ^= BULLET_TRANSFORM_WRAP_Y;
    else
        bullet->exStates[6].timer--;
}

Bullet *EtamaController::SpawnSingleBullet(
    BulletSpawnDescriptor *descriptor, int index1, int index2,
    float angleToPlayer, int poolIndex)
{
    Bullet *bullet;
    int i;
    if (poolIndex == 0)
    {
        bullet = this->primaryPoolStart;
        for (i = 0; i < EtamaNativePoolLimits::PrimaryUsableCount; ++i)
        {
            if (bullet->state == BULLET_STATE_UNUSED)
                break;
            ++bullet;
            if (bullet->state == BULLET_STATE_SENTINEL)
                bullet = &this->primaryBullets[0];
        }
        if (i >= EtamaNativePoolLimits::PrimaryUsableCount)
            return bullet;
    }
    else
    {
        bullet = this->secondaryPoolStart;
        for (i = 0; i < EtamaNativePoolLimits::SecondaryUsableCount; ++i)
        {
            if (bullet->state == BULLET_STATE_UNUSED)
                break;
            ++bullet;
            if (bullet->state == BULLET_STATE_SENTINEL)
                bullet = &this->secondaryBullets[0];
        }
        if (i >= EtamaNativePoolLimits::SecondaryUsableCount)
            return bullet;
    }

    float angle = 0.0f;
    float speed;
    if (descriptor->count2 > 1)
        speed = descriptor->speed1 -
                (descriptor->speed1 - descriptor->speed2) * (float)index2 /
                    (float)descriptor->count2;
    else
        speed = descriptor->speed1;

    switch (descriptor->aimMode)
    {
    case BULLET_AIM_FAN_AIMED:
    case BULLET_AIM_FAN:
        if ((descriptor->count1 & 1) != 0)
            angle += (float)(static_cast<int>(static_cast<unsigned int>(index1) + 1u) / 2) * descriptor->angleStep;
        else
            angle += (float)(index1 / 2) * descriptor->angleStep + descriptor->angleStep * 0.5f;
        if ((index1 & 1) != 0)
            angle *= -1.0f;
        if (descriptor->aimMode == BULLET_AIM_FAN_AIMED)
            angle += angleToPlayer;
        angle += descriptor->angle;
        break;
    case BULLET_AIM_CIRCLE_AIMED:
        angle += angleToPlayer;
    case BULLET_AIM_CIRCLE:
        angle += (float)index1 * kTwoPi / (float)descriptor->count1;
        angle += (float)index2 * descriptor->angleStep + descriptor->angle;
        break;
    case BULLET_AIM_OFFSET_CIRCLE_AIMED:
        angle += angleToPlayer;
    case BULLET_AIM_OFFSET_CIRCLE:
        angle += kPi / (float)descriptor->count1;
        angle += (float)index1 * kTwoPi / (float)descriptor->count1;
        angle += descriptor->angle;
        break;
    case BULLET_AIM_RANDOM_ANGLE:
        angle = g_ReplayRng.GetRandomF32InRange(descriptor->angle - descriptor->angleStep) +
                descriptor->angleStep;
        break;
    case BULLET_AIM_RANDOM_SPEED:
        speed = g_ReplayRng.GetRandomF32InRange(descriptor->speed1 - descriptor->speed2) +
                descriptor->speed2;
        angle += (float)index1 * kTwoPi / (float)descriptor->count1;
        angle += (float)index2 * descriptor->angleStep + descriptor->angle;
        break;
    case BULLET_AIM_RANDOM:
        angle = g_ReplayRng.GetRandomF32InRange(descriptor->angle - descriptor->angleStep) +
                descriptor->angleStep;
        speed = g_ReplayRng.GetRandomF32InRange(descriptor->speed1 - descriptor->speed2) +
                descriptor->speed2;
        break;
    }

    bullet->controller = this;
    bullet->state = BULLET_STATE_FIRED;
    bullet->spawnMarker = 1;
    bullet->isGrazed = 0;
    bullet->stateTimer = 0;
    bullet->collisionDisabled = 0;
    bullet->activeTimer = 0;
    bullet->unknown10BE = 0;
    bullet->speed = speed;
    bullet->angle = AddNormalizeAngle(angle, 0.0f);
    bullet->extraAttribute = descriptor->extraAttribute;
    bullet->position = descriptor->position;
    // Keep the retail Float3::operator float*() conversion; the returned
    // address belongs to this same real bullet position subobject.
    float *bulletPosition = bullet->position;
    reinterpret_cast<Float3 *>(bulletPosition)->z = 0.1f;
    SetPolar2D(reinterpret_cast<Float2 *>(&(bullet->velocity)),
        angle, speed * g_Supervisor.framerateMultiplier);
    bullet->activeTransformFlags = descriptor->transformFlags;
    bullet->color = descriptor->color;
    bullet->zoneTransitionCooldownFrames = 0;
    bullet->cancelledDuringSpawn = 0;

    CopyBulletAnmVmCore(&descriptor->templateSprites->bulletVm, &bullet->sprites.bulletVm);
    CopyBulletAnmVmCore(&descriptor->templateSprites->despawnVm, &bullet->sprites.despawnVm);
    bullet->bulletType = descriptor->bulletType;
    bullet->color = descriptor->color;
    bullet->sprites.unknownD44 = descriptor->templateSprites->unknownD44;
    bullet->sprites.collisionSize = descriptor->templateSprites->collisionSize;
    bullet->sprites.unknownD40 = descriptor->templateSprites->unknownD40;
    bullet->sprites.spriteHeightPx = descriptor->templateSprites->spriteHeightPx;
    bullet->sprites.drawBucketIndex = descriptor->templateSprites->drawBucketIndex;
    bullet->transformSound = descriptor->transformSound;
    bullet->offscreenCullDelayFrames = 0;

    if (bullet->sprites.bulletVm.activeSpriteIndex !=
        static_cast<int>(
            static_cast<unsigned int>(descriptor->templateSprites->bulletVm.activeSpriteIndex) +
            static_cast<unsigned int>(descriptor->color)))
        this->bulletAnm->SetSprite(
            &bullet->sprites.bulletVm,
            static_cast<int>(
            static_cast<unsigned int>(descriptor->templateSprites->bulletVm.activeSpriteIndex) +
            static_cast<unsigned int>(descriptor->color)));

    int despawnBaseSprite =
        descriptor->templateSprites->despawnVm.activeSpriteIndex;
    if (bullet->sprites.despawnVm.activeSpriteIndex !=
        static_cast<int>(
            static_cast<unsigned int>(descriptor->templateSprites->despawnVm.activeSpriteIndex) +
            static_cast<unsigned int>(descriptor->color)))
    {
        if (bullet->sprites.bulletVm.loadedSprite->heightPx <= 16.0f)
        {
            this->bulletAnm->SetSprite(
                &bullet->sprites.despawnVm,
                static_cast<int>(static_cast<unsigned int>(despawnBaseSprite) +
                    static_cast<unsigned int>(g_BulletSpriteOffsetSmall[descriptor->color])));
        }
        else if (bullet->sprites.bulletVm.loadedSprite->heightPx <= 32.0f)
        {
            this->bulletAnm->SetSprite(
                &bullet->sprites.despawnVm,
                static_cast<int>(static_cast<unsigned int>(despawnBaseSprite) +
                    static_cast<unsigned int>(g_BulletSpriteOffsetMedium[descriptor->color])));
        }
        else
        {
            this->bulletAnm->SetSprite(
                &bullet->sprites.despawnVm,
                static_cast<int>(static_cast<unsigned int>(despawnBaseSprite) +
            static_cast<unsigned int>(descriptor->color)));
        }
    }

    if ((static_cast<unsigned char>(descriptor->transformFlags) &
         BULLET_TRANSFORM_SPAWN_FAST) != 0)
    {
        CopyBulletAnmVmCore(
            &descriptor->templateSprites->spawnFastVm, &bullet->sprites.spawnFastVm);
        this->SelectBulletSprite(
            &bullet->sprites.spawnFastVm, &descriptor->templateSprites->spawnFastVm,
            &bullet->sprites.bulletVm, descriptor->color);
        bullet->state = BULLET_STATE_SPAWNING_FAST;
        bullet->position -= bullet->velocity * 4.0f;
    }
    else if ((descriptor->transformFlags & BULLET_TRANSFORM_SPAWN_NORMAL) != 0)
    {
        CopyBulletAnmVmCore(
            &descriptor->templateSprites->spawnNormalVm, &bullet->sprites.spawnNormalVm);
        this->SelectBulletSprite(
            &bullet->sprites.spawnNormalVm, &descriptor->templateSprites->spawnNormalVm,
            &bullet->sprites.bulletVm, descriptor->color);
        bullet->state = BULLET_STATE_SPAWNING_NORMAL;
        bullet->position -= bullet->velocity * 4.0f;
    }
    else if ((descriptor->transformFlags & BULLET_TRANSFORM_SPAWN_SLOW) != 0)
    {
        CopyBulletAnmVmCore(
            &descriptor->templateSprites->spawnSlowVm, &bullet->sprites.spawnSlowVm);
        this->SelectBulletSprite(
            &bullet->sprites.spawnSlowVm, &descriptor->templateSprites->spawnSlowVm,
            &bullet->sprites.bulletVm, descriptor->color);
        bullet->state = BULLET_STATE_SPAWNING_SLOW;
        bullet->position -= bullet->velocity * 4.0f;
    }

    memcpy(bullet->transforms, descriptor->transforms, sizeof(descriptor->transforms));
    bullet->transformFlags = descriptor->transformFlags;
    bullet->activeTransformFlags = 0;
    bullet->transformIndex = descriptor->transformStartIndex;
    bullet->AdvanceTransformProgram();

    if (this->spawnSuppressionFrames != 0 &&
        (bullet->transformFlags & BULLET_TRANSFORM_CANCEL_IMMUNE) == 0)
        bullet->state = BULLET_STATE_DESPAWNING;
    return bullet;
}

// Script-owned signed bullet type indexes real 0xD48-byte template records.
// Preserve the original live descriptor/VM and generation call order.
Bullet *EtamaController::SpawnBulletPatternPrimary(BulletSpawnDescriptor *descriptor)
{
    int index1;
    float angleToPlayer;
    int index2;
    Bullet *result;
    descriptor->templateSprites = &this->bulletTypeSprites[descriptor->bulletType];
    angleToPlayer = reinterpret_cast<PlayerAngleView *>(this->sideState->playerLifecycle)->AngleToPoint(reinterpret_cast<PlayerAngleFloat3View *>(&descriptor->position));
    for (index2 = 0; index2 < descriptor->count2; ++index2)
    {
        for (index1 = 0; index1 < descriptor->count1; ++index1)
        {
            result = this->SpawnSingleBullet(descriptor, index1, index2, angleToPlayer, 0);
            if (result == &this->primaryBullets[EtamaNativePoolLimits::PrimaryUsableCount])
                goto done;
        }
    }
done:
    if ((descriptor->transformFlags & BULLET_TRANSFORM_PLAY_SPAWN_SOUND) != 0)
        g_SoundPlayer.PlaySoundPositionedByIdx(descriptor->spawnSound, descriptor->position.x);
    return result;
}

Bullet *EtamaController::SpawnBulletPatternSecondary(BulletSpawnDescriptor *descriptor)
{
    int index1;
    float angleToPlayer;
    int index2;
    Bullet *result;
    descriptor->templateSprites = &this->bulletTypeSprites[descriptor->bulletType];
    angleToPlayer = reinterpret_cast<PlayerAngleView *>(this->sideState->playerLifecycle)->AngleToPoint(reinterpret_cast<PlayerAngleFloat3View *>(&descriptor->position));
    for (index2 = 0; index2 < descriptor->count2; ++index2)
    {
        for (index1 = 0; index1 < descriptor->count1; ++index1)
        {
            result = this->SpawnSingleBullet(descriptor, index1, index2, angleToPlayer, 1);
            if (result == &this->secondaryBullets[EtamaNativePoolLimits::SecondaryUsableCount])
                goto done;
        }
    }
done:
    if ((descriptor->transformFlags & BULLET_TRANSFORM_PLAY_SPAWN_SOUND) != 0)
        g_SoundPlayer.PlaySoundPositionedByIdx(descriptor->spawnSound, descriptor->position.x);
    return result;
}

// Bullet transform repeat/bounce counters, the cull-delay word and the
// long-lived controller frame/suppression counters are native signed DWORDs.
// Their source arithmetic must wrap like the retail i386 INC/DEC instructions,
// without changing any comparison, transition or callback order.
// The live sprite bucket byte selects the original DWORD pointer array.
// Native address arithmetic retains the retail unsigned-32 wrap semantics.
int EtamaController::OnUpdate(EtamaController *controller)
{
    float currentWidth;

    Bullet *bullet = &controller->primaryBullets[0];
    if ((g_GameManager.flags & 0x1800) != 0)
        return 1;

    g_Supervisor.SelectSide(controller->sideIndex);
    controller->activeTotalCount = 0;
    controller->activePrimaryCount = 0;
    controller->activeSecondaryCount = 0;
    controller->ClearDrawBuckets();

    for (int i = 0; i < EtamaNativePoolLimits::LinearScanCount; ++bullet, ++i)
    {
        if (bullet->state == BULLET_STATE_UNUSED || bullet->state == BULLET_STATE_SENTINEL)
            continue;

        if ((controller->sideState->flags & 1) != 0)
        {
            bullet->nextInDrawBucket =
                controller->drawBuckets[bullet->sprites.drawBucketIndex];
            controller->drawBuckets[bullet->sprites.drawBucketIndex] = bullet;
            continue;
        }

        // The native controller owns three active pool counters. Increment
        // their actual members before the original status transitions.
        ++controller->activeTotalCount;
        if (i < EtamaNativePoolLimits::PrimaryUsableCount)
            ++controller->activePrimaryCount;
        else
            ++controller->activeSecondaryCount;

        switch (bullet->state)
            {
        activateBullet:
                bullet->state = BULLET_STATE_FIRED;
                bullet->stateTimer = 0;
                break;
            case BULLET_STATE_SPAWNING_FAST:
                bullet->activeTimer--;
                bullet->position += bullet->velocity / 2.0f;
                if (g_AnmManager->ExecuteScript(&bullet->sprites.spawnFastVm) == 0)
                    goto updateTimers;
                if (bullet->cancelledDuringSpawn != 0)
                    bullet->state = BULLET_STATE_DESPAWNING;
                goto activateBullet;
            case BULLET_STATE_SPAWNING_NORMAL:
                bullet->activeTimer--;
                bullet->position += bullet->velocity / 2.5f;
                if (g_AnmManager->ExecuteScript(&bullet->sprites.spawnNormalVm) == 0)
                    goto updateTimers;
                if (bullet->cancelledDuringSpawn != 0)
                    bullet->state = BULLET_STATE_DESPAWNING;
                goto activateBullet;
            case BULLET_STATE_SPAWNING_SLOW:
                bullet->activeTimer--;
                bullet->position += bullet->velocity / 3.0f;
                if (g_AnmManager->ExecuteScript(&bullet->sprites.spawnSlowVm) == 0)
                    goto updateTimers;
                if (bullet->cancelledDuringSpawn != 0)
                    bullet->state = BULLET_STATE_DESPAWNING;
                goto activateBullet;
            case BULLET_STATE_FIRED:
                break;
            case BULLET_STATE_DESPAWNING:
                bullet->position += bullet->velocity / 2.0f;
                if (g_AnmManager->ExecuteScript(&bullet->sprites.despawnVm) != 0)
                {
                    bullet->Deactivate();
                    continue;
                }
                goto updateTimers;
            default:
                goto updateTimers;
            }

            bullet->AdvanceTransformProgram();
            if (bullet->activeTransformFlags != 0)
            {
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_DECELERATE) != 0)
                    UpdateBulletDeceleration(bullet);
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_ACCELERATE_VECTOR) != 0)
                    UpdateBulletVectorAcceleration(bullet);
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_ACCELERATE_POLAR) != 0)
                    UpdateBulletPolarAcceleration(bullet);
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_CHANGE_DIRECTION_RELATIVE) != 0)
                    UpdateBulletRelativeDirectionChange(bullet);
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_CHANGE_DIRECTION_ABSOLUTE) != 0)
                    UpdateBulletAbsoluteDirectionChange(bullet);
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_CHANGE_DIRECTION_AIMED) != 0)
                    UpdateBulletAimedDirectionChange(bullet);
                if ((bullet->activeTransformFlags &
                     (BULLET_TRANSFORM_BOUNCE_ALL_EDGES | BULLET_TRANSFORM_BOUNCE_EXCEPT_BOTTOM)) != 0)
                    UpdateBulletBoundaryBounce(bullet);
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_WRAP_X) != 0)
                    UpdateBulletHorizontalWrap(bullet);
                if ((bullet->activeTransformFlags & BULLET_TRANSFORM_WRAP_Y) != 0)
                    UpdateBulletVerticalWrap(bullet);
                unsigned int activeTransformFlags = bullet->activeTransformFlags;
                if ((activeTransformFlags & BULLET_TRANSFORM_WAIT) != 0)
                {
                    if (bullet->exStates[5].timer <= 0)
                        bullet->activeTransformFlags =
                            activeTransformFlags ^ BULLET_TRANSFORM_WAIT;
                    else
                        bullet->exStates[5].timer--;
                }
            }

            if (bullet->offscreenCullDelayFrames != 0)
                bullet->offscreenCullDelayFrames = static_cast<int>(
                    static_cast<unsigned int>(
                        bullet->offscreenCullDelayFrames) - 1u);
            bullet->position += bullet->velocity;

            if (bullet->offscreenCullDelayFrames == 0)
            {
                AnmLoadedSprite *sprite = bullet->sprites.bulletVm.loadedSprite;
                Float3 *position = reinterpret_cast<Float3 *>(
        bullet->position.operator float *());
                if (!g_GameManager.IsWithinPlayfield(
                        position->x, position->y, sprite->widthPx, sprite->heightPx))
                {
                    if ((bullet->activeTransformFlags & 0xDC0) != 0)
                    {
                        ++bullet->offscreenFrames;
                        if (bullet->offscreenFrames >= 0x80)
                        {
                            bullet->Deactivate();
                            continue;
                        }
                    }
                    else if (bullet->offscreenFrames == 0)
                    {
                        bullet->Deactivate();
                        continue;
                    }
                    else
                    {
                        --bullet->offscreenFrames;
                    }
                }
                else
                {
                    bullet->offscreenFrames = 0;
                }
            }

            if (bullet->collisionDisabled == 0)
            {
                int collisionResult;
                if (bullet->isGrazed == 0)
                {
                    collisionResult = controller->sideState->playerLifecycle->CheckGrazeCollision(
                        reinterpret_cast<PlayerPosition *>(&bullet->position),
                        reinterpret_cast<PlayerPosition *>(&bullet->sprites.collisionSize), bullet);
                    if (collisionResult == 1)
                    {
                        bullet->isGrazed = 1;
                    }
                    else
                    {
                        if (collisionResult == 2 &&
                            (bullet->transformFlags & BULLET_TRANSFORM_CANCEL_IMMUNE) == 0)
                            bullet->state = BULLET_STATE_DESPAWNING;
                        goto executeBulletScript;
                    }
                }

                collisionResult = controller->sideState->playerLifecycle->CheckBulletCollision(
                    reinterpret_cast<PlayerPosition *>(&bullet->position),
                    reinterpret_cast<PlayerPosition *>(&bullet->sprites.collisionSize), bullet);
                if (collisionResult != 0 &&
                    (collisionResult != 2 ||
                     (bullet->transformFlags & BULLET_TRANSFORM_CANCEL_IMMUNE) == 0))
                {
                    bullet->state = BULLET_STATE_DESPAWNING;
                }
                else
                {
                    controller->sideState->playerLifecycle->collisionQuery.AppendBoxRecord(
                            reinterpret_cast<PlayerPosition *>(&bullet->position),
                            reinterpret_cast<PlayerPosition *>(
                                &bullet->sprites.collisionSize),
                            reinterpret_cast<int>(bullet));
                }
            }

executeBulletScript:
        if (bullet->sprites.bulletVm.currentInstruction != NULL)
            g_AnmManager->ExecuteScript(&bullet->sprites.bulletVm);

updateTimers:
        bullet->stateTimer++;
        bullet->activeTimer++;
        bullet->nextInDrawBucket =
            controller->drawBuckets[bullet->sprites.drawBucketIndex];
        controller->drawBuckets[bullet->sprites.drawBucketIndex] = bullet;
    }

    if ((controller->sideState->flags & 1) != 0)
        return 1;

    Laser *laser = &controller->lasers[0];
    for (int i = 0; i < EtamaNativePoolLimits::LaserRecordCount; ++i, ++laser)
    {
        if (laser->inUse == 0)
            continue;

        float laserCenter[3];
        float laserSize[3];

        laser->endOffset += g_Supervisor.framerateMultiplier * laser->speed;
        if (laser->endOffset - laser->startOffset > laser->startLength)
            laser->startOffset = laser->endOffset - laser->startLength;
        if (laser->startOffset < 0.0f)
            laser->startOffset = 0.0f;

        laserSize[1] = laser->width / 2.0f;
        laserSize[0] = laser->endOffset - laser->startOffset;
        laserCenter[0] =
            ((laser->endOffset - laser->startOffset) / 2.0f + laser->startOffset) +
            laser->position.x;
        laserCenter[1] = laser->position.y;
        AnmLoadedSprite *laserSprite = laser->bodyVm.loadedSprite;
        laser->bodyVm.scale.x = laser->width / laserSprite->widthPx;
        float currentLength = laser->endOffset - laser->startOffset;
        laser->bodyVm.scale.y = currentLength / laserSprite->heightPx;
        laser->bodyVm.SetZRotation(AddNormalizeAngle(kPi / 2.0f + laser->angle, 0.0f));

        switch (laser->state)
        {
        case 0:
            if ((laser->flags & 1) != 0)
            {
                int alpha = (int)((float)laser->timer * 255.0f / laser->startTime);
                if (alpha > 255)
                    alpha = 255;
                laser->bodyVm.color1 = (unsigned int)alpha << 24;
            }
            else
            {
                int startTime = laser->startTime;
                int rampWindow = startTime > 30 ? 30 : startTime;
                if (startTime - rampWindow <
                    static_cast<int>(laser->timer))
                    currentWidth =
                        (float)laser->timer * laser->width / startTime;
                else
                    currentWidth = 1.2f;
                laser->currentWidth = currentWidth;
                laser->bodyVm.scale.x = currentWidth / 16.0f;
                laserSize[0] = currentWidth / 2.0f;
            }
            if (laser->timer >= laser->hitboxStartTime)
                controller->sideState->playerLifecycle->collisionQuery.AppendLaserRecord(
                        reinterpret_cast<PlayerPosition *>(laserCenter),
                        reinterpret_cast<PlayerPosition *>(laserSize),
                        reinterpret_cast<PlayerPosition *>(&laser->position),
                        laser->angle,
                        0);
            if (laser->timer < laser->startTime)
                break;
            laser->timer = 0;
            ++laser->state;
            laser->currentWidth = laser->width;
        case 1:
            controller->sideState->playerLifecycle->collisionQuery.AppendLaserRecord(
                        reinterpret_cast<PlayerPosition *>(laserCenter),
                        reinterpret_cast<PlayerPosition *>(laserSize),
                        reinterpret_cast<PlayerPosition *>(&laser->position),
                        laser->angle,
                        0);
            if (laser->timer < laser->duration)
                break;
            laser->timer = 0;
            ++laser->state;
            if (laser->despawnDuration == 0)
            {
                laser->inUse = 0;
                continue;
            }
        case 2:
            if ((laser->flags & 1) != 0)
            {
                int alpha = (int)((float)laser->timer * 255.0f / laser->startTime);
                if (alpha > 255)
                    alpha = 255;
                laser->bodyVm.color1 = (unsigned int)alpha << 24;
            }
            else
            {
                int despawnDuration = laser->despawnDuration;
                if (despawnDuration > 0)
                {
                    currentWidth = laser->width -
                        (float)laser->timer * laser->width / despawnDuration;
                    laser->bodyVm.scale.x = currentWidth / 16.0f;
                    laserSize[0] = currentWidth / 2.0f;
                }
            }
            if (laser->timer < laser->hitboxEndDelay)
                controller->sideState->playerLifecycle->collisionQuery.AppendLaserRecord(
                        reinterpret_cast<PlayerPosition *>(laserCenter),
                        reinterpret_cast<PlayerPosition *>(laserSize),
                        reinterpret_cast<PlayerPosition *>(&laser->position),
                        laser->angle,
                        0);
            if (laser->timer < laser->despawnDuration)
                break;
            laser->inUse = 0;
            continue;
        }

        if (laser->startOffset >= 640.0f)
            laser->inUse = 0;
        laser->timer++;
        g_AnmManager->ExecuteScript(&laser->bodyVm);
    }

    if (controller->spawnSuppressionFrames != 0)
        controller->spawnSuppressionFrames = static_cast<int>(
            static_cast<unsigned int>(controller->spawnSuppressionFrames) - 1u);
    controller->timer++;
    ++controller->frameCounter;
    return 1;
}

void EtamaController::Release(EtamaController *controller)
{
    if (controller == NULL)
        return;
    g_Chain.Cut(controller->drawChain);
    g_Chain.Cut(controller->calcChain);
    delete controller;
}

EtamaController *EtamaController::Register(int sideIndex)
{
    // Two native chain-priority words use the same signed playable-side
    // receiver as the real game manager side record, modulo i386 DWORDs.
    EtamaController *controller = new EtamaController;
    controller = static_cast<EtamaController *>(g_ZunMemory.AddToRegistry(
        controller, sizeof(EtamaController), const_cast<char *>("EtamaCtrlInf")));
    controller->Initialize();
    controller->sideState = &g_GameManager.sides[sideIndex];
    controller->sideIndex = sideIndex;
    controller->opponentSideState = &g_GameManager.sides[static_cast<int>(1u - static_cast<unsigned int>(sideIndex))];

    controller->calcChain = g_Chain.CreateElem(
        reinterpret_cast<ChainCallback>(EtamaController::OnUpdate));
    controller->calcChain->arg = controller;
    controller->calcChain->addedCallback =
        reinterpret_cast<ChainLifetimeCallback>(EtamaController::AddedCallback);
    if (g_Chain.AddToCalcChain(controller->calcChain, static_cast<int>(static_cast<unsigned int>(sideIndex) + 12u)) != 0)
        return NULL;

    controller->drawChain = g_Chain.CreateElem(
        reinterpret_cast<ChainCallback>(EtamaController::OnDraw));
    controller->drawChain->arg = controller;
    g_Chain.AddToDrawChain(controller->drawChain, static_cast<int>(static_cast<unsigned int>(sideIndex) + 21u));
    return controller;
}

// --- Merged from src/BulletAdvanceTransformProgram.cpp ---

enum BulletAdvanceTransformKind
{
    ADVANCE_TRANSFORM_NONE = 0,
    ADVANCE_TRANSFORM_DECELERATE = 0x00000001,
    ADVANCE_TRANSFORM_ACCELERATE_VECTOR = 0x00000010,
    ADVANCE_TRANSFORM_ACCELERATE_POLAR = 0x00000020,
    ADVANCE_TRANSFORM_CHANGE_DIRECTION_RELATIVE = 0x00000040,
    ADVANCE_TRANSFORM_CHANGE_DIRECTION_AIMED = 0x00000080,
    ADVANCE_TRANSFORM_CHANGE_DIRECTION_ABSOLUTE = 0x00000100,
    ADVANCE_TRANSFORM_BOUNCE_ALL_EDGES = 0x00000400,
    ADVANCE_TRANSFORM_BOUNCE_EXCEPT_BOTTOM = 0x00000800,
    ADVANCE_TRANSFORM_SET_CULL_DELAY = 0x00002000,
    ADVANCE_TRANSFORM_SET_SPRITE = 0x00004000,
    ADVANCE_TRANSFORM_WAIT = 0x00020000,
    ADVANCE_TRANSFORM_DESPAWN = 0x00040000,
    ADVANCE_TRANSFORM_PLAY_SOUND = 0x00080000,
    ADVANCE_TRANSFORM_WRAP_X = 0x00400000,
    ADVANCE_TRANSFORM_WRAP_Y = 0x00800000,
    ADVANCE_TRANSFORM_SPAWN_CHILD_PATTERN = 0x01000000,
};

enum BulletAdvanceState
{
    ADVANCE_BULLET_STATE_DESPAWNING = 5,
};

// The global Supervisor owns the +0x5B8 frame multiplier.

// Child-spawn opcode 0x01000000 packs type/color bytes inside one real
// 32-bit transform payload word. Read those exact original Win32 byte
// lanes without imposing an independent u8[] lifetime on the DWORD.
// The spawn payload's type/color lanes are bytes of its real DWORD,
// accessed through the C++ unsigned-char aliasing type.

// The transform interpreter owns 18 genuine 0x18-byte instructions and
// selects the controller's native BulletTypeSprites records. Retain each
// original transform index and sprite sum, with no new bounds checks.
void Bullet::AdvanceTransformProgram()
{
    BulletTransformRecord *record;
    int index;

nextRecord:
    if (this->transformIndex >= 18)
        return;

    index = this->transformIndex;
    // The original transform index selects the physical record directly.
    record = &this->transforms[static_cast<unsigned int>(index)];
    if (record->kind == ADVANCE_TRANSFORM_NONE)
        return;

    if (record->allowWhileActive == 0 &&
        this->activeTransformFlags != 0)
    {
        return;
    }

    if ((this->transformFlags & record->kind) == 0)
    {
        this->transformIndex = static_cast<int>(
            static_cast<unsigned int>(index) + 1u);
        goto nextRecord;
    }

    switch (record->kind)
    {
    case ADVANCE_TRANSFORM_DECELERATE:
        this->activeTransformFlags |= ADVANCE_TRANSFORM_DECELERATE;
        this->exStates[0].timer = 0;
        this->exStates[0].vector.z = 0.0f;
        break;

    case ADVANCE_TRANSFORM_ACCELERATE_VECTOR:
        this->activeTransformFlags |= ADVANCE_TRANSFORM_ACCELERATE_VECTOR;
        this->exStates[1].accelerationMagnitude =
            record->payload.vectorAcceleration.magnitude;
        this->exStates[1].accelerationAngle =
            record->payload.vectorAcceleration.angle > -990.0f
                ? record->payload.vectorAcceleration.angle
                : this->angle;
        this->exStates[1].timer = 0;
        this->exStates[1].durationFrames =
            record->payload.vectorAcceleration.durationFrames;
        SetPolar2D(reinterpret_cast<Float2 *>(&(this->exStates[1].vector)),
            this->exStates[1].accelerationAngle,
            g_Supervisor.framerateMultiplier *
                this->exStates[1].accelerationMagnitude);

        if (this->transformIndex != 0 &&
            this->transformSound >= 0)
        {
            g_SoundPlayer.PlaySoundByIdx(this->transformSound, 0);
        }
        break;

    case ADVANCE_TRANSFORM_ACCELERATE_POLAR:
        this->activeTransformFlags |= ADVANCE_TRANSFORM_ACCELERATE_POLAR;
        this->exStates[2].speedDelta =
            record->payload.polarAcceleration.speedDelta;
        this->exStates[2].angleDelta =
            record->payload.polarAcceleration.angleDelta;
        this->exStates[2].timer = 0;
        this->exStates[2].durationFrames =
            record->payload.polarAcceleration.durationFrames;

        if (this->transformIndex != 0 &&
            this->transformSound >= 0)
        {
            g_SoundPlayer.PlaySoundByIdx(this->transformSound, 0);
        }
        break;

    case ADVANCE_TRANSFORM_CHANGE_DIRECTION_RELATIVE:
    case ADVANCE_TRANSFORM_CHANGE_DIRECTION_AIMED:
    case ADVANCE_TRANSFORM_CHANGE_DIRECTION_ABSOLUTE:
        this->activeTransformFlags |= record->kind;
        this->exStates[3].directionChangeAngle =
            record->payload.directionChange.angle;
        this->exStates[3].directionChangeSpeed =
            record->payload.directionChange.speed > -999.0f
                ? record->payload.directionChange.speed
                : this->speed;
        this->exStates[3].timer = 0;
        this->exStates[3].directionChangeIntervalFrames =
            record->payload.directionChange.intervalFrames;
        this->exStates[3].directionChangeRepeatCount =
            record->payload.directionChange.repeatCount;
        this->exStates[3].directionChangesCompleted = 0;
        break;

    case ADVANCE_TRANSFORM_BOUNCE_ALL_EDGES:
    case ADVANCE_TRANSFORM_BOUNCE_EXCEPT_BOTTOM:
        this->activeTransformFlags |= record->kind;
        if (record->payload.boundaryBounce.speed >= 0.0f)
            this->exStates[4].bounceSpeed =
                record->payload.boundaryBounce.speed;
        else
            this->exStates[4].bounceSpeed = this->speed;
        this->exStates[4].bounceLimit =
            record->payload.boundaryBounce.bounceLimit;
        this->exStates[4].bouncesCompleted = 0;
        break;

    case ADVANCE_TRANSFORM_SET_CULL_DELAY:
        this->offscreenCullDelayFrames =
            record->payload.raw.int0;
        ++this->transformIndex;
        goto nextRecord;

    case ADVANCE_TRANSFORM_SET_SPRITE:
        this->sprites =
            this->controller->bulletTypeSprites[static_cast<unsigned int>(record->payload.raw.int0)];
        this->controller->bulletAnm->SetSprite(
                &this->sprites.bulletVm,
                static_cast<int>(
                    static_cast<unsigned int>(this->sprites.bulletVm.activeSpriteIndex) +
                    static_cast<unsigned int>(record->payload.raw.int1)));
        ++this->transformIndex;
        goto nextRecord;

    case ADVANCE_TRANSFORM_WAIT:
        this->activeTransformFlags |= record->kind;
        this->exStates[5].timer = record->payload.raw.int0;
        break;

    case ADVANCE_TRANSFORM_DESPAWN:
        this->state = ADVANCE_BULLET_STATE_DESPAWNING;
        break;

    case ADVANCE_TRANSFORM_PLAY_SOUND:
        g_SoundPlayer.PlaySoundPositionedByIdx(
            record->payload.raw.int0, this->position.x);
        ++this->transformIndex;
        goto nextRecord;

    case ADVANCE_TRANSFORM_WRAP_X:
        this->activeTransformFlags |= record->kind;
        this->exStates[6].timer = record->payload.raw.int0;
        break;

    case ADVANCE_TRANSFORM_WRAP_Y:
        this->activeTransformFlags |= record->kind;
        this->exStates[6].timer = record->payload.raw.int0;
        break;

    case ADVANCE_TRANSFORM_SPAWN_CHILD_PATTERN:
        {
            BulletSpawnDescriptorCtorView storage;
            BulletSpawnDescriptor &pattern = storage.descriptor;
            pattern.position = this->position;
            unsigned int fadeParent =
                static_cast<unsigned int>(record->payload.raw.int0) &
                0x80000000u;
            pattern.aimMode = static_cast<unsigned short>(
                (static_cast<unsigned int>(record->payload.raw.int0) &
                 0x7F000000u) >> 24);
            pattern.bulletType = static_cast<short>(
                reinterpret_cast<const unsigned char *>(&record->payload.raw.int0)[2]);
            pattern.color = static_cast<short>(
                reinterpret_cast<const unsigned char *>(&record->payload.raw.int0)[1]);
            pattern.transformStartIndex =
                static_cast<unsigned int>(record->payload.raw.int0) & 0xFF;
            pattern.count1 =
                static_cast<short>(record->payload.raw.int1);
            pattern.speed1 = record->payload.raw.float0;
            pattern.speed2 = record->payload.raw.float1;

            ++record;
            ++index;
            this->transformIndex = index;
            pattern.count2 =
                static_cast<short>(record->payload.raw.int0);
            pattern.transformFlags =
                record->payload.raw.int1;
            pattern.angle = record->payload.raw.float0;
            pattern.angleStep = record->payload.raw.float1;

            memcpy(
                pattern.transforms,
                this->transforms,
                sizeof(pattern.transforms));

            this->controller->SpawnBulletPatternPrimary(&pattern);
            ++this->transformIndex;

            if (fadeParent != 0)
            {
                this->state = ADVANCE_BULLET_STATE_DESPAWNING;
                break;
            }

            goto nextRecord;
        }

    default:
        break;
    }

    ++this->transformIndex;
}

// --- Merged from src/BulletEtamaLifecycle.cpp ---

int PreloadEtamaStartup()
{
    return g_AnmManager->PreloadAnm(ANM_FILE_SLOT_ETAMA, "etama.anm") == 0;
}

void ReleaseEtamaAnm()
{
    g_AnmManager->ReleaseAnm(ANM_FILE_SLOT_ETAMA);
}

// --- Merged from src/BulletLaserSpawn.cpp ---

extern int g_BulletSpriteOffsetSmall[];

// The original sprite offset table contains 32-bit native words selected
// by the descriptor color. Retail has no C++ array-bounds condition.
static __forceinline int NativeLaserColorOffset(int color)
{
    return g_BulletSpriteOffsetSmall[color];
}

Laser *EtamaController::SpawnLaserPattern(BulletSpawnDescriptor *descriptor)
{
    Laser *laser = &this->lasers[0];

    if (this->spawnSuppressionFrames == 0 ||
        (descriptor->transformFlags & 4u) != 0)
    {
        int index = 0;
        do
        {
            if (laser->inUse == 0)
                goto found_laser;
            // Scan the original 48-element native Laser allocation.
            ++index;
            ++laser;
        }
        while (index < 48);
        return laser;

    found_laser:
        this->bulletAnm->
            SetAndExecuteScriptIdx(
                &laser->bodyVm, static_cast<int>(
                    static_cast<unsigned int>(descriptor->bulletType) + 10u));
        this->bulletAnm->SetSprite(
            &laser->bodyVm,
            static_cast<int>(
                    static_cast<unsigned int>(laser->bodyVm.activeSpriteIndex) +
                    static_cast<unsigned int>(descriptor->color)));
        this->bulletAnm->
            InitializeAndSetSprite(
                &laser->startCapVm,
                static_cast<int>(
                    static_cast<unsigned int>(NativeLaserColorOffset(descriptor->color)) +
                    146u));

        laser->startCapVm.flagsWord =
            (laser->startCapVm.flagsWord & ~0x20u) | 0x10u;

        laser->position = descriptor->position;
        laser->color = descriptor->color;
        laser->inUse = 1;
        laser->angle = descriptor->angle;

        if (descriptor->aimMode == 0)
        {
            laser->angle +=
                reinterpret_cast<PlayerAngleView *>(this->sideState->playerLifecycle)->AngleToPoint(
                    reinterpret_cast<PlayerAngleFloat3View *>(&descriptor->position));
        }

        laser->flags =
            static_cast<unsigned short>(descriptor->transformFlags);
        laser->timer = 0;

        laser->startOffset = descriptor->laserStartOffset;
        laser->endOffset = descriptor->laserEndOffset;
        laser->startLength = descriptor->laserStartLength;
        laser->width = descriptor->laserWidth;
        laser->speed = descriptor->speed1;
        laser->startTime = descriptor->laserStartTime;
        laser->duration = descriptor->laserDuration;
        laser->despawnDuration = descriptor->laserDespawnDuration;
        laser->hitboxStartTime = descriptor->laserHitboxStartTime;
        laser->hitboxEndDelay = descriptor->laserHitboxEndDelay;

        laser->hideCapDuringStartup = 0;
        laser->state = laser->startTime == 0;
    }

    return laser;
}

// --- Merged from src/BulletSpawnDescriptorCtor.cpp ---

BulletSpawnDescriptorCtorView::BulletSpawnDescriptorCtorView()
{
    memset(this, 0, sizeof(*this));
    descriptor.transformSound = -1;
}

// --- Merged from src/BulletTransformBuilders.cpp ---

enum BulletTransformBuilderKind
{
    TRANSFORM_ACCELERATE_VECTOR = 0x10,
    TRANSFORM_ACCELERATE_POLAR = 0x20,
    TRANSFORM_SET_SPRITE = 0x4000,
    TRANSFORM_WAIT = 0x20000,
};

void Bullet::InstallVectorAccelerationTransform(
    int index, int allowWhileActive, int durationFrames,
    float magnitude, float angle)
{
    BulletTransformRecord *record =
        this->InstallTransformRecord(index, allowWhileActive, TRANSFORM_ACCELERATE_VECTOR);
    record->payload.vectorAcceleration.durationFrames = durationFrames;
    record->payload.vectorAcceleration.magnitude = magnitude;
    record->payload.vectorAcceleration.angle = angle;
}

void Bullet::InstallWaitTransform(
    int index, int allowWhileActive, int durationFrames)
{
    BulletTransformRecord *record =
        this->InstallTransformRecord(index, allowWhileActive, TRANSFORM_WAIT);
    record->payload.raw.int0 = durationFrames;
}

void Bullet::InstallSpriteTransform(
    int index, int allowWhileActive, int spriteIndex, int color)
{
    BulletTransformRecord *record =
        this->InstallTransformRecord(index, allowWhileActive, TRANSFORM_SET_SPRITE);
    record->payload.raw.int0 = spriteIndex;
    record->payload.raw.int1 = color;
}

void BulletSpawnDescriptor::InstallPolarAccelerationTransform(
    int index, int allowWhileActive, int durationFrames,
    float angleDelta, float speedDelta)
{
    BulletTransformRecord *record =
        this->InstallTransformRecord(index, allowWhileActive, TRANSFORM_ACCELERATE_POLAR);
    record->payload.polarAcceleration.durationFrames = durationFrames;
    record->payload.polarAcceleration.speedDelta = speedDelta;
    record->payload.polarAcceleration.angleDelta = angleDelta;
}

void BulletSpawnDescriptor::InstallVectorAccelerationTransform(
    int index, int allowWhileActive, int durationFrames,
    float magnitude, float angle)
{
    BulletTransformRecord *record =
        this->InstallTransformRecord(index, allowWhileActive, TRANSFORM_ACCELERATE_VECTOR);
    record->payload.vectorAcceleration.durationFrames = durationFrames;
    record->payload.vectorAcceleration.magnitude = magnitude;
    record->payload.vectorAcceleration.angle = angle;
}

void BulletSpawnDescriptor::InstallWaitTransform(
    int index, int allowWhileActive, int durationFrames)
{
    BulletTransformRecord *record =
        this->InstallTransformRecord(index, allowWhileActive, TRANSFORM_WAIT);
    record->payload.raw.int0 = durationFrames;
}

// --- Merged from src/BulletTransformCore.cpp ---

// Original i386 treats the signed transform index as a native DWORD
// 0x18-byte record stride; there is no hidden C++ bounds check.
BulletTransformRecord *Bullet::InstallTransformRecord(
    int index, int allowWhileActive, unsigned int kind)
{
    BulletTransformRecord *record = reinterpret_cast<BulletTransformRecord *>(
        reinterpret_cast<unsigned int>(&this->transforms[0]) +
        static_cast<unsigned int>(index) * sizeof(this->transforms[0]));
    record->kind = kind;
    record->allowWhileActive = allowWhileActive;
    this->transformFlags |= kind;
    this->transformIndex = 0;
    return record;
}

BulletTransformRecord *BulletSpawnDescriptor::InstallTransformRecord(
    int index, int allowWhileActive, unsigned int kind)
{
    BulletTransformRecord *record = reinterpret_cast<BulletTransformRecord *>(
        reinterpret_cast<unsigned int>(&this->transforms[0]) +
        static_cast<unsigned int>(index) * sizeof(this->transforms[0]));
    record->kind = kind;
    record->allowWhileActive = allowWhileActive;
    this->transformFlags |= kind;
    return record;
}

// --- Merged from src/BulletTransformRuntimeReset.cpp ---

struct BulletTransformResetView
{
    unsigned char unknown000[0xDB4];
    unsigned int activeTransformFlagsDB4;
    unsigned int transformFlagsDB8;
    unsigned char unknownDBC[0x18];
    int transformIndexDD4;
    BulletTransformRecord transformsDD8[18];

    void ResetTransformRuntime();
};

typedef char BulletTransformResetActiveAtDB4[
    (offsetof(BulletTransformResetView, activeTransformFlagsDB4) == 0xDB4) ? 1 : -1];
typedef char BulletTransformResetFlagsAtDB8[
    (offsetof(BulletTransformResetView, transformFlagsDB8) == 0xDB8) ? 1 : -1];
typedef char BulletTransformResetIndexAtDD4[
    (offsetof(BulletTransformResetView, transformIndexDD4) == 0xDD4) ? 1 : -1];
typedef char BulletTransformResetRecordsAtDD8[
    (offsetof(BulletTransformResetView, transformsDD8) == 0xDD8) ? 1 : -1];

void BulletTransformResetView::ResetTransformRuntime()
{
    transformIndexDD4 = 0;
    transformFlagsDB8 = 0;
    activeTransformFlagsDB4 = 0;
    for (int i = 0; i < 18; ++i)
        transformsDD8[i].kind = 0;
}
