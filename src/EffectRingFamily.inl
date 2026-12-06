#include "RuntimePolarMath.hpp"
// Original Effect rows 6/8/13/14/15 share these two callbacks.
// Member names describe the observed runtime prefix; full ownership is unknown.
#include "EffectRingRuntimeView.hpp"
#include "AnmManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "PlayerLifecycleView.hpp"
#include "ZunMemory.hpp"
#include <math.h>

extern void __fastcall RotatePlayerCollisionVector(
    PlayerPositionView *outVector, PlayerPositionView *point, float angle);

int __fastcall EffectInitializeCallbackRing(Effect *effect)
{
    effect->vertices = g_ZunMemory.Alloc(sizeof(EffectRingVertex) * 258, "Effect");
    if (effect->vertices == 0)
        return -1;
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    state->origin = *reinterpret_cast<const Float3 *>(&effect->position);
    state->angle = effect->velocity.x;
    state->segments = 3;
    state->axis0.x = 0.0f;
    state->axis0.y = 0.0f;
    state->axis0.z = 1.0f;
    state->axis1.x = 0.0f;
    state->axis1.y = -1.0f;
    state->axis1.z = 0.0f;
    state->radius = effect->velocity.y;
    state->thickness = effect->velocity.z;
    g_AnmManager->InitializeHorizontalTextureStrip(
        reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexTex1DiffuseXyzrhw *>(effect->vertices), 6);
    state->ellipseY = 0.0f;
    state->rotation = 0.0f;
    state->frequency = 0.0f;
    effect->drawFlag = 1;
    state->segments = 24;
    return 0;
}

#pragma inline_depth(0)
int __fastcall EffectDrawCallbackRing(Effect *effect)
{
    EffectRingRuntimeView *state = reinterpret_cast<EffectRingRuntimeView *>(effect);
    int i;
    float innerRadius;
    EffectRingVertex *vertex;
    float angleStep;
    float halfWidth;
    if (effect->drawFlag != 0)
    {
        angleStep = 6.2831855f / static_cast<float>(state->segments);
        halfWidth = state->thickness / sinf((3.1415927f - angleStep) * 0.5f);
        vertex = static_cast<EffectRingVertex *>(effect->vertices);
        g_AnmManager->InitializeVerticalTextureStrip(
            reinterpret_cast<AnmVm *>(effect->vms),
            reinterpret_cast<VertexTex1DiffuseXyzrhw *>(vertex), 2 * (state->segments + 1));

        if (state->ellipseY == 0.0f)
        {
            innerRadius = state->radius - halfWidth;
            float angle = state->angle;
            halfWidth += state->radius;
            for (i = state->segments + 1; i > 0; --i)
            {
                if (angle >= 3.1415927f)
                    angle -= 6.2831855f;
                vertex->pos.z = 0.0f;
                SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, halfWidth);
                vertex->pos += state->origin;
                vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
                vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
                ++vertex;
                vertex->pos.z = 0.0f;
                SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, innerRadius);
                vertex->pos += state->origin;
                vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
                vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
                ++vertex;
                angle += angleStep;
            }
        }
        else if (state->frequency == 0.0f)
        {
            float outerY = halfWidth + state->ellipseY;
            float angle = 0.0f;
            float innerY = state->ellipseY - halfWidth;
            innerRadius = state->radius - halfWidth;
            halfWidth += state->radius;
            for (i = state->segments + 1; i > 0; --i)
            {
                PlayerPositionView point;
                EffectPolarScaleView &polar = *reinterpret_cast<EffectPolarScaleView *>(&point);
                polar.SetFromAngleAxes(angle, halfWidth, outerY);
                RotatePlayerCollisionVector(reinterpret_cast<PlayerPositionView *>(&vertex->pos), reinterpret_cast<PlayerPositionView *>(&polar), state->rotation);
                vertex->pos += state->origin;
                vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
                vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
                vertex->pos.z = 0.0f;
                ++vertex;
                polar.SetFromAngleAxes(angle, innerRadius, innerY);
                RotatePlayerCollisionVector(reinterpret_cast<PlayerPositionView *>(&vertex->pos), reinterpret_cast<PlayerPositionView *>(&polar), state->rotation);
                vertex->pos += state->origin;
                vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
                vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
                vertex->pos.z = 0.0f;
                ++vertex;
                angle += angleStep;
            }
        }
        else
        {
            float waveAngle;
            float angle;
            float waveStep;
            float ripple;
            waveAngle = state->rotation;
            angle = state->angle;
            waveStep = 6.2831855f * state->frequency / static_cast<float>(state->segments);
            innerRadius = state->radius - halfWidth;
            halfWidth += state->radius;
            for (i = state->segments + 1; i > 0; --i)
            {
                if (angle >= 3.1415927f)
                    angle -= 6.2831855f;
                if (waveAngle >= 3.1415927f)
                    waveAngle -= 6.2831855f;
                ripple = cosf(waveAngle) * state->ellipseY;
                SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, ripple + halfWidth);
                vertex->pos += state->origin;
                vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
                vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
                vertex->pos.z = 0.0f;
                ++vertex;
                SetPolar2D(reinterpret_cast<Float2 *>(&(vertex->pos)), angle, ripple + innerRadius);
                vertex->pos += state->origin;
                vertex->pos.x = g_GameManager.TransformPopupX(vertex->pos.x);
                vertex->pos.y = g_GameManager.TransformPopupY(vertex->pos.y);
                vertex->pos.z = 0.0f;
                ++vertex;
                angle += angleStep;
                waveAngle = waveStep + waveAngle;
            }
        }
        effect->drawFlag = 0;
    }
    g_AnmManager->DrawVertices(reinterpret_cast<AnmVm *>(effect->vms),
        static_cast<VertexTex1DiffuseXyzrhw *>(effect->vertices), 2 * (state->segments + 1));
    return 1;
}
#pragma inline_depth()
