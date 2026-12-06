#include "ExAttackController.hpp"
#include "ZunMemory.hpp"

extern ZunMemory g_ZunMemory;

int __fastcall ExAttackReleaseCallbackType4(ExAttackRecord *record)
{
    if (record->extraData != 0)
        g_ZunMemory.Free(record->extraData);
    record->extraData = 0;
    return 0;
}
