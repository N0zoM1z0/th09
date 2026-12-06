#include "PlayerLifecycleView.hpp"
#include "PlayerCollisionQueryCapacity.hpp"
#include <stddef.h>
#include "SoundPlayer.hpp"
#include "Supervisor.hpp"
#include "AsciiGameManagerView.hpp"
#include "BulletManager.hpp"
#include "EffectManager.hpp"
#include "RngRuntimeLeaves.hpp"
#include "ZunTimer.hpp"
#include "PlayerCollisionRegionCreate.hpp"
#include "GameplaySetupNativeSides.hpp"

// --- Merged from src/PlayerCollisionAppend.cpp ---

void PlayerCollisionQueryState::AppendLaserRecord(
    const PlayerPosition *position,
    const PlayerPosition *size,
    const PlayerPosition *origin,
    float angle,
    int unknown)
{
    if (this->count >= PlayerCollisionQueryCapacity::RecordCount)
        return;

    // The original 0x30-byte collision records are addressed with a live
    // signed DWORD count and native modulo-32 byte strides, not by C++
    // out-of-bounds array subscripting. Preserve each distinct live read.

    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).position00 = *position;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).origin = *origin;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).halfSize = *size;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).halfSize.x *= 0.5f;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).halfSize.y *= 0.5f;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).radius = 0.0f;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).angle = angle;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&this->records[0]) +
        static_cast<unsigned int>(this->count) * sizeof(records[0]))).unknown2C = unknown;
    // Final native INC DWORD preserves modulo-32 counter state.
    this->count = static_cast<int>(static_cast<unsigned int>(this->count) + 1u);
}

// --- Merged from src/PlayerCollisionAppendCircle.cpp ---

void PlayerCollisionQueryState::AppendCircleRecord(
    const PlayerPosition *position,
    float radius,
    int unknown)
{
    if (count >= PlayerCollisionQueryCapacity::RecordCount)
        return;

    // The original 0x30-byte collision records are addressed with a live
    // signed DWORD count and native modulo-32 byte strides, not by C++
    // out-of-bounds array subscripting. Preserve each distinct live read.

    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).position00 = *position;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).radius = radius;
    (*reinterpret_cast<PlayerCollisionQueryRecord *>(
        reinterpret_cast<unsigned int>(&records[0]) +
        static_cast<unsigned int>(count) * sizeof(records[0]))).unknown2C = unknown;
    // Final native INC DWORD preserves modulo-32 counter state.
    count = static_cast<int>(static_cast<unsigned int>(count) + 1u);
}

// --- Merged from src/PlayerCollisionHelpers.cpp ---

void __fastcall RotatePlayerCollisionVector(
    PlayerPosition *outVector,
    PlayerPosition *point,
    float angle);


// The cancellation reward is a real Effect. Its +0xA0..+0xAB payload
// overlays other effect variants but is never a separate padded object.
typedef char PlayerCancelNativeEffectPayload[
    (offsetof(Effect, cancel) == 0xA0 &&
     offsetof(EffectCancelPayloadA0, bulletSpeed) == 0x00 &&
     offsetof(EffectCancelPayloadA0, bulletType) == 0x04 &&
     offsetof(EffectCancelPayloadA0, color) == 0x06 &&
     offsetof(EffectCancelPayloadA0, side) == 0x08 &&
     offsetof(EffectCancelPayloadA0, extraAttribute) == 0x0A) ? 1 : -1];

typedef char PlayerCancelGameManagerCoordinateAt358[
    (offsetof(GameManager, playfieldWidth) == 0x358) ? 1 : -1];

typedef char PlayerCollisionActiveRegionCursorCountIs514[
    (sizeof(((Player *)0)->activeB100) /
         sizeof(((Player *)0)->activeB100[0]) == 514) ? 1 : -1];

extern RngRuntimeView g_ReplayRng;

// The native collision scan accepts kinds 1, 2 and 3. Kind 1 reports a
// direct hit, while kinds 2 and 3 take the bullet-cancellation path when the
// bullet's sprite discriminator is zero. Original names are unknown.
enum PlayerCollisionRegionKind
{
    PLAYER_REGION_DIRECT_HIT = 1,
    PLAYER_REGION_BULLET_CANCEL_2 = 2,
    PLAYER_REGION_BULLET_CANCEL_3 = 3
};


