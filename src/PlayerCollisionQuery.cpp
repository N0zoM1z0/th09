#include "PlayerLifecycleView.hpp"

#include <stddef.h>

PlayerCollisionQueryRecordView *PlayerCollisionQueryStateView::FindCollision(
    const PlayerPositionView &center,
    const PlayerPositionView &halfSize,
    float extraRadius)
{
    PlayerLifecycleView *player = ownerPlayer;
    if (player->GetUpdateState() != 0)
        return NULL;
    if (player->stateTimer > 0)
        return NULL;

    PlayerCollisionQueryRecordView *record = records;
    PlayerPositionView *position = &player->position;
    PlayerPositionView previousPosition = *position;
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

int PlayerLifecycleView::CalcItemBoxCollision(
    PlayerPositionView *position,
    PlayerPositionView *halfSize)
{
    PlayerPositionView incomingMin;
    PlayerPositionView incomingMax;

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
