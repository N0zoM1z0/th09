# TH09 source and build ownership map

TH09 currently contains 133 `.cpp` files, 138 `.hpp` headers, and 38 `.inl`
fragments under [src/](../src/), plus whole-image startup glue in
[product/](../product/). During exact reconstruction, functions were grouped
into compiler carriers that preserve VC7.1 optimization and inlining context,
then consolidated in Phase 6 from 383 `.cpp` carriers down to 133 coherent
subsystem files without altering exact codegen or compiler profiles.

For runtime architecture, see [PROJECT_GUIDE.md](PROJECT_GUIDE.md). For
protocols and declarations, see [SEMANTIC_INDEX.md](SEMANTIC_INDEX.md).

## Authoritative selectors

| Question | Authoritative file / tool |
| --- | --- |
| Which `(source, profile)` compiles an exact function? | [config/match-units.toml](../config/match-units.toml) |
| Which functions are accepted as byte-exact? | [config/matches.csv](../config/matches.csv) |
| Which source-present functions remain non-exact? | [config/frontiers.toml](../config/frontiers.toml) (`scripts/check-frontier.py`) |
| How are carriers selected and linked for PI / playable builds? | [scripts/trial-link.py](../scripts/trial-link.py) and [config/product-link.toml](../config/product-link.toml) |
| Where are statically constructed C++ global singletons and PE resources built? | [product/ProductStaticInit.cpp](../product/ProductStaticInit.cpp) and [scripts/product-data.py](../scripts/product-data.py) (`0` generated data blocks; emits `ProductResources.res`) |

## Subsystem file families

| Subsystem | `.cpp` count | Primary entries | Notes |
| --- | ---: | --- | --- |
| Player & shots | 13 | [PlayerLifecycleView.hpp](../src/PlayerLifecycleView.hpp), [PlayerCore.cpp](../src/PlayerCore.cpp), [PlayerRuntime.cpp](../src/PlayerRuntime.cpp), [PlayerMovement.cpp](../src/PlayerMovement.cpp), [PlayerShots.cpp](../src/PlayerShots.cpp), [PlayerCollision.cpp](../src/PlayerCollision.cpp), [PlayerCallbacks.cpp](../src/PlayerCallbacks.cpp) | `PlayerMovement.cpp` hosts the single open non-exact frontier (`0x0041C170`, 4 masked byte diffs). |
| Supervisor & netplay | 11 | [Supervisor.hpp](../src/Supervisor.hpp), [SupervisorRuntime.cpp](../src/SupervisorRuntime.cpp), [SupervisorNetwork.cpp](../src/SupervisorNetwork.cpp), [SupervisorThreads.cpp](../src/SupervisorThreads.cpp), [SupervisorUpdate.cpp](../src/SupervisorUpdate.cpp), [SupervisorVersion.cpp](../src/SupervisorVersion.cpp) | `SupervisorVersion.cpp` is recompiled with `-DTH09_PLAYABLE` for playable links. |
| ANM | 11 | [AnmManager.hpp](../src/AnmManager.hpp), [AnmManagerDraw.cpp](../src/AnmManagerDraw.cpp), [AnmVmExecute.cpp](../src/AnmVmExecute.cpp), [AnmManagerLoad.cpp](../src/AnmManagerLoad.cpp), [AnmManagerRender.cpp](../src/AnmManagerRender.cpp) | `TitleDrawCallback.cpp` has explicit COMDAT precedence over `AnmManagerRuntime.cpp` for `SpriteHasTexture`. |
| Title screen | 8 | [TitleScreenReplayView.hpp](../src/TitleScreenReplayView.hpp), [TitleScreen.cpp](../src/TitleScreen.cpp), [TitleScreenScreens.cpp](../src/TitleScreenScreens.cpp), [TitleCalcCallback.cpp](../src/TitleCalcCallback.cpp), [TitleDrawCallback.cpp](../src/TitleDrawCallback.cpp) | Includes Options, KeyConfig, MusicRoom, ReplayMenu/Save, and ResultDraw. |
| Front HUD & dialogue | 6 | [FrontSide.hpp](../src/FrontSide.hpp), [FrontSide.cpp](../src/FrontSide.cpp), [FrontManager.cpp](../src/FrontManager.cpp), [FrontMessage.cpp](../src/FrontMessage.cpp), [FrontMessageUpdate.cpp](../src/FrontMessageUpdate.cpp) | `FrontMessageUpdate.cpp` implements the 24-opcode dialogue interpreter. |
| GameManager & config | 5 | [GameManager.cpp](../src/GameManager.cpp), [GameManagerSetup.cpp](../src/GameManagerSetup.cpp), [GameManagerSideState.hpp](../src/GameManagerSideState.hpp) | Owns the two playable `0x38`-byte side records (`GameManagerSide`) and gameplay setup thread. |
| AsciiManager & menus | 5 | [AsciiManager.hpp](../src/AsciiManager.hpp), [AsciiManager.cpp](../src/AsciiManager.cpp), [AsciiManagerMenu.cpp](../src/AsciiManagerMenu.cpp), [AsciiMenuState5Update.cpp](../src/AsciiMenuState5Update.cpp) | Pause/retry menus, boss markers, and score popups. |
| Enemy & schedule | 4 | [EnemyManager.hpp](../src/EnemyManager.hpp), [EnemyManager.cpp](../src/EnemyManager.cpp), [EnemyRuntime.cpp](../src/EnemyRuntime.cpp), [EnemyManagerLifecycle.cpp](../src/EnemyManagerLifecycle.cpp), [EnemyScheduleRuntimeAdvance.cpp](../src/EnemyScheduleRuntimeAdvance.cpp) | `EnemyManagerCore.inl` is lexically included by `EclManager.cpp`. |
| Bullets & Etama | 4 | [BulletManager.hpp](../src/BulletManager.hpp), [BulletManager.cpp](../src/BulletManager.cpp), [EtamaController.cpp](../src/EtamaController.cpp), [EtamaControllerDraw.cpp](../src/EtamaControllerDraw.cpp) | Bullet transform programs, laser updates, and 6-bucket rendering. |
| PBG archives | 4 | [PbgArchive.hpp](../src/PbgArchive.hpp), [PbgArchive.cpp](../src/PbgArchive.cpp), [PbgArchiveLoad.cpp](../src/PbgArchiveLoad.cpp), [PbgArchiveHelpers.cpp](../src/PbgArchiveHelpers.cpp), [PbgFile.cpp](../src/PbgFile.cpp) | `product/PbgArchiveCtor.cpp` supplies the folded D3DX8-matching constructor glue. |
| ExAttack | 3 | [ExAttackController.hpp](../src/ExAttackController.hpp), [ExAttackController.cpp](../src/ExAttackController.cpp), [ExAttackInitCallbacks.cpp](../src/ExAttackInitCallbacks.cpp), [ExAttackUpdateCallbacks.cpp](../src/ExAttackUpdateCallbacks.cpp) | Types 7/8/9/11/12/14/19/21/22 have lexical `.inl` fragments included by `EclManager.cpp`. |
| ECL core | 3 | [EclManager.cpp](../src/EclManager.cpp), [EclOperands.cpp](../src/EclOperands.cpp), [EclHelpers.cpp](../src/EclHelpers.cpp) | See below for `EclManager.cpp`'s lexical include protocol. |
| Effects | 3 | [EffectManager.hpp](../src/EffectManager.hpp), [EffectManager.cpp](../src/EffectManager.cpp), [EffectCallbacks.cpp](../src/EffectCallbacks.cpp), [EffectIds.hpp](../src/EffectIds.hpp) | Several ring/fan callback families are `.inl` fragments included by `EclManager.cpp`. |
| Background | 3 | [Background.hpp](../src/Background.hpp), [Background.cpp](../src/Background.cpp), [BackgroundRuntime.cpp](../src/BackgroundRuntime.cpp), [BackgroundStageScript.cpp](../src/BackgroundStageScript.cpp) | Stage `.std` camera/fog script and 3D quad rendering. |
| Chain, Sound, Replay, CardAttack, Score, Ending, MIDI, GameWindow, Controller, Utilities | 51 | [Chain.cpp](../src/Chain.cpp), [SoundPlayerProcessQueues.cpp](../src/SoundPlayerProcessQueues.cpp), [ReplayInput.cpp](../src/ReplayInput.cpp), [CardAttack.cpp](../src/CardAttack.cpp), [ScoreData.cpp](../src/ScoreData.cpp), [GameWindow.cpp](../src/GameWindow.cpp), [ControllerInput.cpp](../src/ControllerInput.cpp), [Ending.cpp](../src/Ending.cpp), [Midi.cpp](../src/Midi.cpp), [WinMain.cpp](../src/WinMain.cpp) | Core scheduler, DirectSound/MIDI audio, replay, spell cards, window/input, persistence, filesystem, math, and entry point. |

