#include "AsciiManager.hpp"
#include "PlayerLifecycleView.hpp"

#include <stddef.h>

typedef char Float3PointerStartsAtObject[(offsetof(Float3, x) == 0) ? 1 : -1];
typedef char PlayerPositionPointerStartsAtObject[
    (offsetof(PlayerPosition, x) == 0) ? 1 : -1];

// These existing logical interfaces share a physical identity body in TH09.
// Complete byte equality does not identify the original class or the origin
// of that folded body, which remains unknown in the tracking ledger.
Float3::operator float *()
{
    return &x;
}

PlayerPosition::operator float *()
{
    return &x;
}


// These empty native constructors share the target's three-byte
// mov eax, ecx; ret body with the existing pointer-conversion leaves.
// Their original explicit-vs-implicit authorship remains unproved.
PlayerVector3::PlayerVector3()
{
}

PlayerCollisionQueryRecord::PlayerCollisionQueryRecord()
{
}
