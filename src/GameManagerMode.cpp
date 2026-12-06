#include "GameManagerRuntimeView.hpp"

int GameManager::IsGameMode0()
{
    return gameMode == 0;
}

int GameManager::IsGameMode1()
{
    return gameMode == 1;
}

int GameManager::IsGameMode2()
{
    return gameMode == 2;
}

int GameManager::IsReplayNeutral()
{
    return (flags >> 3) & 1;
}
