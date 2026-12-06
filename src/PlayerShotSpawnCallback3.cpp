#include "PlayerShotInitializeView.hpp"
struct PlayerShotSpawn3DescriptorView
{
    short scheduleValue00;
    unsigned char unknown02[0x36];
};

// Preserve the original shot callback parameter's ABI spelling.  Its
// physical +0x43C..+0x448 velocity fields are PlayerShot's
// native Float3, already used by movement and the exact update callback.
struct PlayerShotSpawn3ShotView;
typedef char PlayerShotSpawn3NativeVelocityAt43C[
    (offsetof(PlayerShot, velocity) == 0x43C) ? 1 : -1];

// Keep the recorded function-pointer ABI symbol; its receiver is the real
// Player, not an independent 0x1CE4-byte player model.
struct PlayerShotSpawn3PlayerView;

int __fastcall PlayerShotSpawnCallbackType3(
    PlayerShotSpawn3PlayerView *player,
    PlayerShotSpawn3ShotView *shot,
    int value,
    PlayerShotSpawn3DescriptorView *entry)
{
    if (value == entry->scheduleValue00)
    {
        reinterpret_cast<Player *>(player)->InitializeShot(
            reinterpret_cast<PlayerShot *>(shot),
            reinterpret_cast<PlayerShtDescriptor *>(entry));
        PlayerShot *nativeShot =
            reinterpret_cast<PlayerShot *>(shot);
        nativeShot->velocity.x = 0.0f;
        nativeShot->velocity.y = -24.0f;
        Player *lifecycle =
            reinterpret_cast<Player *>(player);
        lifecycle->movement.speedMultiplier1 = 0.5f;
        lifecycle->movement.speedMultiplier0 = 0.5f;
        return 1;
    }

    return 0;
}
