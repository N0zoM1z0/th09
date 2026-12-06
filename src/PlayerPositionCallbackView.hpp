#pragma once

struct PlayerPosition;
struct PlayerPositionCallbackView;

typedef int (__fastcall *PlayerPositionCallbackFn)(
    PlayerPositionCallbackView *player,
    PlayerPosition *position);

struct PlayerPositionCallbackView
{
    unsigned char unknown00000[0x30404];
    PlayerPositionCallbackFn callback30404;

    int InvokePositionCallback(PlayerPosition *position);
};