int Player::CheckBulletCollision(
    PlayerPosition *position,
    PlayerPosition *collisionSize,
    Bullet *bullet)
{
    // The cancellation reward reuses the two rotation vectors.
    union CollisionScratch
    {
        struct CollisionVectors
        {
            PlayerPosition boundsMax;
            PlayerPosition halfSize;
            PlayerPosition delta;
            PlayerPosition rotated;
        } collision;
        // Geometry's first two vectors share the native 24-byte prefix
        // with reward coordinates; these are the same stack storage.
        struct RewardVectors
        {
            PlayerPosition boundsMax;
            PlayerPosition halfSize;
            EffectFloat3 effectPosition;
            EffectFloat3 velocity;
        } reward;
    } scratch;
    typedef char NativeCollisionScratchLayout[
        (sizeof(CollisionScratch) == 48 &&
         offsetof(CollisionScratch, reward.effectPosition) == 24 &&
         offsetof(CollisionScratch, reward.velocity) == 36) ? 1 : -1];

    PlayerCollisionRegionCreateRegionView **slot = activeB100;
    PlayerCollisionRegionCreateRegionView *region;

    do
    {
        // Scan until an eligible region contains the position.
        for (;; ++slot)
        {
            region = *slot;
            if (region != NULL)
            {
                if (region->type38 != PLAYER_REGION_DIRECT_HIT &&
                    region->type38 != PLAYER_REGION_BULLET_CANCEL_2 &&
                    region->type38 != PLAYER_REGION_BULLET_CANCEL_3)
                    continue;
                if (region->collisionDelay40 > 0)
                    continue;
                if (region->radius08 != 0.0)
                {
                    float xDelta = position->x - region->centerX00;
                    float yDelta = position->y - region->centerY04;
                    if (!(xDelta * xDelta + yDelta * yDelta <
                          region->radius08 * region->radius08))
                        continue;
                }
                else if (region->angle20 != 0.0f)
                {
                    scratch.collision.delta.x = position->x - region->centerX00;
                    scratch.collision.delta.y = position->y - region->centerY04;
                    RotatePlayerCollisionVector(
                        &scratch.collision.rotated, &scratch.collision.delta,
                        -region->angle20);
                    float halfWidth = (*slot)->halfWidth10;
                    scratch.collision.halfSize.y = (*slot)->halfHeight14;
                    if (!(-halfWidth <= scratch.collision.rotated.x &&
                          scratch.collision.rotated.x <= halfWidth &&
                          -scratch.collision.halfSize.y <= scratch.collision.rotated.y &&
                          scratch.collision.rotated.y <= scratch.collision.halfSize.y))
                        continue;
                }
                else
                {
                    float minX =
                        region->centerX00 - region->halfWidth10;
                    scratch.collision.halfSize.y =
                        region->centerY04 - region->halfHeight14;
                    scratch.collision.boundsMax.x =
                        region->halfWidth10 + region->centerX00;
                    scratch.collision.boundsMax.y =
                        region->halfHeight14 + region->centerY04;
                    if (minX > position->x ||
                        scratch.collision.boundsMax.x < position->x ||
                        scratch.collision.halfSize.y > position->y ||
                        scratch.collision.boundsMax.y < position->y)
                        continue;
                }

                break;
            }
            return 0;
        }

        PlayerCollisionRegionCreateRegionView *hitRegion = *slot;
        const int hitType = hitRegion->type38;
        if (hitType == PLAYER_REGION_BULLET_CANCEL_2 ||
            hitType == PLAYER_REGION_BULLET_CANCEL_3)
        {
            if (bullet == NULL || bullet->bulletType != 0)
            {
                ++slot;
                continue;
            }

            scratch.reward.effectPosition.x =
                g_GameManager.TransformPopupX(position->x);
            scratch.reward.effectPosition.y =
                g_GameManager.TransformPopupY(position->y);
            scratch.reward.effectPosition.z = 0.0f;

            // Retail subtracts the signed side from a native i386 DWORD, wrapping
            // through zero without introducing signed C++ overflow.
            g_Supervisor.SelectSide(static_cast<int>(
                1u - static_cast<unsigned int>(this->sideIndex)));

            scratch.reward.velocity.x = g_ReplayRng.GetRandomF32SignedInRange(
                g_GameManager.playfieldWidth * 0.5f - 8.0f);
            scratch.reward.velocity.y = g_ReplayRng.GetRandomF32InRange(128.0f);
            scratch.reward.velocity.z = 0.0f;

            GameManagerSetupLayout &gameManager =
                reinterpret_cast<GameManagerSetupLayout &>(g_GameManager);
            Effect *effectBase =
                gameManager.sides[GameplaySetupNativeSides::SharedEffectIndex]
                    .effectManager->SpawnEffectWithVelocity(
                        static_cast<int>(static_cast<unsigned int>(this->sideIndex) + 1u),
                        &scratch.reward.effectPosition, &scratch.reward.velocity,
                        1, static_cast<unsigned int>(-1));
            g_Supervisor.SelectSide(this->sideIndex);

            effectBase->cancel.bulletType = bullet->bulletType;
            effectBase->cancel.color = bullet->color;
            effectBase->cancel.bulletSpeed = bullet->speed;
            effectBase->cancel.side =
                static_cast<short>(bullet->controller->sideIndex);
            effectBase->cancel.extraAttribute = bullet->extraAttribute;

            this->AddRespawnResource(0.2f);
            g_SoundPlayer.PlaySoundByIdx(
                SOUND_BULLET_ERASE, this->sideIndex != 0 ? 500 : -500);

            int rewardMode = (g_GameManager.difficulty >= 3) + 2;
            int rewardValue =
                this->ownerState.state38;
            if (rewardValue > 100)
                rewardValue = 1000;
            else
                // Retail uses a DWORD LEA/SHL, so multiplication wraps
                // before the signed reward value is forwarded.
                rewardValue = static_cast<int>(
                    static_cast<unsigned int>(rewardValue) * 10u);

            this->ownerState.ApplyReward(
                position,
                rewardMode, 2, 0, rewardValue);

            this->sideState->AddScore(50);
        }

        break;
    } while (true);

    // Both hit paths resolve the region from the live slot before counting it.
    PlayerCollisionRegionCreateRegionView *hitRegion = *slot;
    hitRegion->hitCount2C = static_cast<int>(
        static_cast<unsigned int>(hitRegion->hitCount2C) + 1u);
    return 2;
}

