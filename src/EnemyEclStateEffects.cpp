#include "EffectManager.hpp"
#include "EnemyManager.hpp"
#include "EnemyAttachedEffectStateView.hpp"

#include <stddef.h>

namespace Th09EclRunState
{

// Release operates on the same concrete Enemy allocation as Enemy update.
// The effect's +0xC6 byte is the native two-byte field's first lane.
typedef char EnemyReleaseAttachedEffectsNativeLayout[
    (offsetof(EnemyView, attachedEffectState) == 0x53B4 &&
     offsetof(EnemyAttachedEffectStateView, count) == 0x60 &&
     offsetof(Effect, unknown0C6) == 0xC6) ? 1 : -1];

void __fastcall ReleaseAttachedEffects(EnemyView *enemy)
{
    for (int i = 0; i < enemy->attachedEffectState.count; ++i)
    {
        Effect *effect = enemy->attachedEffectState.effects[i];
        if (effect != 0)
        {
            effect->unknown0C6[0] = 1;
            enemy->attachedEffectState.effects[i] = 0;
        }
    }

    enemy->attachedEffectState.count = 0;
}

}
