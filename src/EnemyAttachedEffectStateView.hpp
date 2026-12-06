#pragma once

#include <stddef.h>

struct Effect;

// Shared source projection for the Enemy update, ECL and release consumers.
// The original C++ storage declaration and nominal type remain unknown.
struct EnemyAttachedEffectState
{
    Effect *effects[24];
    int count;
    float distance;
};

typedef char EnemyAttachedEffectStateCountAt60[
    (offsetof(EnemyAttachedEffectState, count) == 0x60) ? 1 : -1];
typedef char EnemyAttachedEffectStateDistanceAt64[
    (offsetof(EnemyAttachedEffectState, distance) == 0x64) ? 1 : -1];
typedef char EnemyAttachedEffectStateSizeIs68[
    (sizeof(EnemyAttachedEffectState) == 0x68) ? 1 : -1];
