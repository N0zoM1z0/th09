#include "ZunTimer.hpp"
#include "Supervisor.hpp"
#include <stddef.h>

// --- Merged from src/ZunTimer.cpp ---

typedef char ZunTimerCurrentAt08[
    (offsetof(ZunTimer, current) == 0x08) ? 1 : -1];

void ZunTimer::Initialize()
{
    this->current = 0;
    this->previous = -999999;
    this->subFrame = 0.0f;
}

void ZunTimer::SetCurrent(int value)
{
    this->current = value;
    this->subFrame = (float)value;
    this->previous = -999999;
}

void ZunTimer::operator=(int value)
{
    this->SetCurrent(value);
}

int ZunTimer::Tick()
{
    this->previous = this->current;
    g_Supervisor.TickTimer(&this->current, &this->subFrame);
    return this->current;
}

// Byte-compatible with the existing shared getter at 0x00435F00.
ZunTimer::operator int()
{
    return this->current;
}

ZunTimer::operator float()
{
    return this->subFrame;
}

void ZunTimer::operator++(int)
{
    this->Tick();
}

unsigned int ZunTimer::operator<=(int value)
{
    return this->current <= value;
}


void ZunTimer::Increment(float value)
{
    this->previous = this->current;
    if (g_Supervisor.framerateMultiplier > 0.99f)
        this->subFrame += value;
    else
        this->subFrame += g_Supervisor.framerateMultiplier * value;

    this->current = (int)this->subFrame;
    if ((g_Supervisor.volatileFlags & 0x20) != 0)
    {
        this->previous = -999999;
        this->subFrame += (float)this->current;
    }
}

void ZunTimer::Increment(int value)
{
    this->Increment((float)value);
}

void ZunTimer::Decrement(float value)
{
    this->Increment(-value);
}

void ZunTimer::Decrement(int value)
{
    // Retail i386 NEG wraps the signed argument as a native DWORD, including
    // INT_MIN, before the existing integer-to-float Increment overload.
    this->Increment(static_cast<int>(0u - static_cast<unsigned int>(value)));
}

void ZunTimer::operator+=(int value)
{
    this->Increment(value);
}

void ZunTimer::operator+=(float value)
{
    this->Increment(value);
}

void ZunTimer::operator-=(float value)
{
    this->Decrement(value);
}

void ZunTimer::operator--(int)
{
    this->Decrement(1);
}

int ZunTimer::operator%(int value)
{
    return this->current % value;
}

// --- Merged from src/ZunTimerHasTicked.cpp ---

int ZunTimer::HasTicked()
{
    return current != previous;
}

// --- Merged from src/ZunTimerSubtractInt.cpp ---

void ZunTimer::operator-=(int value)
{
    this->Decrement(value);
}
