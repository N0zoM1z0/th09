# TH09 semantic and readability plan

Branch: `semantic/readability`
Policy: [SEMANTIC_RECONSTRUCTION.md](SEMANTIC_RECONSTRUCTION.md)
Baseline: `1,036 / 1,037` confirmed authored exact functions (`99.3714%`),
working position-independent Windows i386 trial links (`trial.exe`,
`trial-reversed.exe`, `trial-playable.exe`), verified Wine replays and Windows
playthrough.

## Baseline debt snapshot

Measured before Batch 1 via `scripts/report-semantic-debt.py` and workspace
inspection:

| Metric | Baseline | After Phases 1–5 | Final (Phases 1–6) | Notes |
| --- | ---: | ---: | ---: | --- |
| Source files in `src/` | 550 | 559 (383 `.cpp`) | **309 (133 `.cpp`)** | `-250` fragmented `.cpp` files (`-65.3%`) consolidated into clean subsystem carriers |
| Numeric `switch` cases | 717 | 110 | **110** | `-607` (`-84.7%`); 20 core protocol & state-machine files closed & CI-guarded |
| Numeric `PlaySound*` / `PlayMenuSound` literals | 147 (89 + 58) | 0 | **0** | Closed & CI-guarded (`SoundIdx` 0..53) |
| Numeric `SpawnEffect*` literals | 10 | 0 | **0** | Closed & CI-guarded (`Th09EffectId`) |
| Hex-offset-suffixed fields (`hex-offset-field`) | 7,354 | 7,354 | **2,605** | **`-4,749` (`-64.6%`)** across `Supervisor`, `GameManager`, `GameManagerSide`, `Player`, `FrontSide`, `Effect`, `Enemy`, `EnemyManager`, `EclManager`/`EclContext`, `Bullet`, and `ExAttack` |
| `*View` struct/class definitions | 362 | 253 | **192** | **`-170` (`-47.0%`)**; core domain classes canonicalized (`Player`, `GameManager`, `GameManagerSide`, `TitleScreen`, `ReplayManager`, `Enemy`, `EnemyManager`, `EclManager`) and `ExAttackRecord`/`Supervisor`/`GameManager` overlays retired |
| Link `/ALTERNATENAME` aliases | 139 | 45 | **37** | **`-102` (`-73.4%`)** aliases retired |
| `ProductData.asm` generated blocks | 479 | **0** | **0** | **`-479` (`-100%`)** — all retail `.rdata`/`.data`/`.bss` owned in natural C++ |
| `ProductData.asm` generated labels | 628 | **0** | **0** | **`-628` (`-100%`)** — `585/585` C++ data globals independently verified & moved in reversed layout |

## Phased execution plan

Each batch is committed cleanly with the `gemini-4-neon: ...` prefix after
passing its required exact/CI/layout checks.

### Phase 1: Infrastructure and planning

- [x] **1.1 Plan & policy:** add `docs/SEMANTIC_PLAN.md` and
  `docs/SEMANTIC_RECONSTRUCTION.md`.
- [x] **1.2 Semantic debt scanner:** add `scripts/report-semantic-debt.py`
  (read-only work selector modeled on TH08's scanner, tuned for TH09 views,
  numeric protocols, stable IDs, offset suffixes, and anonymous fields).

### Phase 2: Protocol and stable-ID closure (highest readability gain, zero ABI risk)

Close each observed numeric domain with explicit TH09-evidenced enums and verify
every affected TU with `scripts/replay-scoped-exact.py`:

- [x] **2.1 ECL operand selectors (`EclOperands.cpp`, 269 numeric cases):**
  define `Th09EclOperandId` in `src/EclOperandIds.hpp` for all `0x2710+`
  integer/float variable selectors and replace raw hex cases in
  `ResolveInt`, `ResolveIntLValue`, `ResolveFloatLValue`, and
  `EnemyView::ResolveFloat`.
