# 東方花映塚 ～ Phantasmagoria of Flower View

> [!NOTE]
> The [Windows x86 reconstruction preview](https://github.com/N0zoM1z0/th09/releases)
> uses data files from your own Japanese TH09 v1.50a installation.
> [Play on Windows](#play-on-windows) covers both the preview release and source builds.
> The playthrough below uses the local P1 invincibility practice launcher
> (`Practice TH09.cmd`, with Stage 9 Round 1 retaining normal damage).

Agent workflow: follow the highest-priority requirements in [AGENTS.md](AGENTS.md). Use affected exact checks and searchable Markdown knowledge; ordinary notes do not require full CI or replay.

A function-by-function C++ reconstruction of the original Japanese **Touhou 9:
Phantasmagoria of Flower View** v1.50a executable, rebuilt with the original
VC7.1 compiler (`13.10.3077`). A function counts as exact only when its
complete comparison extent — code bytes, switch tables, literal data, and all
relocations — cold-builds byte-identical to the original.

<!-- TODO: Replace VIDEO_ID once the YouTube upload finishes -->
<!--
<p align="center">
  <a href="https://www.youtube.com/watch?v=VIDEO_ID">
    <img src="https://i.ytimg.com/vi/VIDEO_ID/maxresdefault.jpg" width="640" alt="Watch Sakuya's TH09 Lunatic Story Mode clear on YouTube">
  </a>
</p>
-->

▶ **YouTube playthrough (upload in progress — link coming soon)** · Sakuya Izayoi · Full Story Mode (Stages 1–9) · Lunatic · Local P1 invincibility practice launcher enabled

<p align="center">
  <img
    src="resources/title-screen.png"
    width="640"
    alt="Original Japanese TH09 1.50a title screen">
</p>

<p align="center">
  <img src="resources/progress.svg" alt="TH09 reconstruction progress">
</p>

## Play on Windows

### Run the preview

Download the Windows x86 ZIP from
[Releases](https://github.com/N0zoM1z0/th09/releases) and extract it to a
writable folder, such as `C:\Games\th09-reconstruct`. Copy `th09.dat` and
`thbgm.dat` from your Japanese full-version v1.50a installation into that
folder (on the same NTFS volume, you can hard-link them instead of copying).

- Run **`Play TH09.cmd`** for normal gameplay with the original damage rules.
- Run **`Practice TH09.cmd`** to start via `th09-practice.exe` with local P1
  invincibility enabled (P2, replay, attract, and network modes retain original
  hit logic; in Story Mode Stage 9 Round 1, normal damage applies until the
  round counter advances so the finale can progress normally).

Keep `th09.cfg`, `score.dat`, and `replay/` when updating an existing folder.
To verify the downloaded archive, open PowerShell in the download folder and
compare the hash below with `SHA256SUMS.txt`:

```powershell
Get-FileHash -Algorithm SHA256 .\th09-reconstruction-preview-windows-x86-2026.12.06.zip
```

You can also verify the adjacent playable binary before launching practice mode
with `.\th09-practice.exe --check`.

### Build from source

#### 1. Prepare the Japanese v1.50a game

Install the Japanese full version and apply ZUN's official v1.50a update if
needed ([official 1.50a release post](https://kourindou.exblog.jp/1327589/)).
The commands below use `C:\Games\TH09-original` as the example path.

| File | Used for |
| --- | --- |
| `th09.exe` | Original Japanese v1.50a executable. The build verifies its SHA-256 and extracts only the two PE resources (`ProductResources.res`). |
| `th09.dat` | Game resources for the playable build. |
| `thbgm.dat` | Music archive for the playable build. |

#### 2. Set up the build environment

Build in an x86-64 Ubuntu 24.04 WSL 2 terminal and run the result directly on
Windows. Keep the clone inside the WSL filesystem (for example under `~/src`).
If WSL is new to your machine, install Ubuntu 24.04 from an administrator
PowerShell and restart if prompted
([Microsoft WSL setup](https://learn.microsoft.com/en-us/windows/wsl/install)):

```powershell
wsl --install -d Ubuntu-24.04
```

In Ubuntu, install Git, Python 3, and 32-bit-capable Wine, then clone this
repository:

```bash
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install git python3 wine wine32:i386

mkdir -p ~/src
cd ~/src
git clone https://github.com/N0zoM1z0/th09.git
cd th09
```

Provide VC7.1 build 3077 (`13.10.3077`) and the matching Win32/DirectX 8 SDK
files using the pinned revision in [config/tools.lock.toml](config/tools.lock.toml):

```bash
git clone https://github.com/archaic-msvc/msvc710.git .tools/msvc710
git -C .tools/msvc710 checkout --detach 2932d76fe417b0bc49010b26d4be2e5b743cc4be
```

Attach the shared Wine launcher using
[the one-time standalone Wine setup](docs/SHARED_TOOLS.md#wine-setup-for-a-standalone-build).
An existing Factory-provisioned checkout can use its configured Wine prefix.

#### 3. Verify the target and build

Run these commands from the checkout in WSL. Adjust the original path to match
your installation:

```bash
original='/mnt/c/Games/TH09-original'
cp -- "$original/th09.exe" resources/th09.exe
python3 -B scripts/verify-target.py
python3 -B scripts/trial-link.py build
python3 -B scripts/product-data.py
python3 -B scripts/trial-link.py link --playable
```

This builds `build/link-probe/trial-playable.exe` (which uses the archive
version whitelist so reconstructed replays and stock data load cleanly) along
with `trial-playable.map`. All global `.rdata`, `.data`, and `.bss` storage is
compiled natively from C++ (`ProductData.asm` emits `0` data blocks and `0`
labels); `scripts/product-data.py` extracts only the PE resources from
`resources/th09.exe`.

To also run the position-independence layout checks (`trial.exe` vs
`trial-reversed.exe`), see
[Whole-image link and position independence](docs/RE_HANDOFF.md#whole-image-link-and-position-independence).

#### 4. Stage the executable and start the game

From the same WSL terminal, copy the data files, playable binary, and launcher
into a separate writable Windows folder. Keep `th09.cfg`, `score.dat`, and
`replay/` when updating an existing folder:

```bash
game='/mnt/c/Games/th09-reconstruct'
mkdir -p "$game"
cp -- "$original"/{th09.dat,thbgm.dat} "$game/"
cp -- build/link-probe/trial-playable.exe "$game/th09-reconstructed.exe"
cp -- "scripts/windows/Play TH09.cmd" "$game/"
```

Open the folder in Windows Explorer and run `Play TH09.cmd` (or run
`.\th09-reconstructed.exe` from PowerShell).

The optional local practice launcher
([scripts/windows/practice-launcher.cpp](scripts/windows/practice-launcher.cpp))
pins a reviewed executable's SHA-256 and `.map` addresses. See
[Windows playtesting](docs/RE_HANDOFF.md#windows-playtesting) for its VC7.1
compile command and windowed `th09.cfg` notes.

## Exact target

Place your own legal copy at the ignored canonical path `resources/th09.exe`.
Repository tools use that path by default (`TH09_TARGET_PATH` is only for
deliberate local overrides). Original executables, game data, analysis
databases, decompiler output, and downloaded tools are private and never
committed.

| Property | Required value |
| --- | --- |
| Version | original Japanese 1.50a |
| Size | `685,056` bytes |
| SHA-256 | `10350095bcf95edb59e03bee9849a2dc8a7714b4927ad5909c569c550fce6822` |
| MD5 | `cf634df46e05552e104fa97a971aaac0` |
| Image base | `0x00400000` |
| Entry point | `0x0047D45F` |

The pinned [thcrap version database](https://github.com/thpatch/thcrap-tsa/blob/f08b582ce57bce800955dd371fc9a68dbad5b324/base_tsa/versions.js)
classifies this exact SHA-256 and size as `th09`, `v1.50a`, `(original)`.

## Status and checks

Live ledger-derived counts and exact bytes are in
[docs/PROGRESS.md](docs/PROGRESS.md):

- **Exact codegen:** `1,084 / 1,084` canonical exact units pass cold VC7.1
  comparison (`1,036 / 1,037` authored functions exact); the single open
  non-exact frontier is `Player::UpdateMovementAndOptions` (`0x0041C170`, 4
  masked byte differences in `1,900` bytes).
- **Native data & position independence:** All `585` C++ global objects and all
  `1,085` tracked code units move cleanly between normal, reversed, `0x400000`,
  and `0x600000` links (`0` `ProductData.asm` blocks/labels, `37` remaining
  `/ALTERNATENAME` aliases for folded bodies and same-address views).
- **Runtime parity:** Playable normal and reversed links match retail
  bit-for-bit across 300-frame Wine replay traces (`demorpy0.rpy` and public
  Extra/Lunatic fixtures). Remaining whole-product work (such as native
  DirectPlay hosting and the 4-byte `player-movement` frontier) is tracked in
  [docs/RE_HANDOFF.md](docs/RE_HANDOFF.md).

Read-only preflight and CI checks:

```bash
python3 -B scripts/verify-target.py
python3 -B scripts/validate-tracking.py --require-target
python3 -B scripts/report-reconstruction-status.py
python3 -B scripts/ci.py            # fast checks (also run by GitHub Actions)
python3 -B scripts/ci.py --full     # adds the tooling unit test suite
```

## Documentation map

- [AGENTS.md](AGENTS.md) — session, evidence, retention, and checkpoint rules.
- [docs/RE_HANDOFF.md](docs/RE_HANDOFF.md) — active restart guide, PI build commands, Windows playtesting, and the `player-movement` frontier.
- [docs/PROJECT_GUIDE.md](docs/PROJECT_GUIDE.md) — engine frame loop, dual-side PvP architecture, and glossary.
- [docs/SOURCE_MAP.md](docs/SOURCE_MAP.md) — subsystem file map (`133` `.cpp` carriers), `.inl` include protocol, and validation recipes.
- [docs/SEMANTIC_INDEX.md](docs/SEMANTIC_INDEX.md) — subsystem declarations, recovered protocols, and storage contracts.
- [docs/SEMANTIC_RECONSTRUCTION.md](docs/SEMANTIC_RECONSTRUCTION.md) and [docs/SEMANTIC_PLAN.md](docs/SEMANTIC_PLAN.md) — semantic/readability policy and completed roadmap.
- [docs/KNOWLEDGE_BASE.md](docs/KNOWLEDGE_BASE.md) — verified findings, C2 compiler notes, and failed approaches.
- [docs/RE_WORKFLOW.md](docs/RE_WORKFLOW.md), [docs/ORACLES.md](docs/ORACLES.md), and [docs/TH09_SCOPED_EXACT_REPLAY.md](docs/TH09_SCOPED_EXACT_REPLAY.md) — bounded reconstruction loop and acceptance policy.
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/TOOLS.md](docs/TOOLS.md), and [docs/SHARED_TOOLS.md](docs/SHARED_TOOLS.md) — observed layout, Ghidra runner, and standalone Wine setup.
- [docs/PROGRESS.md](docs/PROGRESS.md) — generated ledger totals (`scripts/progress.py`).
- [config/match-units.toml](config/match-units.toml), [config/matches.csv](config/matches.csv), [config/frontiers.toml](config/frontiers.toml), and [config/build.toml](config/build.toml) — canonical build and exactness manifests.

## Contribute

This reconstruction was built with AI coding agents. There is still room to
improve runtime testing, DirectPlay netplay coverage, recovered semantics, and
future portability. Contributions and feedback are welcome:

- **Testing and bug reports.** Try different characters, routes, difficulties,
  Match/Extra/Story modes, replays, and score/config flows.
  [Report bugs](https://github.com/N0zoM1z0/th09/issues/new) with your release
  or commit, OS, reproduction steps, and expected versus actual behavior
  (replays or screenshots help).
- **Semantics and readable code.** Improve remaining field/helper names, types,
  and comments while keeping affected exact units and PI layout checks green.
- **Exact frontier and netplay.** Help close the 4-byte `player-movement`
  focus-load frontier (`0x0041C170`) or test native two-PC DirectPlay hosting.

## Credits

### Original game

**ZUN / 上海アリス幻樂団 (Team Shanghai Alice)** created Touhou Project and
the original *Phantasmagoria of Flower View* (TH09) game, characters, artwork,
and music ([Team Shanghai Alice](https://www16.big.or.jp/~zun/)). The original
game files and assets belong to their creator.

### Reconstruction, references, and testing

- **N0zoM1z0** maintains the reconstruction and supplied the Japanese v1.50a
  reference installation, Windows playtesting, and Sakuya Lunatic Story Mode
  playthrough recording. AI coding agents assisted with source recovery,
  tooling, and verification
  ([repository history](https://github.com/N0zoM1z0/th09/commits/main/)).
- **[Cirno-Labs/th09](https://github.com/Cirno-Labs/th09)** provided reference
  implementations adapted into selected maintained source functions. File-level
  attribution and the pinned upstream revision are in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **nmlgc and the ReC98 contributors** provided the position-independence
  definition used here. **TH08**, **TH075**, **TH04**, and **TH095** supplied
  whole-function matching, semantic/readability standards, VC7.1 comparison
  tooling, and documentation templates
  ([ReC98](https://github.com/nmlgc/ReC98) ·
  [TH08](https://github.com/N0zoM1z0/th08) ·
  [TH075](https://github.com/N0zoM1z0/th075) ·
  [TH04](https://github.com/N0zoM1z0/th04) ·
  [TH095](https://github.com/N0zoM1z0/th095)).
- **[thcrap / thcrap-tsa](https://github.com/thpatch/thcrap-tsa)** provided the
  pinned version hash database for TH09 v1.50a.
- **[Silent Selene](https://www.silentselene.net/)** and the replay authors
  provided public Extra and Lunatic replays used to verify runtime parity
  against the original Japanese executable.
- **[X.Org Xvfb](https://www.x.org/releases/current/doc/man/man1/Xvfb.1.xhtml)**
  provided the isolated display for automated Wine replay comparisons.

### Toolchain

- **Microsoft** provided Visual C++ 7.1 (`13.10.3077`), the Win32 Platform SDK,
  and the DirectX 8 libraries used by the Windows x86 build. Thanks to the
  **archaic-msvc** contributors for preserving the pinned toolchain
  ([msvc710](https://github.com/archaic-msvc/msvc710)).
- **[Wine](https://www.winehq.org/)** runs the compiler, linker, and headless
  replay checks on Linux. **[Touhou Reconstruction Factory](https://github.com/N0zoM1z0/touhou-reconstruction-factory)**
  supplies the shared runtime launcher and keeps each game's Wine prefix and
  analyzer project isolated ([SHARED_TOOLS.md](docs/SHARED_TOOLS.md)).
- **[Ghidra](https://github.com/NationalSecurityAgency/ghidra)**,
  **[Eclipse Temurin](https://adoptium.net/temurin/)**,
  **[Capstone](https://www.capstone-engine.org/)**, and
  **[Python](https://www.python.org/)** support headless binary analysis, Java
  hosting, x86 disassembly, and build/verification tooling.

## License

Original project code and documentation retain their [MIT license](LICENSE).
Code adapted from Cirno-Labs/th09 is [GPL-3.0-only](LICENSES/GPL-3.0-only.txt),
so the combined reconstructed program is distributed under GPL-3.0-only.
These licenses do not cover the original game or its assets.
