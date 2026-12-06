#pragma once

struct Player;

// Shared lifecycle ABIs, checked against their target-bound implementations.
// Original source spelling and translation-unit ownership remain unproven.
Player *__fastcall PlayerRegisterChain(
    int playerType, int sideIndex, int selector);

void __fastcall PlayerRelease(Player *player);
