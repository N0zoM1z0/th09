#include "PlayerLifecycleView.hpp"
#include "PlayerSpawnFrameView.hpp"

// The SHT format stores spawn callbacks as encoded function-pointer words.
// Narrow the native descriptor's void * only at the actual callback site.
typedef int (__fastcall *PlayerSpawnCallback)(
    Player *player,
    PlayerShot *shot,
    int value,
    PlayerShtDescriptor *entry);

void __fastcall Player::SpawnShots(int value, int powerLevel)
{
    // The loader's native SHT power-level descriptor array and Player's
    // native shot records are the same objects used by update/draw.
    // The loader provides a variable-count native 0x08-byte SHT power
    // table (the declared C++ wire view only projects its first record).
    PlayerShtDescriptor *entry =
        reinterpret_cast<const PlayerShtPowerLevel *>(
            reinterpret_cast<unsigned int>(&primaryShtFile->shotPowerLevels[0]) +
            static_cast<unsigned int>(powerLevel) * sizeof(primaryShtFile->shotPowerLevels[0])
        )->descriptors;
    PlayerShot *shot = shots;
    int result;

    // The scanned 0x484-byte slots are the Player's actual 128-shot array;
    // do not give the shot producer an unrelated capacity constant.
    for (int i = 0; i < static_cast<int>(sizeof(shots) / sizeof(shots[0]));
         i = static_cast<int>(static_cast<unsigned int>(i) + 1u),
         shot = reinterpret_cast<PlayerShot *>(
             reinterpret_cast<unsigned int>(shot) + sizeof(*shot)))
    {
        if (shot->state != 0)
            continue;

processEntry:
        if (entry->spawnCallback != 0)
            result = reinterpret_cast<PlayerSpawnCallback>(entry->spawnCallback)(this, shot, value, entry);
        else
            result = reinterpret_cast<PlayerSpawnFrameView *>(this)
                ->SpawnShotWhenFrameMatches(
                    reinterpret_cast<PlayerShotInitShotView *>(shot), value,
                    reinterpret_cast<PlayerShotInitDescriptorView *>(entry));

        if (result == 1)
        {
            shot->vm.flagsWord |= 0x2000u;
            shot->state = 1;
            shot->descriptor = entry;
            shot->updateCallback = reinterpret_cast<PlayerShotUpdateCallback>(entry->updateCallback);
            shot->drawCallback = reinterpret_cast<PlayerShotDrawCallback>(entry->drawCallback);
            shot->collisionCallback = entry->collisionCallback;
        }

        // Each file-backed SHT spawn descriptor is a genuine 0x38-byte
        // record; advance the live pointer with original i386 DWORD wrap.
        entry = reinterpret_cast<PlayerShtDescriptor *>(
            reinterpret_cast<unsigned int>(entry) + sizeof(*entry));
        if (entry->fireInterval < 0)
            return;
        if (result == 0)
            goto processEntry;
    }
}
