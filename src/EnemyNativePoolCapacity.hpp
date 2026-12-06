#pragma once

#include "EnemyManager.hpp"
#include <stddef.h>

// The manager allocates one sentinel Enemy after its 128 scan/spawn slots.
// Consumers must not traverse the sentinel as an active record. The last
// physical record is still part of the manager's actual native allocation.
struct EnemyNativePoolCapacity
{
    enum
    {
        PhysicalSlots = sizeof(((EnemyManager *)0)->enemies) /
                        sizeof(((EnemyManager *)0)->enemies[0]),
        ActiveSlots = PhysicalSlots - 1,
        FailureSentinelIndex = ActiveSlots
    };
};

// These are source/layout checks, not claims about the original type name.
typedef char EnemyNativePoolCapacityLayout[
    (EnemyNativePoolCapacity::PhysicalSlots == 129 &&
     EnemyNativePoolCapacity::ActiveSlots == 128 &&
     sizeof(Enemy) == 0x5430 &&
     offsetof(EnemyManager, enemies) == 0x5758 &&
     offsetof(EnemyManager, enemies) +
         EnemyNativePoolCapacity::FailureSentinelIndex * sizeof(Enemy) ==
         0x2A6F58 &&
     offsetof(EnemyManager, remoteSlots) ==
         offsetof(EnemyManager, enemies) +
         sizeof(((EnemyManager *)0)->enemies)) ? 1 : -1];
