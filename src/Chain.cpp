#include "Chain.hpp"
#include "Supervisor.hpp"

// --- Merged from src/Chain.cpp ---

ChainElem::ChainElem() throw()
{
    this->prev = NULL;
    this->next = NULL;
    this->callback = NULL;
    this->releaseTarget = this;
    this->addedCallback = NULL;
    this->deletedCallback = NULL;
    this->priority = 0;
    this->isHeapAllocated = false;
}

ChainElem::~ChainElem()
{
    if (this->deletedCallback != NULL)
        this->deletedCallback(this->arg);

    this->prev = NULL;
    this->next = NULL;
    this->callback = NULL;
    this->addedCallback = NULL;
    this->deletedCallback = NULL;
}

Chain::Chain()
{
}

Chain::~Chain()
{
}

int Chain::AddToCalcChain(ChainElem *elem, int priority)
{
    ChainElem *current = &this->calcChain;
    int result = 0;

    if (elem->addedCallback != NULL)
    {
        result = elem->addedCallback(elem->arg);
        elem->addedCallback = NULL;
    }

    g_Supervisor.EnterCriticalSectionWrapper(0);
    elem->priority = priority;
    while (current->next != NULL)
    {
        if (current->priority > priority)
            break;
        current = current->next;
    }

    if (current->priority > priority)
    {
        elem->next = current;
        elem->prev = current->prev;
        if (elem->prev != NULL)
            elem->prev->next = elem;
        current->prev = elem;
    }
    else
    {
        elem->next = NULL;
        elem->prev = current;
        current->next = elem;
    }

    g_Supervisor.LeaveCriticalSectionWrapper(0);
    return result;
}

int Chain::AddToDrawChain(ChainElem *elem, int priority)
{
    ChainElem *current = &this->drawChain;
    int result = 0;

    if (elem->addedCallback != NULL)
    {
        result = elem->addedCallback(elem->arg);
        elem->addedCallback = NULL;
    }

    g_Supervisor.EnterCriticalSectionWrapper(0);
    elem->priority = priority;
    while (current->next != NULL)
    {
        if (current->priority > priority)
            break;
        current = current->next;
    }

    if (current->priority > priority)
    {
        elem->next = current;
        elem->prev = current->prev;
        if (elem->prev != NULL)
            elem->prev->next = elem;
        current->prev = elem;
    }
    else
    {
        elem->next = NULL;
        elem->prev = current;
        current->next = elem;
    }

    g_Supervisor.LeaveCriticalSectionWrapper(0);
    return result;
}

// --- Merged from src/ChainRun.cpp ---

int Chain::RunCalcChain()
{
    ChainElem *tmp;
    ChainElem *current;
    int updatedCount;
    ChainCallbackResult result;

    g_Supervisor.EnterCriticalSectionWrapper(0);

restart_from_first_job:
    updatedCount = 0;
    current = &this->calcChain;
    while (current != NULL)
    {
        if (current->callback != NULL)
        {
execute_again:
            g_Supervisor.LeaveCriticalSectionWrapper(0);
            result = (ChainCallbackResult)current->callback(current->arg);
            g_Supervisor.EnterCriticalSectionWrapper(0);
            switch (result)
            {
            case CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB:
                tmp = current;
                current = current->next;
                CutImpl(tmp);
                updatedCount++;
                continue;
            case CHAIN_CALLBACK_RESULT_EXECUTE_AGAIN:
                goto execute_again;
            case CHAIN_CALLBACK_RESULT_EXIT_GAME_SUCCESS:
                updatedCount = 0;
                goto loop_exit;
            case CHAIN_CALLBACK_RESULT_BREAK:
                updatedCount = 1;
                goto loop_exit;
            case CHAIN_CALLBACK_RESULT_EXIT_GAME_ERROR:
                updatedCount = -1;
                goto loop_exit;
            case CHAIN_CALLBACK_RESULT_RESTART_FROM_FIRST_JOB:
                goto restart_from_first_job;
            default:
                break;
            }
            updatedCount++;
        }
        current = current->next;
    }

loop_exit:
    g_Supervisor.LeaveCriticalSectionWrapper(0);
    return updatedCount;
}

int Chain::RunDrawChain()
{
    ChainElem *tmp;
    ChainElem *current;
    int updatedCount;
    ChainCallbackResult result;

    updatedCount = 0;
    current = &this->drawChain;
    g_Supervisor.EnterCriticalSectionWrapper(0);
    while (current != NULL)
    {
        if (current->callback != NULL)
        {
execute_again:
            g_Supervisor.LeaveCriticalSectionWrapper(0);
            result = (ChainCallbackResult)current->callback(current->arg);
            g_Supervisor.EnterCriticalSectionWrapper(0);
            switch (result)
            {
            case CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB:
                tmp = current;
                current = current->next;
                CutImpl(tmp);
                updatedCount++;
                continue;
            case CHAIN_CALLBACK_RESULT_EXECUTE_AGAIN:
                goto execute_again;
            case CHAIN_CALLBACK_RESULT_EXIT_GAME_SUCCESS:
                updatedCount = 0;
                goto loop_exit;
            case CHAIN_CALLBACK_RESULT_BREAK:
                updatedCount = 1;
                goto loop_exit;
            case CHAIN_CALLBACK_RESULT_EXIT_GAME_ERROR:
                updatedCount = -1;
                goto loop_exit;
            default:
                break;
            }
            updatedCount++;
        }
        current = current->next;
    }

loop_exit:
    g_Supervisor.LeaveCriticalSectionWrapper(0);
    return updatedCount;
}