- [x] **2.2 Background stage-script & camera protocols (`BackgroundStageScript.cpp`, 51 numeric cases):**
  define `BackgroundStageOpcode`, `BackgroundInterpolationMode`, and
  `BackgroundCameraMotionMode` in `src/Background.hpp` and replace numeric
  `switch` cases and raw mode checks in `BackgroundStageScript.cpp`,
  `BackgroundPendingStageLabel.cpp`, and `Background.cpp`.
- [x] **2.3 FrontMessage dialogue script protocol (`FrontMessageUpdate.cpp`, 24 numeric cases):**
  define `FrontMessageOpcode` in `src/FrontMessageTableView.hpp` from
  TH09-observed handlers and replace raw opcode numbers in
  `FrontMessageUpdate.cpp`.
- [x] **2.4 Stable audio IDs (`SoundIds.hpp` / `SoundPlayer.hpp`, 147 numeric calls):**
  inventoried TH09 `g_SfxList[39]` (`0x004A2130`) and `g_SoundBufferIdxVol[54]`
  (`0x004A1F80`), defined `SoundIdx` (`0..53`) in `src/SoundIds.hpp`, and
  replaced all numeric `PlaySoundByIdx`, `PlaySoundPositionedByIdx`, and
  `PlayMenuSound` literals across 23 files (`207/207` exact units replayed).
- [x] **2.5 Enemy timeline, Etama draw, Supervisor, Title & Effect protocols:**
  named `EnemyTimelineOpcode` (`EnemyScheduleRuntimeAdvance.cpp`),
  `SupervisorState` (`SupervisorStates.hpp`), `TitleScreenId` /
  `TitleMatchSubmode` (`TitleScreenStates.hpp`), `BulletRenderState`
  (`EtamaControllerDraw.cpp`), and `Th09EffectId` (`EffectIds.hpp`, 10/10 fixed
  `SpawnEffect*` calls across 8 files).
- [x] **2.6 Semantic protocol CI guard:** added
  `scripts/check-semantic-protocols.py` and `tests/test_check_semantic_protocols.py`
  and wired the guard into `scripts/ci.py`.

### Phase 3: Core `*View` consolidation, `/ALTERNATENAME` reduction & field cleanup

Consolidate redundant layout views onto canonical owners in bounded batches,
preserving exact VC7.1 bytes and verifying PI layouts after symbol changes:

- [x] **3.1 ExAttack duplicate view & alias reduction (first wave):**
  replaced `ExAttack*InterruptView`, `ExAttackType*AllocateView`,
  `ExAttackType*SideLookupView`, `ExAttackType*SideView`,
  `ExAttackType*AnmOwner`, `ExAttackType*GameManagerView`,
  `ExAttackType*PlayerView`, and `ExAttackType7BulletDescriptorStorage` across
  15 files with canonical `AnmVm`, `ExAttackRecordRuntimeView`,
  `AsciiGameManagerView`, `PlayerLifecycleView`, and
  `BulletSpawnDescriptorCtorView`; retired **46 `*View` structs** and
  **32 `/ALTERNATENAME` aliases** (`139 -> 107`), verified with scoped exact
  replay + full normal/reversed/playable PI links (`verify-trial-layouts.py`).
- [x] **3.1b Shared descriptor, Supervisor, Replay, Title & Player view consolidation:**
  consolidated all remaining 8 `BulletSpawnDescriptor` views (`ExAttackUpdateType{8Type9,11Type12,15,20,21,25,26}`, `BulletAdvanceTransformProgram`), `SupervisorStartup`/`SupervisorDeletedCallback`/`SupervisorDrawLoading`/`SupervisorCalculateFps`/`SupervisorDrawMain`/`SupervisorVersion`, `GameWindowRender`, `TitleScreenFactoryView` (`AnmVm` + `ReplayDataView`), `ReplayStageDispatch`, `EnemyManagerRelease`, `PlayerLifecycle`, and `PlayerAddedState` onto canonical `AnmManager`, `AnmLoaded`, `AnmVm`, `AsciiManager`, `AsciiGameManagerView`, `PbgArchive`, `MidiOutput`, `SoundPlayer`, `ReplayManagerView`, `RngRuntimeView`, `TextHelper`, and `SupervisorThreadStartView`; retired **20 more `*View` definitions**, **41 `/ALTERNATENAME` aliases** (`107 -> 66`), and **10 duplicate `ProductData.asm` labels** (`624 -> 614`), verified with scoped exact replay (`128/128` exact units) + full normal/reversed/playable PI links (`verify-trial-layouts.py`).
