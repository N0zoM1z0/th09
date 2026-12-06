#include "PlayerLifecycleView.hpp"
#include "PlayerRegisterChain.hpp"
#include "AnmManager.hpp"
#include "StageResourcePolicy.hpp"
#include "ZunMemory.hpp"
#include "ZunTimer.hpp"
#include "GameManagerRuntimeView.hpp"

#include <new>
#include <stdlib.h>
#include <string.h>

extern Chain g_Chain;
extern ZunMemory g_ZunMemory;

// Native Player-owned Timer: the original registration initializes it at +0x303C8.
typedef char PlayerRegisterNativeTimerAt303C8[
    (offsetof(Player, timer303C8) == 0x303C8) ? 1 : -1];

Player *__fastcall PlayerRegisterChain(int playerType, int sideIndex, int selector)
{
    Player *player = static_cast<Player *>(
        g_ZunMemory.AddToRegistry(new Player, sizeof(Player),
                                  const_cast<char *>("PlayerInf")));

    memset(player, 0, sizeof(Player));
    player->timer303C8 = 0;
    player->InitializeType(playerType);

    player->sideState = &g_GameManager.sides[sideIndex];
    player->sideIndex = sideIndex;
    player->opponentState = &g_GameManager.sides[1 - sideIndex];
    player->selector = selector;

    player->calcChain = g_Chain.CreateElem(
        reinterpret_cast<ChainCallback>(Player::OnUpdate));
    player->calcChain->arg = player;
    player->calcChain->addedCallback =
        reinterpret_cast<ChainLifetimeCallback>(Player::AddedCallback);
    if (g_Chain.AddToCalcChain(player->calcChain, sideIndex + 15) == 0) {
        player->drawChainHighPrio = g_Chain.CreateElem(
            reinterpret_cast<ChainCallback>(Player::OnDrawHighPrio));
        player->drawChainLowPrio = g_Chain.CreateElem(
            reinterpret_cast<ChainCallback>(Player::OnDrawLowPrio));
        player->drawChainHighPrio->arg = player;
        player->drawChainLowPrio->arg = player;
        g_Chain.AddToDrawChain(player->drawChainHighPrio, sideIndex + 12);
        g_Chain.AddToDrawChain(player->drawChainLowPrio, sideIndex + 14);
    }
    return player;
}


extern PlayerShtFile *g_PlayerShtFilesBySide[2];

static int ReleasePlayerOwnedResources(Player *player)
{
    if (ShouldReleaseStageResources())
    {
        g_AnmManager->ReleaseAnm(player->sideIndex + 5);
        if (player->primaryShtFile != NULL)
        {
            g_ZunMemory.Free(player->primaryShtFile);
            player->primaryShtFile = NULL;
            g_PlayerShtFilesBySide[player->sideIndex] = NULL;
        }
    }
    return 0;
}

void __fastcall PlayerRelease(Player *player)
{
    if (player != NULL) {
        ReleasePlayerOwnedResources(player);
        g_Chain.Cut(player->drawChainHighPrio);
        player->drawChainHighPrio = NULL;
        g_Chain.Cut(player->drawChainLowPrio);
        player->drawChainLowPrio = NULL;
        g_Chain.Cut(player->calcChain);
        player->calcChain = NULL;
        operator delete(player);
    }
}
