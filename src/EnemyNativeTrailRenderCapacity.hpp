#pragma once

#include "EnemyManager.hpp"
#include <stddef.h>

// The original 96 history samples render as 192 ANM vertices (two per
// sample), but the Enemy constructor actually constructs 194 vertices.
// The final two are constructed but not rendered by the known trail draw
// path; their original gameplay role is not yet established.
struct EnemyNativeTrailRenderCapacity
{
    enum
    {
        DrawGroupCount = sizeof(((EnemyManager *)0)->drawGroupHeads) /
                         sizeof(((EnemyManager *)0)->drawGroupHeads[0]),
        SecondaryVmCount = sizeof(((Enemy *)0)->secondaryVms) /
                           sizeof(((Enemy *)0)->secondaryVms[0]),
        TrailSampleCount = sizeof(((Enemy *)0)->trailSamples) /
                           sizeof(((Enemy *)0)->trailSamples[0]),
        ConstructedTrailVertexCount = sizeof(((Enemy *)0)->trailVertices) /
                                      sizeof(((Enemy *)0)->trailVertices[0]),
        TrailVertexCount = TrailSampleCount * 2,
        VerticesPerSample = TrailVertexCount / TrailSampleCount
    };
};
typedef char EnemyNativeTrailRenderCapacityLayout[
    (EnemyNativeTrailRenderCapacity::DrawGroupCount == 4 &&
     EnemyNativeTrailRenderCapacity::SecondaryVmCount == 2 &&
     EnemyNativeTrailRenderCapacity::TrailSampleCount == 96 &&
     EnemyNativeTrailRenderCapacity::TrailVertexCount == 192 &&
     EnemyNativeTrailRenderCapacity::ConstructedTrailVertexCount == 194 &&
     EnemyNativeTrailRenderCapacity::VerticesPerSample == 2 &&
     sizeof(EnemyTrailSample) == 0x1C &&
     sizeof(EnemyTrailVertex) == 0x1C &&
     offsetof(Enemy, trailVertices) ==
         offsetof(Enemy, trailSamples) +
         sizeof(((Enemy *)0)->trailSamples)) ? 1 : -1];