- [x] **3.2 `SupervisorAudio`, `Player`/`Enemy` reward, `Effect` fixed-slot, `Title`, `Replay` & math helper alias closure:**
  canonicalized `SupervisorAudio` (`MidiOutput`, `MidiPlaybackPathView`, `AsciiGameManagerView`, `Supervisor`), `PlayerDeath`/`PlayerRuntime` (`ConfigureState3Effect13/14/15`, `CreateCircleType1/4`; retired `PlayerState4OpsView.hpp`), `PlayerShotSpawnCallbacks`/`6` (`EffectManager::SpawnEffectInFixedSlot`, `EffectFixedSlotManagerView::GetFixedSlotEffect`), `EnemyManagerUpdate`/`EnemyManagerRelease`/`EclPostRuntime` (`PlayerOwnerStateView`, `PlayerLifecycleView`, `PlayerPositionCallbackView`, `EnemyEclManagerReleaseView`), `TitleScreenRegister`/`TitleScreen` (`TitleScreenView::AddedCallback`/`DeletedCallback`, `RngRuntimeView::GetRandomU32`, `InputView::IsPressedScrolling`), `ReplayInput` (`SupervisorVersionView::CheckVersion`), `AnmManagerDraw3D`/`EnemyManagerDraw` (`AnmProjectionAbs`), and `PlayerDamage` (`RotatePlayerCollisionVector`); retired **29 more `/ALTERNATENAME` aliases** (`66 -> 37`, `-73.4%` from baseline) and **2 more `ProductData.asm` labels** (`614 -> 612`), verified with scoped exact replay + `check-frontier.py player-movement` + full normal/reversed/playable PI links (`verify-trial-layouts.py`).
- [x] **3.3 Secondary menu, difficulty, direction & movement state-machine closure:**
  extracted TH09-local menu help strings (`g_TitleOptionsHelpText @ 0x4A1DDC`, `g_TitleKeyConfigHelpText @ 0x4A1E04`, `g_TitleHelpText @ 0x4A1E3C`) from `resources/th09.exe`; added `src/GameDifficulty.hpp` (`GameDifficulty`), `src/PlayerDirection.hpp` (`PlayerMoveDirection`), and extended `src/TitleScreenStates.hpp` (`TitleStartMenuItem`, `TitleOptionsScreenState`/`MenuItem`, `TitleKeyConfigScreenState`/`MenuItem`); named `EnemyPostEclMovementMode`/`Easing`/`HorizontalFacing` (`EclPostRuntime.inl`), `PlayerRewardTailType` (`PlayerRuntime.cpp`), and `AsciiRetryMenuState` (`AsciiManagerMenu.cpp`); eliminated **111 numeric `switch` cases** (`297 -> 186`, `-74.1%` from baseline) across 9 files and extended `scripts/check-semantic-protocols.py` to guard all 9 files in CI (`139/139` exact units replayed + `player-movement` frontier OK).
- [x] **3.4a `TitleScreen`, `AsciiMenuState5`, `PlayerOwnerStateReward`, `SampleNetworkInput` & `AnmManagerRuntime` state-machine closure:**
  extended `TitleScreenStates.hpp` (`TitleRegistrationContext`, `TitleSubscreenState`, `TitleReplayMenuState`, `TitleReplaySaveState`) and named `AsciiGameOverMenuState`, `InputDeviceMode`, `AnmDrawMode`, and `GameDifficulty` dispatches across all 5 files, eliminating **76 more numeric `switch` cases** (`186 -> 110`, `-84.7%` from baseline) and guarding all 5 files in `scripts/check-semantic-protocols.py` (`51/51` exact units replayed).
