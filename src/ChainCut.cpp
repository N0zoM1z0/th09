#include "Chain.hpp"
#include "Supervisor.hpp"
#include "ZunMemory.hpp"
#include "SupervisorThreadStartView.hpp"
#include <new>

// --- Merged from src/ChainCut.cpp ---

void Chain::Cut(ChainElem *toRemove)
{
    g_Supervisor.EnterCriticalSectionWrapper(0);
    CutImpl(toRemove);
    g_Supervisor.LeaveCriticalSectionWrapper(0);
}

void Chain::CutImpl(ChainElem *toRemove)
{
    if (toRemove == NULL)
        return;

    ChainElem *current = &this->calcChain;
    while (current != NULL)
    {
        if (current == toRemove)
            goto destroy_elem;
        current = current->next;
    }

    current = &this->drawChain;
    while (current != NULL)
    {
        if (current == toRemove)
            goto destroy_elem;
        current = current->next;
    }
    return;

destroy_elem:
    if (toRemove->prev != NULL)
    {
        toRemove->callback = NULL;
        toRemove->prev->next = toRemove->next;
        if (toRemove->next != NULL)
            toRemove->next->prev = toRemove->prev;
        toRemove->prev = NULL;
        toRemove->next = NULL;

        if (toRemove->isHeapAllocated)
        {
            g_Supervisor.LeaveCriticalSectionWrapper(0);
            delete toRemove;
            g_Supervisor.EnterCriticalSectionWrapper(0);
        }
        else if (toRemove->deletedCallback != NULL)
        {
            ChainLifetimeCallback callback = toRemove->deletedCallback;
            toRemove->deletedCallback = NULL;
            g_Supervisor.LeaveCriticalSectionWrapper(0);
            callback(toRemove->arg);
            g_Supervisor.EnterCriticalSectionWrapper(0);
        }
    }
}

// --- Merged from src/ChainRelease.cpp ---

// The release routines are methods of the same actual 0x40-byte Chain
// allocation that owns the calc/draw roots and exact Cut callbacks.
void Chain::ReleaseSingleChain(ChainElem *root)
{
    // The target separates raw allocation from ChainElem construction.
    ChainElem releaseSnapshotHead;
    ChainElem *releaseSnapshotCursor;
    ChainElem *current;
    ChainElem *nextSnapshotEntry;

    releaseSnapshotCursor = new ChainElem();
    releaseSnapshotCursor = static_cast<ChainElem *>(g_ZunMemory.AddToRegistry(
        releaseSnapshotCursor, sizeof(ChainElem), "funcChainInf"));
    releaseSnapshotHead.next = releaseSnapshotCursor;

    current = root;
    while (current != NULL)
    {
        releaseSnapshotCursor->releaseTarget = current;
        nextSnapshotEntry = new ChainElem();
        releaseSnapshotCursor->next = static_cast<ChainElem *>(
            g_ZunMemory.AddToRegistry(nextSnapshotEntry, sizeof(ChainElem),
                                      "funcChainInf"));
        releaseSnapshotCursor = releaseSnapshotCursor->next;
        current = current->next;
    }

    current = &releaseSnapshotHead;
    do
    {
        this->Cut(current->releaseTarget);
        current = current->next;
    }
    while (current != NULL);

    releaseSnapshotCursor = releaseSnapshotHead.next;
    if (releaseSnapshotCursor != NULL)
    {
        do
        {
            nextSnapshotEntry = releaseSnapshotCursor->next;
            delete releaseSnapshotCursor;
            releaseSnapshotCursor = nextSnapshotEntry;
        }
        while (releaseSnapshotCursor != NULL);
    }
}

void Chain::Release()
{
    static_cast<SupervisorThreadStartView *>(&g_Supervisor)->ThreadClose();
    ReleaseSingleChain(&calcChain);
    ReleaseSingleChain(&drawChain);
}
