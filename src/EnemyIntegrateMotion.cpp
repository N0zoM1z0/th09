#include "EnemyManager.hpp"
#include "AsciiManager.hpp"
#include "Supervisor.hpp"

#include <stddef.h>

void EnemyView::IntegrateMotion()
{
    // Float3's exact original operator- takes typed vector operands; both
    // source buffers and the destination now belong to the real EnemyView.

    reinterpret_cast<Float3 &>(this->displacement) =
        reinterpret_cast<const Float3 &>(this->position) -
        reinterpret_cast<const Float3 &>(this->previousPosition);
    this->previousPosition = this->position;

    if (this->secondaryFlagBits.movement.interactionTriggered12 != 0)
    {
        this->position.x +=
            g_Supervisor.framerateMultiplier *
            this->alternateVelocity.x;
        this->position.y +=
            g_Supervisor.framerateMultiplier *
            this->alternateVelocity.y;
    }
    else
    {
        if (this->primaryFlagBits.mirrorMovementX15 == 0)
            this->position.x +=
                g_Supervisor.framerateMultiplier *
                this->velocity.x;
        else
            this->position.x -=
                g_Supervisor.framerateMultiplier *
                this->velocity.x;
        this->position.y +=
            g_Supervisor.framerateMultiplier * this->velocity.y;
    }
}
