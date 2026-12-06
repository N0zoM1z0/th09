#pragma once

#include "EffectManager.hpp"
#include "ExAttackController.hpp"

typedef char ExAttackGameSideSize38[(sizeof(GameManagerSide) == 0x38) ? 1 : -1];
typedef char ExAttackGameSidePlayerAt04[(offsetof(GameManagerSide, playerLifecycle) == 0x04) ? 1 : -1];
typedef char ExAttackGameSideEffectAt0C[(offsetof(GameManagerSide, effectManager) == 0x0C) ? 1 : -1];
typedef char ExAttackEffectManagerAnmAt2D4[(offsetof(EffectManager, effectAnm) == 0x2D4) ? 1 : -1];
