#include "EffectRingRuntimeView.hpp"
#include "AsciiGameManagerView.hpp"
#include "PlayerLifecycleView.hpp"
#include "ZunMemory.hpp"

int __fastcall EffectInitializeCallbackStripType27Type36(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(0x78, "Effect");
    if (effect->vertices == 0)
        return -1;
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    state->origin = *reinterpret_cast<const Float3 *>(&effect->position);
    state->axis0.z = 1.0f;
    state->angle = effect->velocity.x;
    state->axis0.x = 0.0f;
    state->axis0.y = 0.0f;
    state->axis1.x = 0.0f;
    state->axis1.y = -1.0f;
    state->axis1.z = 0.0f;
    state->thickness = effect->velocity.z;
    state->ellipseY = 0.0f;
    state->rotation = 0.0f;
    state->segments = 32;
    state->radius = 0.0f;
    state->frequency = 1.0f;
    effect->drawFlag = 1;
    return 0;
}

int __fastcall EffectUpdateCallbackType27(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 16.0f)
        state->radius += 0.5f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}

int __fastcall EffectUpdateCallbackType36(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 24.0f)
        state->radius += 0.5f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}
