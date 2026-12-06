#include "PlayerShotInitializeView.hpp"
#include "AnmManager.hpp"
#include "SoundPlayer.hpp"

#include <math.h>

void __fastcall PlayerLifecycleView::InitializeShot(
    PlayerShotCtorView *shot,
    PlayerShtDescriptorView *entry)
{
    PlayerLifecycleView &nativePlayer = *this;
    PlayerShotCtorView &nativeShot = *shot;
    PlayerShtDescriptorView &nativeEntry = *entry;
    if (nativeEntry.sourceOptionIndex == 0)
        nativeShot.position = nativePlayer.position;
    else
        reinterpret_cast<Float3 &>(nativeShot.position) =
            nativePlayer.optionStates[nativeEntry.sourceOptionIndex - 1].position;

    // The original conversion is retained; its result points at the x
    // member of the genuine shot Float3, not a stand-alone float array.
    Float3 *position = reinterpret_cast<Float3 *>(
        reinterpret_cast<Float3 &>(nativeShot.position).operator float *());
    position->x += nativeEntry.positionOffsetX;
    float &positionY = position->y;
    positionY += nativeEntry.positionOffsetY;
    position->z = 0.495f;

    nativeShot.hitbox.x = nativeEntry.hitboxX;
    nativeShot.hitbox.y = nativeEntry.hitboxY;
    nativeShot.hitbox.z = 1.0f;

    nativeShot.angle = nativeEntry.angle;
    nativeShot.speed = nativeEntry.speed;
    nativeShot.velocity.x = cosf(nativeEntry.angle) * nativeEntry.speed;
    nativeShot.velocity.y = sinf(nativeEntry.angle) * nativeEntry.speed;

    nativeShot.timer = 0;
    nativeShot.mode = 0;
    nativeShot.shotType = nativeEntry.shotType;
    nativeShot.damage = nativeEntry.damage;
    nativeShot.animationIndex = nativeEntry.animationIndex;

    if (nativeEntry.soundIndex >= 0)
        g_SoundPlayer.PlaySoundPositionedByIdx(
            nativeEntry.soundIndex, nativePlayer.position.x);

    nativePlayer.header.anmFile->SetAndExecuteScriptIdx(
        reinterpret_cast<AnmVm *>(shot), nativeEntry.animationIndex + 5);
    nativeShot.tintFlag = 0;
}
