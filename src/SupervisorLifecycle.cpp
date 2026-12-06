#include "Supervisor.hpp"

#include <string.h>

Supervisor::Supervisor()
{
    memset(this, 0, sizeof(*this));
    this->volatileFlags |= 0x140;
}
