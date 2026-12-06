#include "PlayerLifecycleView.hpp"

#include <stddef.h>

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