- [x] **3.4b Shared `*View` overlay deduplication:**
  deduplicated 43 copy-pasted `*View` definitions (and 9 duplicate `ExAttackInitAnmOwner` structs) across 33 files onto single canonical headers (`ExAttackRecordRuntimeView.hpp` for 9 `ExAttackInitType*.cpp` files, `AsciiInputView.hpp`, `SupervisorDrawMainViews.hpp`, `PlayerPositionCallbackView.hpp`, `EffectManager.hpp`, `EnemyEclRawFileView.hpp`, `Midi.hpp`, `AnmManager.hpp`, `SoundPlayer.hpp`, `Supervisor.hpp`, and `AnmCameraProjectionViews.hpp` for `BackgroundRender.cpp`); reduced `*View` definitions `299 -> 256` (`-106` from baseline) and anonymous identifiers `848 -> 807` (`-106` from baseline) with zero symbol changes (`34` compiler jobs, `154/154` exact units, `69,214` bytes replayed 100% exact).

### Phase 4: Maintainer navigation documentation

Modeled on TH08's `readability/maintainer-navigation` pass:

- [x] **4.1 `docs/PROJECT_GUIDE.md`:** engine frame loop (Mermaid diagram),
  dual-side PvP architecture (P1/P2 + shared EffectManager), ECL/ANM/Replay
  overview, and glossary.
- [x] **4.2 `docs/SOURCE_MAP.md`:** map the 383 `.cpp` files and `.inl`
  lexical fragments by subsystem, compiler profile, and verification command.
- [x] **4.3 `docs/SEMANTIC_INDEX.md` & resource/storage contracts:**
  subsystem index plus TH09 ANM resource namespaces and Effect/ExAttack storage
  contracts.
- [x] **4.4 Streamline `README.md`:** link the new navigation and semantic docs
  cleanly and verify with `scripts/validate-docs.py`.

### Phase 5: Native C++ global data ownership closure (matching TH08)

Baseline verified at `aa659141`: full PI builds (`trial.exe`, `trial-reversed.exe`,
`trial-playable.exe`, `385/385` carriers), `verify-trial-layouts.py` green
(`1,085/1,085` code units moved, `611/612` data labels moved), and 300-frame
Wine replay (`demorpy0.rpy`) bit-for-bit identical between retail and
`trial-playable.exe`.

Current `build/product/ProductData.asm` inventory: `479` blocks / `612` labels
(`0x4002d` bytes):
- `CONST` (`.rdata`): `364` blocks (`8,397` B) — `128` named blocks + `236` anonymous `th09_rdata_*` strings referenced by `_DATA` pointer tables
- `_DATA` (`.data`): `64` blocks (`13,372` B) — `44` single-label tables + `6` multi-label tables + `14` `g_OpponentLists` sub-arrays
- `_BSS` (`.bss`): `51` blocks (`240,420` B) — `35` standalone globals + `11` small 2–3 label pairs + `5` multi-label owner objects (`g_GameManager`, `g_Supervisor`, `g_ReplayInputStates`, `g_PlayStatsRecord`, `g_GameWindow`)

Goal: migrate all `479` blocks / `612` labels into natural C++ definitions so
`ProductData.asm` reaches `0` blocks / `0` labels while keeping `1,036 / 1,037`
exact codegen, `player-movement` frontier unchanged, and full PI + Wine replay
verification green.