int Player::CheckGrazeCollision(
    PlayerPosition *position,
    PlayerPosition *collisionSize,
    Bullet *bullet)
{
    if (CheckBulletCollision(position, collisionSize, bullet))
        return 2;

    PlayerPosition incomingMin;
    PlayerPosition incomingMax;
    incomingMin.x = position->x - collisionSize->x * 0.5f - 60.0f;
    incomingMin.y = position->y - collisionSize->y * 0.5f - 60.0f;
    incomingMax.x = collisionSize->x * 0.5f + position->x + 60.0f;
    incomingMax.y = collisionSize->y * 0.5f + position->y + 60.0f;

    if (!(grazeBoundsMin.x > incomingMax.x))
    {
        if (!(grazeBoundsMax.x < incomingMin.x))
        {
            if (!(grazeBoundsMin.y > incomingMax.y))
            {
                if (!(grazeBoundsMax.y < incomingMin.y))
                    return 1;
            }
        }
    }
    return 0;
}

int Player::CalcCircleCollision(
    PlayerPosition *position,
    float radius)
{
    PlayerPosition delta;
    delta = this->position - *position;
    float collisionRadius = radius + primaryShtFile->hurtboxSize;
    if (delta.x * delta.x + delta.y * delta.y >=
        collisionRadius * collisionRadius)
        return 0;
    return 1;
}

int Player::CalcLaserHitbox(
    PlayerPosition *position,
    PlayerPosition *halfSize,
    PlayerPosition *origin,
    float angle,
    int expandForGraze)
{
    PlayerPosition incomingMin;
    PlayerPosition incomingMax;
    PlayerPosition playerMin;
    PlayerPosition playerMax;

    incomingMin = this->position - *origin;
    RotatePlayerCollisionVector(&incomingMax, &incomingMin, -angle);
    incomingMax.z = 0.0f;
    incomingMin = incomingMax + *origin;

    playerMin = incomingMin - hurtboxHalfSize;
    playerMax = incomingMin + hurtboxHalfSize;
    incomingMin = *position - *halfSize;
    incomingMax = *position + *halfSize;

    if (!(playerMin.x > incomingMax.x))
    {
        if (!(playerMax.x < incomingMin.x))
        {
            if (!(playerMin.y > incomingMax.y))
            {
                if (!(playerMax.y < incomingMin.y))
                    return 1;
            }
        }
    }

    if (!expandForGraze)
        return 0;

    incomingMin.x -= 48.0f;
    incomingMin.y -= 48.0f;
    incomingMax.x += 48.0f;
    incomingMax.y += 48.0f;

    if (playerMin.x > incomingMax.x || playerMax.x < incomingMin.x ||
        playerMin.y > incomingMax.y || playerMax.y < incomingMin.y)
        return 0;
    return 2;
}

