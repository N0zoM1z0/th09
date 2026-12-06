#include "Background.hpp"
#include "Chain.hpp"
#include <new>
#include <stdlib.h>
#include "AnmManager.hpp"
#include <stddef.h>

// --- Merged from src/BackgroundPendingStageLabel.cpp ---

void Background::ApplyPendingStageLabel()
{
    int pending = this->pendingStageLabel18;
    if (pending != 0)
    {
        RawStageInstr *instruction = this->stageScript;
        int index = 0;
        this->stageScriptInstructionIndex = 0;

        while (instruction->opcode != BACKGROUND_OPCODE_LABEL || pending != instruction->args[0])
        {
            if (instruction->frame == -1)
                return;
            ++instruction;
            ++index;
        }

        if (instruction->frame != -1)
        {
            this->stageScriptInstructionIndex = index + 1;
            this->stageScriptTimer = instruction->frame;
            this->pendingStageLabel18 = 0;
        }
    }
}

// --- Merged from src/BackgroundRelease.cpp ---

extern Chain g_Chain;

void __fastcall ReleaseSubsystem0(void *object)
{
    Background *background = static_cast<Background *>(object);
    if (background != NULL)
    {
        g_Chain.Cut(background->calcChain);
        g_Chain.Cut(background->drawHighChain);
        g_Chain.Cut(background->drawLowChain);
        operator delete(background);
    }
}

// --- Merged from src/BackgroundSpellStart.cpp ---

void Background::BeginSpellBackground()
{
    spellBackgroundState = 1;
    spellBackgroundFrame = 0;
}

// --- Merged from src/BackgroundUpdateStageObjectVms.cpp ---

struct BackgroundAnmVmActivityView
{
    unsigned char unknown000[0x220];
    void *currentInstruction220;
};
typedef char BackgroundAnmVmActivityAt220[
    (offsetof(BackgroundAnmVmActivityView, currentInstruction220) == 0x220)
        ? 1 : -1];

// The stage owns a file-backed object pointer table and an independently
// allocated 0x2A4-byte animation VM array. Opcode quad widths are signed
// 16-bit byte strides and original counters wrap as i386 DWORD words.
int Background::UpdateStageObjectVms()
{
    for (int objectIndex = 0;
         objectIndex < this->stageObjectCount;
         ++*reinterpret_cast<unsigned int *>(&objectIndex))
    {
        RawStageObject *object = *reinterpret_cast<RawStageObject **>(
            reinterpret_cast<unsigned int>(&this->stageObjects[0]) +
            static_cast<unsigned int>(objectIndex) * sizeof(this->stageObjects[0]));
        if ((object->flags & 1) != 0)
        {
            RawStageQuadBasic *quad = &object->firstQuad;
            int activeScriptCount = 0;
            if (quad->type >= 0)
            {
                do
                {
                    AnmVm *vm =
                        reinterpret_cast<AnmVm *>(
                            reinterpret_cast<unsigned int>(&this->stageObjectVms[0]) +
                            static_cast<unsigned int>(quad->vmIndex) *
                                sizeof(this->stageObjectVms[0]));
                    switch (quad->type)
                    {
                    case 0:
                        g_AnmManager->ExecuteScript(vm);
                        break;
                    case 1:
                        g_AnmManager->ExecuteScript(vm);
                        break;
                    default:
                        break;
                    }

                    if (reinterpret_cast<BackgroundAnmVmActivityView *>(vm)
                            ->currentInstruction220 != 0)
                    {
                        ++*reinterpret_cast<unsigned int *>(&activeScriptCount);
                    }

                    quad = reinterpret_cast<RawStageQuadBasic *>(
                        reinterpret_cast<unsigned int>(quad) +
                        static_cast<unsigned int>(static_cast<int>(quad->byteSize)));
                }
                while (quad->type >= 0);
            }

            if (activeScriptCount != 0)
                continue;
            object->flags &= ~1u;
        }
    }
    return 0;
}