## Reading `EclManager.cpp` and `.inl` fragments

[EclManager.cpp](../src/EclManager.cpp) is a large shared VC7.1 carrier:

- Inside `EclManager::RunEcl`, it lexically includes six handler fragments
  (`EclRunControl.inl`, `EclRunMovement.inl`, `EclRunRemote.inl`,
  `EclRunBullet.inl`, `EclRunState.inl`, `EclRunLate.inl`) so all 187 opcodes
  share one stack frame, local variables, and jump labels.
- At the bottom of `EclManager.cpp`, it also includes `EclPostRuntime.inl`,
  `EnemyManagerCore.inl`, and selected `ExAttack*` / `Effect*` / `Player*`
  `.inl` fragments whose exact register allocation and inlining depend on
  co-visibility in the same VC7.1 translation unit.

Do **not** split these `.inl` files into standalone `.cpp` files during
cleanup without verifying every affected exact unit.

## Validation recipes

```bash
# Single source file exact replay
python3 -B scripts/replay-scoped-exact.py --source src/EclOperands.cpp

# Shared header impact check before editing
python3 -B scripts/replay-scoped-exact.py --changed-file src/Background.hpp --dry-run

# Whole-image PI rebuild and verification (after symbol/alias/layout changes)
python3 -B scripts/trial-link.py build
python3 -B scripts/product-data.py
python3 -B scripts/product-data.py --reverse
python3 -B scripts/trial-link.py link
python3 -B scripts/trial-link.py link --reverse
python3 -B scripts/verify-trial-layouts.py

# Fast public CI (includes ledgers, links, progress, source purity)
python3 -B scripts/ci.py
```