- [x] **5.1 Single-label `_DATA` tables & string-pointer tables:**
  migrated 32 standalone `_DATA` tables (2,822 bytes, 153 string pointers) across
  18 owning `.cpp` files (`PlayerGameplayState`, `EndingAddedCallback`,
  `BulletManager`, `ExAttackAddedCallback`, `Background`, `GameManagerSelectOpponent`,
  `FrontSide`, `PlayerRuntime`, `TitleScreenRegister`, `TitleScreenResultDraw`,
  `TitleScreenMusicRoom`, `TitleScreenOptions`, `TitleScreenKeyConfig`, `PbgFile`,
  `TextHelper`, `SoundPlayerProcessQueues`, `SupervisorAudio`, `FrontMessageLoad`),
  retiring **172 blocks & 172 labels** from `ProductData.asm` (`479 -> 307` blocks,
  `612 -> 440` labels, `552 -> 399` data relocations); verified `176/176` exact
  units, bit-for-bit retail parity on all 32 tables + 153 strings across both
  `trial.exe` and `trial-reversed.exe`, `verify-trial-layouts.py`, and `ci.py`.
- [x] **5.2 Callback/template `_DATA` tables, multi-label `_DATA` tables & `g_OpponentLists`:**
  migrated all remaining 32 `_DATA` tables (`g_CardAttackCallbackRows`, `g_EffectTemplates`,
  `g_ExAttackTemplates`, all 7 `g_PlayerCallback*` / `g_PlayerShot*Callbacks` tables,
  `g_PlayerPatternConfigs` + `PlayerPatternConfig.hpp`, `g_PlayerResourcePaths[16][6]`,
  `g_OpponentEntries[17]`, `g_OpponentLists[14]` + all 14 static opponent arrays,
  `g_OpponentParameterTable[225]`, `g_BulletSpriteOffsetSmall[16]`,
  `FileSystem::g_DecryptParams` + `g_CryptSignature`, and `g_TitleFadeReleaseEffect`),
  retiring all 6 multi-label `_DATA` aliases and all 14 `th09_data_*` / 96 `th09_rdata_*`
  blocks; **`_DATA` in `ProductData.asm` is now `0` blocks (`0` data relocations)**
  (`307 -> 179` blocks, `440 -> 304` labels); verified `73/73` exact units,
  bit-for-bit retail parity across `trial.exe` and `trial-reversed.exe`,
  `verify-trial-layouts.py`, and `ci.py`.
- [x] **5.3 Named `CONST` (`.rdata`) strings & lookup tables:**
  migrated all remaining `128` named `CONST` blocks (`119` Shift-JIS/ASCII error,
  D3D capability, config, network, ANM & sound strings, `5` read-only lookup
  arrays `g_PlayerPatternFlags`/`g_PlayerPatternAlternates`/`g_PbgFileSeekModes`/
  `g_AnmTextureFormats`/`g_AnmTextureBytesPerPixel`, `g_KeyboardDeviceGuid`, and
  4 Win32 SDK GUIDs resolved directly from Platform SDK `uuid.lib`) across 21
  owning `.cpp` files; **`CONST` and `_DATA` in `ProductData.asm` are both `0`
  blocks** (`179 -> 51` blocks, `304 -> 175` labels — only `_BSS` remains);
  verified `97/97` exact units, bit-for-bit retail byte parity across `trial.exe`
  and `trial-reversed.exe`, `verify-trial-layouts.py`, and `ci.py`.
- [x] **5.4 Standalone `_BSS` globals & small 2–3 label `_BSS` pairs:**
  migrated 24 standalone POD `_BSS` globals and unified all 9 small POD `_BSS`
  pairs (`g_ReplayRng` retiring `g_Rng`, `g_LastNameRecord` retiring `g_ReplayName`,
  `g_TitleScoreRecord` retiring `g_ReplayPlayTimeText`, `g_TitleScoreTable`
  retiring `g_TitleNameTable`, `g_AnmRenderQuad` retiring `VertexTex1DiffuseXyzrhwLoadView`,
  `FileSystem::g_ResolvedPath`/`g_ExecutableDirectory`, `g_ScreenEffectCounter`
  retiring `g_SetupStatus`, `g_TitleScreen` retiring `g_TitleScreenFactory`, and
  `g_SoundPlayerBgmValue` retiring `g_FrontDynamicSprite`), dropping `ProductData.asm`
  to **18 blocks / 132 labels** (`-96.2%` of original blocks); verified `339/339`
  exact units (`141,918` bytes, `7,158` relocations), `verify-trial-layouts.py`,
  and `ci.py`.
