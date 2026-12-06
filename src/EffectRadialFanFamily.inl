#include "RuntimePolarMath.hpp"
// Original Effect radial-fan callbacks; the initializer is shared by seven rows.
#include "EffectRingRuntimeView.hpp"
#include "AnmManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "PlayerLifecycleView.hpp"
#include "ZunMemory.hpp"

struct EffectRadialFanVertex
{
    Float3 pos;
    float rhw;
    unsigned long diffuse;
};
typedef char EffectRadialFanVertexSizeIs14[(sizeof(EffectRadialFanVertex) == 0x14) ? 1 : -1];

int __fastcall EffectInitializeCallbackRadialFan(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(sizeof(EffectRadialFanVertex) * 33, "Effect");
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
    state->radius = 16.0f;
    state->frequency = 1.0f;
    effect->drawFlag = 1;
    return 0;
}

int __fastcall EffectUpdateCallbackPlayerOffsetFan(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 56.0f)
        state->radius += 4.0f;
    float yOffset = state->radius * 1.5f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    effect->position.y -= yOffset;
    return 1;
}

int __fastcall EffectDrawCallbackPlayerOffsetFan(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (effect->drawFlag != 0)
    {
        float angleStep = 6.2831855f / static_cast<float>(state->segments - 1);
        float angle = -3.1415927f;
        EffectRadialFanVertex *vertex = static_cast<EffectRadialFanVertex *>(effect->vertices);
        const Float3 &origin = *reinterpret_cast<const Float3 *>(&effect->position);
        vertex->pos = origin;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x40600040;
        ++vertex;
        for (int i = state->segments; i > 0; --i)
        {
            if (angle >= 3.1415927f)
                angle -= 6.2831855f;
            vertex->pos.z = 0.0f;
            SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, state->radius);
            vertex->pos += origin;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            angle += angleStep;
            vertex->rhw = 1.0f;
            vertex->diffuse = 0x70600040;
            ++vertex;
        }
    }
    g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    return 1;
}

// Original Effect template row18; independent complete callbacks.
int __fastcall EffectUpdateCallbackType18(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 144.0f)
        state->radius += 0.7f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}

int __fastcall EffectDrawCallbackType18(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (effect->drawFlag != 0)
    {
        float angleStep = 6.2831855f / static_cast<float>(state->segments - 1);
        float angle = -3.1415927f;
        EffectRadialFanVertex *vertex = static_cast<EffectRadialFanVertex *>(effect->vertices);
        const Float3 &origin = *reinterpret_cast<const Float3 *>(&effect->position);
        vertex->pos = origin;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x40600040;
        ++vertex;
        for (int i = state->segments; i > 0; --i)
        {
            if (angle >= 3.1415927f)
                angle -= 6.2831855f;
            vertex->pos.z = 0.0f;
            SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, state->radius);
            vertex->pos += origin;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            angle += angleStep;
            vertex->rhw = 1.0f;
            vertex->diffuse = 0x70600040;
            ++vertex;
        }
    }
    g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    return 1;
}

// Independently owned original Effect rows10,24,33.
int __fastcall EffectUpdateCallbackType10(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 96.0f)
        state->radius += 4.0f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}

int __fastcall EffectDrawCallbackType10(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (effect->drawFlag != 0)
    {
        float angleStep = 6.2831855f / static_cast<float>(state->segments - 1);
        float angle = -3.1415927f;
        EffectRadialFanVertex *vertex = static_cast<EffectRadialFanVertex *>(effect->vertices);
        const Float3 &origin = *reinterpret_cast<const Float3 *>(&effect->position);
        vertex->pos = origin;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x40600040;
        ++vertex;
        for (int i = state->segments; i > 0; --i)
        {
            if (angle >= 3.1415927f)
                angle -= 6.2831855f;
            vertex->pos.z = 0.0f;
            SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, state->radius);
            vertex->pos += origin;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            angle += angleStep;
            vertex->rhw = 1.0f;
            vertex->diffuse = 0x70600040;
            ++vertex;
        }
    }
    g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    return 1;
}

int __fastcall EffectUpdateCallbackType24(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 48.0f)
        state->radius += 8.0f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}

int __fastcall EffectDrawCallbackType24(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (effect->drawFlag != 0)
    {
        float angleStep = 6.2831855f / static_cast<float>(state->segments - 1);
        float angle = -3.1415927f;
        EffectRadialFanVertex *vertex = static_cast<EffectRadialFanVertex *>(effect->vertices);
        const Float3 &origin = *reinterpret_cast<const Float3 *>(&effect->position);
        vertex->pos = origin;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x40600040;
        ++vertex;
        for (int i = state->segments; i > 0; --i)
        {
            if (angle >= 3.1415927f)
                angle -= 6.2831855f;
            vertex->pos.z = 0.0f;
            SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, state->radius);
            vertex->pos += origin;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            angle += angleStep;
            vertex->rhw = 1.0f;
            vertex->diffuse = 0x70600040;
            ++vertex;
        }
    }
    g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    return 1;
}

int __fastcall EffectUpdateCallbackType33(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 96.0f)
        state->radius += 16.0f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}

int __fastcall EffectDrawCallbackType33(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (effect->drawFlag != 0)
    {
        float angleStep = 6.2831855f / static_cast<float>(state->segments - 1);
        float angle = -3.1415927f;
        EffectRadialFanVertex *vertex = static_cast<EffectRadialFanVertex *>(effect->vertices);
        const Float3 &origin = *reinterpret_cast<const Float3 *>(&effect->position);
        vertex->pos = origin;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x40600040;
        ++vertex;
        for (int i = state->segments; i > 0; --i)
        {
            if (angle >= 3.1415927f)
                angle -= 6.2831855f;
            vertex->pos.z = 0.0f;
            SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, state->radius);
            vertex->pos += origin;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            angle += angleStep;
            vertex->rhw = 1.0f;
            vertex->diffuse = 0x70600040;
            ++vertex;
        }
    }
    g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    return 1;
}
