#include "FrontSide.hpp"

#include <stddef.h>

typedef char FrontSideNativeAuxTransitionFields[
    (offsetof(FrontSide, aux) +
     offsetof(FrontSideAuxView, unknown554) == 0xABCC &&
     offsetof(FrontSide, transitionTimer) == 0xABD0) ? 1 : -1];

void FrontSide::BeginAuxTransition()
{
    aux.unknown554 = 1;
    transitionTimer = 0;
}
