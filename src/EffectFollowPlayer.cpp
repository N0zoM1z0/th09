#include "EffectManager.hpp"
#include "PlayerLifecycleView.hpp"

typedef char EffectFollowPlayerPositionOffset[
    (offsetof(Player, position) == 0x1B88 &&
     sizeof(PlayerPosition) == sizeof(EffectFloat3)) ? 1 : -1];

typedef char EffectFollowPlayerSideOwnerOffset[
    (offsetof(GameManagerSide, playerLifecycle) == 0x04) ? 1 : -1];

int __fastcall EffectFollowPlayerUpdate(Effect *effect)
{
    GameManagerSide *side =
        reinterpret_cast<GameManagerSide *>(effect->manager->sideState);
    Player *player = side->playerLifecycle;
    effect->position = reinterpret_cast<const EffectFloat3 &>(
        player->position);
    return 1;
}
