#include "AnmManager.hpp"
#include "AsciiManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "EffectManager.hpp"
#include "VertexDiffuseXyzrhw.hpp"
#include <stddef.h>
#include "EffectRingRuntimeView.hpp"
#include "PlayerLifecycleView.hpp"
#include "ZunMemory.hpp"
#include "EffectType34RuntimeView.hpp"
#include "RngRuntimeLeaves.hpp"

// --- Merged from src/EffectDrawStrips.cpp ---

typedef char EffectStripVertexSizeIs14[
    (sizeof(VertexDiffuseXyzrhw) == 0x14) ? 1 : -1];

extern AnmManager *g_AnmManager;

// Type27 and Type36 draw the actual native 0xD8-byte Effect allocation.
// These are the same +0x04 ANM VM, +0x0C position, +0x7C radius, +0xC9
// dirty flag, and +0xCC vertex pointer used by other verified callbacks.
typedef char EffectStripNativeOwnerFields[
    (sizeof(Effect) == 0xD8 &&
     offsetof(Effect, vms) == 0x04 &&
     offsetof(Effect, position) == 0x0C &&
     offsetof(Effect, radius) == 0x7C &&
     offsetof(Effect, drawFlag) == 0xC9 &&
     offsetof(Effect, vertices) == 0xCC) ? 1 : -1];

int __fastcall EffectDrawCallbackType27(Effect *effect)
{
    Effect *view = effect;
    if (view->drawFlag != 0)
    {
        VertexDiffuseXyzrhw *vertex = reinterpret_cast<VertexDiffuseXyzrhw *>(view->vertices);
        const Float3 *position =
            reinterpret_cast<const Float3 *>(&view->position);

        vertex->pos = *position;
        vertex->pos.x =
            g_GameManager.TransformPopupX(vertex->pos.x - view->radius);
        vertex->pos.y = g_GameManager.TransformPopupY(0.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.x =
            g_GameManager.TransformPopupX(vertex->pos.x - view->radius);
        vertex->pos.y = g_GameManager.TransformPopupY(448.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(0.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x30600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(448.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x30600040;
        ++vertex;

        const float &positiveRadius = view->radius;
        vertex->pos = *position;
        vertex->pos.x =
            g_GameManager.TransformPopupX(positiveRadius + vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(0.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.x =
            g_GameManager.TransformPopupX(positiveRadius + vertex->pos.x);
        vertex->pos.y = g_GameManager.TransformPopupY(448.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
    }

    g_AnmManager->DrawTriangleStrip(
        reinterpret_cast<AnmVm *>(view->vms),
        reinterpret_cast<VertexDiffuseXyzrhw *>(view->vertices),
        6);
    return 1;
}

int __fastcall EffectDrawCallbackType36(Effect *effect)
{
    Effect *view = effect;
    if (view->drawFlag != 0)
    {
        VertexDiffuseXyzrhw *vertex = reinterpret_cast<VertexDiffuseXyzrhw *>(view->vertices);
        const Float3 *position =
            reinterpret_cast<const Float3 *>(&view->position);

        vertex->pos = *position;
        vertex->pos.y =
            g_GameManager.TransformPopupY(vertex->pos.y - view->radius);
        vertex->pos.x = g_GameManager.TransformPopupX(-144.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.y =
            g_GameManager.TransformPopupY(vertex->pos.y - view->radius);
        vertex->pos.x = g_GameManager.TransformPopupX(144.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->pos.x = g_GameManager.TransformPopupX(-144.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x30600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
        vertex->pos.x = g_GameManager.TransformPopupX(144.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x30600040;
        ++vertex;

        const float &positiveRadius = view->radius;
        vertex->pos = *position;
        vertex->pos.y =
            g_GameManager.TransformPopupY(positiveRadius + vertex->pos.y);
        vertex->pos.x = g_GameManager.TransformPopupX(-144.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
        ++vertex;

        vertex->pos = *position;
        vertex->pos.y =
            g_GameManager.TransformPopupY(positiveRadius + vertex->pos.y);
        vertex->pos.x = g_GameManager.TransformPopupX(144.0f);
        vertex->rhw = 1.0f;
        vertex->diffuse = 0x70600040;
    }

    g_AnmManager->DrawTriangleStrip(
        reinterpret_cast<AnmVm *>(view->vms),
        reinterpret_cast<VertexDiffuseXyzrhw *>(view->vertices),
        6);
    return 1;
}

// --- Merged from src/EffectFixedSlotAccessor.cpp ---

typedef char EffectFixedSlotNativeRecordSize[
    (sizeof(Effect) == 0xD8 &&
     offsetof(Effect, position) == 0x0C &&
     offsetof(Effect, active) == 0xC4) ? 1 : -1];
typedef char EffectFixedSlotNativePoolAt30[
    (offsetof(EffectManager, effects) == 0x30) ? 1 : -1];

EffectFixedSlotRecordView *
EffectFixedSlotManagerView::GetFixedSlotEffect(int slot)
{
    return reinterpret_cast<EffectFixedSlotRecordView *>(
        &effects30[256 + slot]);
}

// --- Merged from src/EffectPlayerStripFamily.cpp ---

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

// --- Merged from src/EffectUpdateType34.cpp ---

extern RngRuntimeView g_ReplayRng;

int __fastcall EffectUpdateCallbackType34(Effect *effect)
{
    EffectType34VerticesView *vertices =
        static_cast<EffectType34VerticesView *>(effect->vertices);
    if (vertices->state00 == 0)
    {
        float remaining = 1.0f - static_cast<float>(effect->timer) * 0.02f;
        vertices->width50 = (1.0f - remaining * remaining) * 64.0f;
        if (effect->timer >= 50)
        {
            vertices->state00 = 1;
            effect->timer = 0;
        }
    }
    else
    {
        ZunTimer &timer = effect->timer;
        float *row = &vertices->jitterCE8[0][0];
        for (int layer = 0; layer < 4; ++layer)
        {
            float *value = row;
            for (int index = 0; index < 32; ++index)
                *value++ = g_ReplayRng.GetRandomF32SignedInRange(static_cast<float>(timer));
            row += 33;
        }
        if (timer >= 30)
            return 0;
    }
    return 1;
}
