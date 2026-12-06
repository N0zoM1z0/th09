#include "ExAttackController.hpp"
#include "AsciiManager.hpp"
#include "AsciiGameManagerView.hpp"
#include "AnmManager.hpp"
#include "Supervisor.hpp"

#include <stddef.h>

typedef char ExAttackNativeVmTypeAndStride[
    (offsetof(ExAttackRecord, vms) == 0x1C &&
     offsetof(AnmVmBase, type) == 0x1FC &&
     sizeof(AnmVm) == 0x2A4) ? 1 : -1];

// ExAttack draw callbacks traverse the genuine contiguous AnmVm array.
// Each VM member remains read independently in the original draw order.

int ExAttackController::OnDraw0(ExAttackController *controller)
{
    int side = 0;
    ExAttackRecord **head = controller->draw0Heads;

    do
    {
        g_Supervisor.ConfigureScreenViewport(side);

        ExAttackRecord *record = *head;
        while (record != 0)
        {
            int vmIndex = 0;
            if (record->vmCount > 0)
            {
                do
                {
                    if (record->vms[vmIndex].type != 0)
                    {
                        record->vms[vmIndex].SetZRotation(record->rotation);
                    }

                    record->vms[vmIndex].pos.x =
                        g_GameManager.TransformPopupX(
                            record->vms[vmIndex].pos2.x +
                            record->position.x);
                    record->vms[vmIndex].pos.y =
                        g_GameManager.TransformPopupY(
                            record->vms[vmIndex].pos2.y +
                            record->position.y);
                    record->vms[vmIndex].pos.z = 0.06f;
                    g_AnmManager->Draw2D(
                        &record->vms[vmIndex]);

                    ++vmIndex;
                }
                while (vmIndex < record->vmCount);
            }

            if (record->drawCallback != 0)
                record->drawCallback(record);
            record = record->next;
        }

        ++side;
        ++head;
    }
    while (side < 2);

    return 1;
}

int ExAttackController::OnDraw1(ExAttackController *controller)
{
    g_Supervisor.ConfigureScreenViewport(2);

    ExAttackRecord *record = controller->draw1Head;
    while (record != 0)
    {
        int vmIndex = 0;
        if (record->vmCount > 0)
        {
            do
            {
                if (record->vms[vmIndex].type != 0)
                {
                    record->vms[vmIndex].SetZRotation(record->rotation);
                }

                record->vms[vmIndex].pos.x =
                    record->vms[vmIndex].pos2.x +
                    record->position.x;
                record->vms[vmIndex].pos.y =
                    record->vms[vmIndex].pos2.y +
                    record->position.y;
                record->vms[vmIndex].pos.z = 0.06f;
                g_AnmManager->Draw2D(
                    &record->vms[vmIndex]);

                ++vmIndex;
            }
            while (vmIndex < record->vmCount);
        }

        if (record->drawCallback != 0)
            record->drawCallback(record);
        record = record->next;
    }

    return 1;
}
