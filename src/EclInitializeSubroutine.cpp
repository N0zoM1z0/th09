#include "EclRunState.inl"

// The relocated runtime subroutine table uses native 32-bit pointer
// addresses even when a script supplies an extreme signed short index.
int EnemyEclManagerView::InitializeSubroutine(
    Th09EclContextView *context, short subroutineId)
{
    if (subroutineId >= 0)
    {
        context->currentInstruction =
            *reinterpret_cast<Th09EclRawInstructionHeaderView *const *>(
                reinterpret_cast<unsigned int>(subroutineTable) +
                static_cast<unsigned int>(static_cast<int>(subroutineId)) *
                sizeof(subroutineTable[0]));
        context->time = 0;
        context->secondaryTime = 0;
        context->subroutineId = subroutineId;
        context->selectedManager = this;
    }
    return 0;
}