- [x] **5.5 Multi-label `_BSS` owner objects (`g_AsciiManager`, `g_GameWindow`, `g_PlayStatsRecord`, `g_ReplayInputStates`, `g_Supervisor`, `g_GameManager`):**
  retired **100% of interior-offset global aliases** across `src/` in three verified
  batches:
  - **5.5a (`b86807fc`):** defined `PlayStatsRecordView g_PlayStatsRecord` in
    `src/ScoreData.cpp` and retired all interior aliases of `g_AsciiManager`
    (`g_DeletedScratch`), `g_GameWindow` (5), `g_PlayStatsRecord` (7), and
    `g_ReplayInputStates` (8) (`141/141` exact units replayed, `18 -> 17` blocks,
    `132 -> 110` labels).
  - **5.5b1 (`5c3048e3`):** retired all `26` interior aliases of `g_Supervisor`
    across 23 files (`200/200` exact units, `100,747` bytes).
  - **5.5b2 (`527105af`):** retired all `59` interior aliases of `g_GameManager`
    across 50 files (`251/251` exact units, `113,828` bytes), dropping
    `ProductData.asm` to **17 base-only blocks / 25 labels** with **zero**
    interior-offset aliases anywhere in `src/`.
- [x] **5.6 Final native C++ global ownership closure & Wine replay parity:**
  defined `AsciiGameManagerView g_GameManager` in `src/GameManagerSetup.cpp`
  (`11/11` exact units) and replaced the placement-`new` / manual `Destroy*` glue
  in `product/ProductStaticInit.cpp` with all `16` remaining statically
  constructed C++ global object definitions in exact retail `.CRT$XCU`
  construction and `atexit()` teardown order; **`ProductData.asm` reached `0`
  blocks / `0` labels / `0` bytes (`100%` native C++ code and data ownership)**.
  Updated `scripts/verify-trial-layouts.py` to enforce the exact `19`-entry
  `.CRT$XCU` order, `9`-entry `atexit()` teardown order, and full C++ global
  relocation checks (`585/585` C++ data globals moved, `1,085/1,085` code units
  moved, `14,274` `HIGHLOW` relocations verified across `0x00400000` and
  `0x00600000` bases for both `trial.exe` and `trial-reversed.exe`). Verified
  300-frame Wine replay (`demorpy0.rpy`) bit-for-bit identical across `retail`,
  `trial-playable.exe`, and `trial-reversed-playable.exe` (SHA-256
  `034da159b7bc1001124e50124f2c869b8131854e49282ae294544c03bcb38ac8`,
  `diagnosticComplete: true`, `errors: []`), `player-movement` frontier unchanged
  (`4` recorded bytes), and `scripts/ci.py --full` (`101/101` unit tests OK).

### Phase 6: Core struct de-offsetting, `*View` canonicalization, and `.cpp` consolidation

Completed on `semantic/readability` to bring TH09's domain types, field
readability, and translation-unit structure into alignment with TH08's semantic
standard while preserving `1,036 / 1,037` exact authored functions, unchanged
`player-movement` frontier, `0`-block `ProductData.asm`, full PI layouts, and
Wine replay parity:

- [x] **6.1 `Supervisor` and `GameManager` field de-offsetting (`5c772a2c`):**
  removed hex-offset suffixes and collapsed redundant same-type union aliases
  across `Supervisor.hpp`, `GameManagerSideState.hpp`,
  `GameManagerRuntimeView.hpp`, `GameManagerResetView.hpp`, and
  `GameManagerSetupView.hpp` (194 files, `-1,538` hex-offset usages; `1,084/1,084`
  units exact).
