#include "RuntimePolarMath.hpp"
// Original Effect rows17/29/30/31/32/37 initialization and bounded fan callbacks.
#include "RuntimeAngleMath.hpp"

struct EffectFanApertureView
{
    unsigned char unknown00[0x84];
    float aperture84;
};
typedef char EffectFanApertureAt84[
    (offsetof(EffectFanApertureView, aperture84) == 0x84) ? 1 : -1];

int __fastcall EffectInitializeCallbackType17(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(sizeof(EffectRadialFanVertex) * 33, "Effect");
    if (effect->vertices == 0)
        return -1;
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    state->origin = *reinterpret_cast<const Float3 *>(&effect->position);
    state->axis0.x = 0.0f;
    state->axis0.y = 0.0f;
    state->axis0.z = 1.0f;
    state->axis1.x = 0.0f;
    state->axis1.y = -1.0f;
    state->axis1.z = 0.0f;
    state->angle = AddNormalizeAngle(
        reinterpret_cast<const EffectFanPlayerMovementAngleView *>(
            static_cast<const AsciiGameManagerSideView *>(effect->manager->sideState)->playerLifecycle)->movementAngle,
        3.1415927f);
    state->thickness = effect->velocity.z;
    state->ellipseY = 0.0f;
    state->rotation = 0.0f;
    reinterpret_cast<EffectFanApertureView *>(effect)->aperture84 = 0.0f;
    state->segments = 16;
    state->frequency = 1.0f;
    state->radius = 160.0f;
    effect->drawFlag = 1;
    return 0;
}

int __fastcall EffectInitializeCallbackType29(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(0xF78, "Effect");
    if (effect->vertices == 0)
        return -1;
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    state->origin = *reinterpret_cast<const Float3 *>(&effect->position);
    state->axis0.z = 1.0f;
    state->axis0.x = 0.0f;
    state->axis0.y = 0.0f;
    state->axis1.x = 0.0f;
    state->axis1.y = -1.0f;
    state->axis1.z = 0.0f;
    state->angle = 0.0f;
    state->thickness = effect->velocity.z;
    state->ellipseY = 0.0f;
    state->rotation = 0.0f;
    state->segments = 32;
    state->radius = 32.0f;
    state->frequency = 1.0f;
    effect->drawFlag = 1;
    return 0;
}

int __fastcall EffectInitializeCallbackType30(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(sizeof(EffectRadialFanVertex) * 33, "Effect");
    if (effect->vertices == 0)
        return -1;
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    state->origin = *reinterpret_cast<const Float3 *>(&effect->position);
    state->axis0.x = 0.0f;
    state->axis0.y = 0.0f;
    state->axis0.z = 1.0f;
    state->axis1.x = 0.0f;
    state->axis1.y = -1.0f;
    state->axis1.z = 0.0f;
    const AsciiGameManagerSideView *side =
        static_cast<const AsciiGameManagerSideView *>(effect->manager->sideState);
    AddNormalizeAngle(reinterpret_cast<const EffectFanPlayerMovementAngleView *>(side->playerLifecycle)->movementAngle, 3.1415927f);
    state->thickness = effect->velocity.z;
    state->ellipseY = 0.0f;
    state->rotation = 0.0f;
    reinterpret_cast<EffectFanApertureView *>(effect)->aperture84 = 0.0f;
    state->segments = 16;
    state->frequency = 1.0f;
    state->radius = 128.0f;
    effect->drawFlag = 1;
    state->angle = -1.5707964f;
    return 0;
}

int __fastcall EffectInitializeCallbackType31(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(sizeof(EffectRadialFanVertex) * 33, "Effect");
    if (effect->vertices == 0)
        return -1;
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    state->origin = *reinterpret_cast<const Float3 *>(&effect->position);
    state->axis0.z = 1.0f;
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
    state->angle = -1.5707964f;
    return 0;
}

int __fastcall EffectInitializeCallbackType32(Effect *effect)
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
    state->radius = 640.0f;
    state->frequency = 1.0f;
    effect->drawFlag = 1;
    return 0;
}

int __fastcall EffectInitializeCallbackType37(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(0xF0, "Effect");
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

int __fastcall EffectUpdateCallbackType37(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (state->radius < 8.0f)
        state->radius += 0.5f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}

int __fastcall EffectUpdateCallbackType32(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (state->radius > 0.0f)
    {
        effect->drawFlag = 1;
        state->radius -= 32.0f;
    }
    else
        effect->drawFlag = 0;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    return 1;
}

int __fastcall EffectUpdateCallbackType30(Effect *effect)
{
    EffectFanApertureView *aperture = reinterpret_cast<EffectFanApertureView *>(effect);
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    effect->drawFlag = 1;
    if (aperture->aperture84 < 1.5707964f)
        aperture->aperture84 += 0.031415928f;
    effect->position = *reinterpret_cast<const EffectFloat3 *>(
        &g_GameManager.sides[effect->manager->sideIndex].playerLifecycle->position);
    state->angle = -1.5707964f;
    return 1;
}

int __fastcall EffectDrawCallbackType32(Effect *effect)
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
        g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
            static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    }
    return 1;
}

int __fastcall EffectDrawCallbackType17(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (effect->drawFlag != 0)
    {
        const float &aperture = *reinterpret_cast<const float *>(effect->unknown084);
        float angleStep = aperture / static_cast<float>(state->segments - 1);
        float angle = state->angle - aperture * 0.5f;
        EffectRadialFanVertex *vertex = static_cast<EffectRadialFanVertex *>(effect->vertices);
        const Float3 &origin = *reinterpret_cast<const Float3 *>(&effect->position);
        vertex->pos = origin;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x30600040;
        ++vertex;
        for (int i = state->segments; i > 0; --i)
        {
            vertex->pos.z = 0.0f;
            angle = AddNormalizeAngle(angle, 0.0f);
            SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, state->radius);
            vertex->pos += origin;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            angle += angleStep;
            vertex->rhw = 1.0f;
            vertex->diffuse = 0x50600040;
            ++vertex;
        }
    }
    g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    return 1;
}

int __fastcall EffectDrawCallbackType30(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    if (effect->drawFlag != 0)
    {
        const float &aperture = *reinterpret_cast<const float *>(effect->unknown084);
        float angleStep = aperture / static_cast<float>(state->segments - 1);
        float angle = state->angle - aperture * 0.5f;
        EffectRadialFanVertex *vertex = static_cast<EffectRadialFanVertex *>(effect->vertices);
        const Float3 &origin = *reinterpret_cast<const Float3 *>(&effect->position);
        vertex->pos = origin;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x30600040;
        ++vertex;
        for (int i = state->segments; i > 0; --i)
        {
            vertex->pos.z = 0.0f;
            angle = AddNormalizeAngle(angle, 0.0f);
            SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, state->radius);
            vertex->pos += origin;
            vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
            vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
            angle += angleStep;
            vertex->rhw = 1.0f;
            vertex->diffuse = 0x50600040;
            ++vertex;
        }
    }
    g_AnmManager->DrawTriangleFan(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexDiffuseXyzrhw *>(effect->vertices), state->segments + 1);
    return 1;
}
