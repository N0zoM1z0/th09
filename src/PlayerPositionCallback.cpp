#include "PlayerLifecycleView.hpp"
#include "PlayerPositionCallbackView.hpp"

int PlayerPositionCallbackView::InvokePositionCallback(
    PlayerPosition *position)
{
    return callback30404(this, position);
}