PlayerCollisionQueryRecord *PlayerCollisionQueryState::FindCollisionAtPlayer()
{
    Player *player = ownerPlayer;
    if (player->GetUpdateState() != 0)
        return NULL;
    if (player->stateTimer > 0)
        return NULL;

    PlayerCollisionQueryRecord *record = records;
    player->collisionBoundsMin = player->position - player->hurtboxHalfSize;
    player = ownerPlayer;
    player->collisionBoundsMax = player->position + player->hurtboxHalfSize;

    for (int i = 0; i < count; ++i, ++record)
    {
        int hit;
        if (record->radius == 0.0f)
        {
            if (record->angle == 0.0f)
                hit = ownerPlayer->CalcItemBoxCollision(&record->position00, &record->halfSize);
            else
                hit = ownerPlayer->CalcLaserHitbox(
                    &record->position00,
                    &record->halfSize,
                    &record->origin,
                    record->angle,
                    0);
        }
        else
        {
            hit = ownerPlayer->CalcCircleCollision(&record->position00, record->radius);
        }

        if (hit)
            return record;
    }
    return NULL;
}


int Player::CalcItemCollectionCollision(
    PlayerPosition *position,
    PlayerPosition *size)
{
    if (updateState != 0 && updateState != 3)
        return 0;

    PlayerPosition itemMin;
    PlayerPosition itemMax;
    itemMin = *position - *size / 2.0f;
    itemMax = *position + *size / 2.0f;

    if (itemBoundsMin.x > itemMax.x ||
        itemBoundsMax.x < itemMin.x ||
        itemBoundsMin.y > itemMax.y ||
        itemBoundsMax.y < itemMin.y)
        return 0;
    return 1;
}

// --- Merged from src/PlayerCollisionQuery.cpp ---

PlayerCollisionQueryRecord *PlayerCollisionQueryState::FindCollision(
    const PlayerPosition &center,
    const PlayerPosition &halfSize,
    float extraRadius)
{
    Player *player = ownerPlayer;
    if (player->GetUpdateState() != 0)
        return NULL;
    if (player->stateTimer > 0)
        return NULL;

    PlayerCollisionQueryRecord *record = records;
    PlayerPosition *position = &player->position;
    PlayerPosition previousPosition = *position;
    PlayerHalfSizeView previousHalfSize = player->hurtboxHalfSize;

    *position = center;
    ownerPlayer->collisionBoundsMin = center - halfSize;
    ownerPlayer->collisionBoundsMax = center + halfSize;
    ownerPlayer->hurtboxHalfSize = halfSize;

    for (int i = 0; i < count; ++i, ++record)
    {
        if (record->radius == 0.0f)
        {
            if (record->angle == 0.0f)
            {
                if (ownerPlayer->CalcItemBoxCollision(&record->position00, &record->halfSize))
                {
                    ownerPlayer->position = previousPosition;
                    ownerPlayer->hurtboxHalfSize = previousHalfSize;
                    return record;
                }
            }
            else if (ownerPlayer->CalcLaserHitbox(
                         &record->position00,
                         &record->halfSize,
                         &record->origin,
                         record->angle,
                         0))
            {
                ownerPlayer->position = previousPosition;
                ownerPlayer->hurtboxHalfSize = previousHalfSize;
                return record;
            }
        }
        else if (ownerPlayer->CalcCircleCollision(
                     &record->position00, extraRadius + record->radius))
        {
            ownerPlayer->position = previousPosition;
            ownerPlayer->hurtboxHalfSize = previousHalfSize;
            return record;
        }
    }

    ownerPlayer->position = previousPosition;
    ownerPlayer->hurtboxHalfSize = previousHalfSize;
    return NULL;
}

