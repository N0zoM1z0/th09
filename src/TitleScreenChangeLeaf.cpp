#include "AnmVmLifecycle.hpp"
#include "TitleScreenReplayView.hpp"

int TitleScreen::ChangeCurrentScreen(int screen)
{
    previousScreen = currentScreen;
    currentScreen = screen;
    stateTimer = 0;
    phaseTimer = 0;
    currentScreenState = 0;
    screenFrameCounter = 0;
    return 0;
}
