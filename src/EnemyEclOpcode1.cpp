#include "EnemyEclExInstructions.hpp"
#include "SoundPlayer.hpp"
#include "EnemyManager.hpp"

void __fastcall EnemyEclExInstruction1(
    EnemyView *enemy, EnemyEclExInstructionView *instruction)
{
    enemy->manager->sideState->flagBits.bit0 =
            instruction->value10;

    enemy->manager->opposingSideState->flagBits.bit0 =
            instruction->value10;

    if (instruction->value10 != 0)
        g_SoundPlayer.PlaySoundByIdx(SOUND_TIME_STOP, 0);
}