- [x] **6.2 `Player`, `FrontSide`, and `Effect` field de-offsetting (`9ec68685`):**
  de-offsetted `PlayerLifecycleView.hpp`, `FrontSide.hpp`, and `EffectManager.hpp`
  (104 files, `-1,194` hex-offset usages; `399/399` affected units exact and
  `player-movement` frontier unchanged).
- [x] **6.3 `Enemy`, `EnemyManager`, `EclManager`/`EclOpcodes`, `Bullet`, and `ExAttack` field de-offsetting (`c978a507`):**
  de-offsetted `EnemyManager.hpp`, `EnemyAttachedEffectStateView.hpp`,
  `EnemyEclRawFileView.hpp`, `EclOpcodes.hpp`, `BulletManager.hpp`, and
  `ExAttackRecordRuntimeView.hpp` (108 files, `-1,996` hex-offset usages;
  `313/313` affected units exact).
- [x] **6.4 Core `*View` class canonicalization & overlay retirement (`45d1b80a`, `b8353b01`, `081f0b5f`):**
  renamed 39 core `*View` types to canonical names (`Player`, `GameManager`,
  `GameManagerSide`, `TitleScreen`, `ReplayManager`, `Enemy`, `EnemyManager`,
  `EclManager`, `PlayerShot`, `PlayerOption`, `EclContext`, etc.), retired
  `Supervisor`/`GameManager`/`TitleScreen` link-alias overlays, and unified
  `ExAttackRecord` and `ExAttackController` (`*View` defs `253 -> 192`,
  `/ALTERNATENAME` aliases `45 -> 37`).
- [x] **6.5 Subsystem `.cpp` consolidation (`49fe6880`, `2a5964e7`, `a164efa0`, `1ba86c08`, `c99eec82`):**
  consolidated fragmented same-profile `.cpp` carriers across `ExAttack`
  (`43 -> 3`), `Player` (`59 -> 13`), `Supervisor` (`51 -> 11`), `Front`
  (`24 -> 6`), `Enemy` (`23 -> 4`), `Anm` (`24 -> 11`), `Ascii` (`14 -> 5`),
  `Effect` (`13 -> 3`), `Title` (`12 -> 8`), `Bullet`/`Etama` (`15 -> 4`),
  `GameWindow` (`8 -> 1`), `Pbg` (`8 -> 4`), `Background` (`7 -> 3`), `Replay`
  (`7 -> 2`), `CardAttack` (`6 -> 2`), `Chain` (`6 -> 4`), `Controller`
  (`4 -> 1`), `Score` (`4 -> 2`), `ZunTimer` (`4 -> 2`), `TextHelper` (`3 -> 2`),
  `ZunMemory` (`2 -> 1`), and `Ecl` (`4 -> 3`), reducing `src/*.cpp` from **`383`
  to `133`** (`-250` files, `-65.3%`) and eliminating the remaining `Effect`
  profile deviations (`135` unified carriers).
- [x] **6.6 Full whole-image PI, Wine replay parity, and CI verification:**
  verified all `1,084/1,084` exact units (`0` failures), all `8` PI/playable
  links (`trial.exe`, `trial-reversed.exe`, `0x400000`, `0x600000`,
  `trial-playable.exe`, `trial-reversed-playable.exe`, `37` link aliases, `0`
  `ProductData.asm` blocks/labels, `14,274` `HIGHLOW` relocations, `6,616`
  disjoint-base operands), `player-movement` frontier (`1900/1900`, `4` recorded
  diffs), 300-frame Wine replay parity (`78165.rpy`, `trace.csv` SHA-256
  `715e8f33915d684a8f21e077bcb45173b0e01e1caa48e8c3381a2708f42fdcd6` bit-for-bit
  identical across `retail`, `trial-playable.exe`, and
  `trial-reversed-playable.exe`), and `scripts/ci.py --full`.
