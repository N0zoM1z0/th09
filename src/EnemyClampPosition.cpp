#include "EnemyManager.hpp"
#include "AsciiManager.hpp"

#include <stddef.h>

void EnemyView::ClampPositionToMovementBounds()
{
    // The original +0x337E bit zero is native Enemy flag bit 16.
    if (!this->primaryFlagBits.clampPosition16)
        return;

    // Preserve the original Float3 conversion, then reference the real
    // vector whose first field is the returned float address.
    Float3 *position = reinterpret_cast<Float3 *>(
        reinterpret_cast<Float3 &>(this->position).operator float *());

    if (position->x < this->movementLowerBounds.x)
        position->x = this->movementLowerBounds.x;
    else if (position->x > this->movementUpperBounds.x)
        position->x = this->movementUpperBounds.x;

    if (position->y < this->movementLowerBounds.y)
        position->y = this->movementLowerBounds.y;
    else if (position->y > this->movementUpperBounds.y)
        position->y = this->movementUpperBounds.y;
}
