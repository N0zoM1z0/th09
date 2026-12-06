#include "ExAttackController.hpp"
#include "GameManagerRuntimeView.hpp"

GameManagerSide *ExAttackRecord::GetSideState()
{
    // Retail scales the signed side DWORD by the real GameManager
    // 0x38-byte side record stride, without a C++ array-bounds check.
    return reinterpret_cast<GameManagerSide *>(
        reinterpret_cast<unsigned int>(&g_GameManager.sides[0]) +
        static_cast<unsigned int>(side) * sizeof(g_GameManager.sides[0]));
}