int Player::CalcItemBoxCollision(
    PlayerPosition *position,
    PlayerPosition *halfSize)
{
    PlayerPosition incomingMin;
    PlayerPosition incomingMax;

    incomingMin.x = position->x - halfSize->x;
    incomingMin.y = position->y - halfSize->y;
    incomingMax.x = position->x + halfSize->x;
    incomingMax.y = position->y + halfSize->y;

    if (collisionBoundsMin.x > incomingMax.x ||
        collisionBoundsMin.y > incomingMax.y ||
        collisionBoundsMax.x < incomingMin.x ||
        collisionBoundsMax.y < incomingMin.y)
        return 0;
    return 1;
}

// --- Merged from src/PlayerCollisionRegionCreate.cpp ---

PlayerCollisionRegionCreateRegionView *
Player::AllocateCollisionRegion(
    const PlayerRegionPointView *center, int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region;
    if (collisionRegionReleasedCount <= 1)
    {
        region = &collisionRegionSentinel;
    }
    else
    {
        // Recycle the last released region through the original Player-owned
        // pointer arrays; there is no secondary pool or shadow allocation.
        --collisionRegionReleasedCount;
        region = releasedB908[collisionRegionReleasedCount];
        releasedB908[collisionRegionReleasedCount] = NULL;
        activeB100[collisionRegionActiveCount] = region;
        ++collisionRegionActiveCount;
    }

    region->Reset();
    region->active3C = 1;
    region->centerX00 = center->x;
    region->centerY04 = center->y;
    region->lifetime24 = lifetime;
    region->collisionDelay40 = delay;
    return region;
}

PlayerCollisionRegionCreateRegionView *
Player::CreateRectType1(
    const PlayerRegionPointView *center, float width, float height,
    int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region =
        AllocateCollisionRegion(center, lifetime, delay);
    region->halfWidth10 = width * 0.5f;
    region->halfHeight14 = height * 0.5f;
    region->type38 = 1;
    return region;
}

PlayerCollisionRegionCreateRegionView *
Player::CreateCircleType1(
    const PlayerRegionPointView *center, float radius, float radiusGrowth,
    int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region =
        AllocateCollisionRegion(center, lifetime, delay);
    region->radius08 = radius;
    region->radiusGrowth0C = radiusGrowth;
    region->type38 = 1;
    return region;
}

PlayerCollisionRegionCreateRegionView *
Player::CreateRectType0(
    const PlayerRegionPointView *center, float width, float height,
    int value, int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region =
        AllocateCollisionRegion(center, lifetime, delay);
    region->value28 = value;
    region->type38 = 0;
    region->halfWidth10 = width * 0.5f;
    region->halfHeight14 = height * 0.5f;
    return region;
}

PlayerCollisionRegionCreateRegionView *
Player::CreateCircleType0(
    const PlayerRegionPointView *center, float radius, float radiusGrowth,
    int value, int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region =
        AllocateCollisionRegion(center, lifetime, delay);
    region->radius08 = radius;
    region->radiusGrowth0C = radiusGrowth;
    region->value28 = value;
    region->type38 = 0;
    return region;
}

PlayerCollisionRegionCreateRegionView *
Player::CreateRectType4(
    const PlayerRegionPointView *center, float width, float height,
    int value, int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region =
        AllocateCollisionRegion(center, lifetime, delay);
    region->value28 = value;
    region->type38 = 4;
    region->halfWidth10 = width * 0.5f;
    region->halfHeight14 = height * 0.5f;
    return region;
}

PlayerCollisionRegionCreateRegionView *
Player::CreateCircleType4(
    const PlayerRegionPointView *center, float radius, float radiusGrowth,
    int value, int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region =
        AllocateCollisionRegion(center, lifetime, delay);
    region->radius08 = radius;
    region->radiusGrowth0C = radiusGrowth;
    region->value28 = value;
    region->type38 = 4;
    return region;
}

PlayerCollisionRegionCreateRegionView *
Player::CreateCircleType2(
    const PlayerRegionPointView *center, float radius, float radiusGrowth,
    int value, int lifetime, int delay)
{
    PlayerCollisionRegionCreateRegionView *region =
        AllocateCollisionRegion(center, lifetime, delay);
    region->radius08 = radius;
    region->radiusGrowth0C = radiusGrowth;
    region->value28 = value;
    region->type38 = 2;
    return region;
}
