#include "ExAttackController.hpp"
#include "AsciiManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "AnmManager.hpp"
#include "ZunMemory.hpp"

#include <stddef.h>

extern ZunMemory g_ZunMemory;

int ExAttackController::OnUpdate(ExAttackController *controller)
{
    ExAttackRecord *record = controller->records;

    if ((g_GameManager.flags & 0x1800u) == 0 &&
        (g_GameManager.sides[0].flags & 1u) == 0)
    {
        controller->drawTails[0] = 0;
        controller->drawTails[1] = 0;
        controller->drawTails[2] = 0;
        controller->drawHeads[0] = 0;
        controller->drawHeads[1] = 0;
        controller->drawHeads[2] = 0;
        controller->activeCounts[1] = 0;
        controller->activeCounts[0] = 0;

        int remaining = 256;
        do
        {
            if (record->active)
            {
                if (record->updateCallback(record))
                {
                    if (record->releaseCallback != 0)
                        record->releaseCallback(record);

                    if (record->dynamicData != 0)
                    {
                        g_ZunMemory.Free(record->dynamicData);
                        record->dynamicData = 0;
                    }
                    record->active = 0;
                }
                else
                {
                    int vmIndex = 0;
                    if (record->vmCount > 0)
                    {
                        int vmOffset = 0;
                        do
                        {
                            g_AnmManager->ExecuteScript(
                                reinterpret_cast<AnmVm *>(
                                    reinterpret_cast<unsigned char *>(
                                        record->dynamicData) + vmOffset));
                            ++vmIndex;
                            vmOffset += sizeof(AnmVm);
                        }
                        while (vmIndex < record->vmCount);
                    }

                    if (controller->drawTails[record->drawListIndex] != 0)
                    {
                        controller->drawTails[record->drawListIndex]->next =
                            record;
                    }
                    else
                    {
                        controller->drawHeads[record->drawListIndex] = record;
                    }

                    ++controller->activeCounts[record->side];
                    controller->drawTails[record->drawListIndex] = record;
                    record->next = 0;
                    record->timer++;
                }
            }

            ++record;
            --remaining;
        }
        while (remaining != 0);
    }

    return 1;
}
