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
        DrawGroupCount = sizeof(((EnemyManagerView *)0)->drawGroupHeads) /
                         sizeof(((EnemyManagerView *)0)->drawGroupHeads[0]),
        SecondaryVmCount = sizeof(((EnemyView *)0)->secondaryVms) /
                           sizeof(((EnemyView *)0)->secondaryVms[0]),
        TrailSampleCount = sizeof(((EnemyView *)0)->trailSamples) /
                           sizeof(((EnemyView *)0)->trailSamples[0]),
        ConstructedTrailVertexCount = sizeof(((EnemyView *)0)->trailVertices) /
                                      sizeof(((EnemyView *)0)->trailVertices[0]),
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
     sizeof(EnemyTrailSampleView) == 0x1C &&
     sizeof(EnemyTrailVertexView) == 0x1C &&
     offsetof(EnemyView, trailVertices) ==
         offsetof(EnemyView, trailSamples) +
         sizeof(((EnemyView *)0)->trailSamples)) ? 1 : -1];
