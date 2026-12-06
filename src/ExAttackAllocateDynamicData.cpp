#include "ZunMemory.hpp"
#include "ExAttackController.hpp"

#include <string.h>

void ExAttackRecord::AllocateDynamicData(
    int vmCount, int extraBytes)
{
    this->vmCount = vmCount;
    extraBytes += vmCount * 0x2A4;
    dynamicData = g_ZunMemory.Alloc(
        extraBytes, "./system\\global.h");
    memset(dynamicData, 0, extraBytes);
    extraData =
        reinterpret_cast<unsigned char *>(dynamicData) + vmCount * 0x2A4;
}
