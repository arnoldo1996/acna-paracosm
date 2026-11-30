# ACNA PARACOSM

**Hybrid synthesis, sampling, resynthesis and intelligent sub-bass.**
Phase 0 implementation of the ACNA PARACOSM development guide.

> Let the upper frequencies mutate. Let the sub-bass understand what they are trying to become.

![ACNA PARACOSM Phase 0 interface](docs/screenshots/cosmos.png)

*Phase 0 editor render — graphite/indigo surfaces, cyan→violet accents and per-section colours. Full gallery: [docs/UI_Gallery.md](docs/UI_Gallery.md); design tokens: [docs/Palette.md](docs/Palette.md).*

---

## What this is

This repository is the first working slice of ACNA PARACOSM: a JUCE/VST3 hybrid bass
instrument built around a recursive sound-design loop.

```
GENERATE  ->  CAPTURE  ->  TRANSFORM  ->  RECONSTRUCT  ->  PLAY AGAIN
 ABYSS         HARVEST       SHARD          RECONSTRUCT      ABYSS table
 FRACTURE                    PHANTOM
 SUBCORE
```

The upper engines can become unstable. SUBCORE stays musical because it receives pitch
from a central event/pitch bus instead of guessing the fundamental from audio.

**Phase 0 scope implemented here**

| Area | Implemented |
|---|---|
| GENESIS | ABYSS (16-frame wavetable/spectral morph, fold, SVF), FRACTURE (2-op FM, feedback, wavefold), MUTANT (5-oscillator analogue stack, sync, ring, drive), PARASITE (dual feedback/resonator network), VOID (digital noise, bit depth, downsample, XOR pulse), SUBCORE (Sine, Triangle, Rounded, Harmonic, Reese, Impact) |
| REGENESIS | HARVEST preallocated capture (Engine/Bus/Master taps), DISSECT slice/reorder/stretch, SHARD granular playback, PHANTOM spectral freeze, REBIRTH resampled generation layer with four recallable slots, RECONSTRUCT multi-frame wavetable extraction |
| MATRIX | Editable validated audio/FM graph with per-engine inputs, one-block inter-engine sends, delayed feedback and graph editor |
| MUTATION | LFO, per-voice ADSR, MSEG, smoothed random; parameter destinations |
| MIDI/MPE | Sustain CC64, pitch-bend RPN, per-channel pitch bend, pressure and timbre |
| Workflow | Undo/redo buttons and Ctrl/Cmd+Z, factory presets, patch files + sidecar material, crossbreed |
| Quality | Off/2×/4× master oversampling with host latency reporting; live CPU meter |
| FX | Drive, compressor, stereo width, output gain, soft limiter |
| State | Versioned patch state, DNA hash, deterministic parameter restore, material metadata |
| Presets | Eight factory patches in a preset bar, crossbreed and `.paracosm` patch save/load |
| MIDI | Sustain CC64 and pitch-bend RPN range; CPU load shown in the header |
| UI | Cosmos, Engines, Matrix, Regenesis, Mutation, Subcore and DNA views |
| Tests | EventBus, PitchBus, wavetable, graph validation, envelopes, SUBCORE, capture, granular, spectral freeze, reconstruction, modulation, state, voice manager and end-to-end plugin/editor smoke tests |

Not in this build (deliberately deferred): external audio input, audio-derived pitch
tracking, per-note MPE envelopes and DAW-by-DAW validation.

---

## Install (Windows)

The ready-to-run installer is:

```
dist\ACNA_PARACOSM_v0.1.0_Setup.exe
```

It installs the VST3 bundle to `C:\Program Files\Common Files\VST3\ACNA PARACOSM.vst3`,
the standalone to `C:\Program Files\ACNA Audio\ACNA PARACOSM`, and adds Start-menu and
uninstall entries. It requires administrator rights.

A portable alternative is:

```
dist\ACNA_PARACOSM_v0.1.0_Portable.zip
```

The installer is currently unsigned, so Windows SmartScreen may show a warning.

Build the installer from source with:

```powershell
./scripts/build-installer.ps1
```

---

## Build from source

Requirements:

- Windows 10/11, Visual Studio 2022 (Desktop C++ workload) or Build Tools
- CMake 3.22+
- JUCE 8.0.9 at `external/JUCE` (the repo was set up with a shallow clone)
- macOS support is present in the build files but has not been validated in this environment

JUCE is vendored locally, not committed:

```powershell
git clone --depth 1 --branch 8.0.9 https://github.com/juce-framework/JUCE.git external/JUCE
```

Configure and build:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target ParacosmTests --parallel 8
cmake --build build --config Release --target ACNA_PARACOSM_VST3 ACNA_PARACOSM_Standalone --parallel 8
```

Or use the scripts:

```powershell
./scripts/build.ps1
./scripts/test.ps1
```

Outputs:

```
build/ACNA_PARACOSM_artefacts/Release/VST3/ACNA PARACOSM.vst3
build/ACNA_PARACOSM_artefacts/Release/Standalone/ACNA PARACOSM.exe
build/ParacosmTests_artefacts/Release/ParacosmTests.exe
build/ParacosmPluginLoadTest_artefacts/Release/ParacosmPluginLoadTest.exe
dist/ACNA_PARACOSM_v0.1.0_Setup.exe
dist/ACNA_PARACOSM_v0.1.0_Portable.zip
```

Install the VST3 by copying `ACNA PARACOSM.vst3` into your VST3 folder, for example:

```
C:\Program Files\Common Files\VST3\
```

or run `./scripts/install-vst3.ps1` from an elevated shell.

---

## Quick start

1. Launch the standalone or load the VST3 in a host.
2. Play notes. The default patch is ABYSS + FRACTURE + SUBCORE. In **ENGINES**, the
   internal tabs expose MUTANT, PARASITE and VOID; raise their Levels to bring them in.
3. Open **REGENESIS**, choose a capture source and length, press **CAPTURE** while playing.
4. Raise **SHARD Mix** to hear the captured material granularised.
5. Toggle **Freeze** and raise **Phantom Mix** for a spectral frozen layer.
6. Press **RECONSTRUCT > TABLE** to extract a wavetable from the capture.
7. ABYSS switches to the captured table. Continue the loop.
8. Use **MUTATE PATCH** and **DNA** to explore variations.

---

## Architecture

```
Host MIDI ──► EventBus ──► VoiceManager ──► PitchBus
                               │
              ┌────────────────┴────────────────┐
              ▼                                 ▼
        Voice 0..7                         SUBCORE focus
        ABYSS + FRACTURE +                  independent envelope
        MUTANT + PARASITE + VOID           mono sub output
        (amp ADSR)                         mono sub output
              │
              ▼
        HARVEST tap (Engine / Bus / Master)
              │
        SHARD granular ──► PHANTOM spectral freeze
              │
        Master FX ──► drive ──► compressor ──► width ──► gain ──► limiter
              │
        RECONSTRUCT (on demand) ──► ABYSS captured wavetable slot
```

Key files:

| Path | Responsibility |
|---|---|
| `Source/Core/EventBus.*` | Lock-free SPSC MIDI event ring with drop counting |
| `Source/Core/PitchBus.*` | Atomic per-voice pitch/gate/velocity intent |
| `Source/Core/VoiceManager.*` | Poly / mono / legato allocation, sub focus, stealing |
| `Source/Core/Voice.*` | Per-voice ABYSS + FRACTURE + MUTANT + PARASITE + VOID + SUBCORE rendering and envelopes |
| `Source/Core/AudioGraph.*` | Validated routing model, cycle detection, render order |
| `Source/Core/StateManager.*` | Patch/DNA serialisation helpers |
| `Source/Engines/` | ABYSS and FRACTURE DSP |
| `Source/Subcore/SubVoice.*` | Independent sub oscillator |
| `Source/Regenesis/` | HARVEST, SHARD, PHANTOM, RECONSTRUCT |
| `Source/Modulation/` | LFO, MSEG, random |
| `Source/Plugin/PluginProcessor.*` | Host glue, event dispatch, capture routing, FX, state |
| `Source/UI/` | Look and feel, controls and tab views |
| `Tests/TestMain.cpp` | Unit + end-to-end smoke tests |

### Routing

The **MATRIX** tab is now an editable graph:

- Add/remove audio, FM/phase, control-rate, spectral-tilt and delayed feedback connections between engines and OUTPUT.
- Every route is validated before it is published; audio-rate cycles and unbounded feedback
  are rejected.
- Audio between engines uses a selectable 1–4 block delay, so complex/cyclic patches stay
  safe and bounded. Sends to OUTPUT are same-block unless a delay is explicitly set.
- FM/phase routes target ABYSS or FRACTURE. Control routes use the source envelope
  to modulate a destination's cutoff, FM index, feedback or sub pitch. Spectral-tilt
  routes use source brightness to open ABYSS table position, FRACTURE fold or engine
  cutoff. The three cross-mod macros remain as independent same-block FRACTURE→ABYSS
  and delayed ABYSS feedback controls.
- The graph is published to the audio thread through a lock-free seqlock table; the UI never
  blocks the audio callback.

### Threading and real-time rules

- No allocation, file I/O or locks on the audio thread.
- Capture buffers, voice scratch buffers and the FFT workspace are allocated in `prepareToPlay`.
- UI actions are handed to the audio thread through atomics (`captureNow`, freeze/mix parameters).
- Captured material is **not** embedded in presets. Presets store metadata (length, source,
  sample rate, content hash); a missing capture is reported in the UI and in the DNA view.
- The processor hard-guards oversized host blocks rather than writing past preallocated buffers.

### SUBCORE pitch authority

All voices write note/gate intent to `PitchBus`. SUBCORE reads the same intent and applies
its own octave, glide, bend range and envelope. It never derives pitch from the distorted
upper signal. Audio-derived pitch is intentionally absent in Phase 0.

---

## Tests

```powershell
./build/ParacosmTests_artefacts/Release/ParacosmTests.exe
```

The suite currently covers:

- event FIFO ordering and bounded overflow
- pitch bus slots, gate and clamped bend
- factory wavetable validity and bounds
- graph validation, duplicate rejection, cycle rejection and delayed feedback
- ADSR attack/sustain/release
- SUBCORE rendering, level bounds and glide
- MUTANT oscillator stack, PARASITE high-feedback stability and VOID algorithms
- HARVEST capture length, readback and content hash
- RECONSTRUCT frequency estimate and table extraction
- SHARD granular finiteness
- PHANTOM spectral freeze finiteness and partial extraction
- LFO/MSEG/random bounds
- APVTS state round-trip and DNA stability
- voice allocation/release and mono retrigger
- full processor: MIDI render, capture, state restore, editor construction, DNA mutation
- sustain-pedal hold/release, pitch-bend RPN, per-channel MPE bend and `.paracosm` patch files
- randomized stress pass over 800 blocks with parameter automation, pitch bend and freeze toggles
- a separate host-level check that scans and instantiates the built VST3, renders audio and
  round-trips plugin state (`ParacosmPluginLoadTest`)

Latest local result:

```
PARACOSM tests: PASS (0 failures)
Discovered: ACNA PARACOSM / VST3
Rendered finite=yes peak=0.545858 stateBytes=7667
PARACOSM VST3 load: PASS
```

---

## Known gaps / next milestones

1. Validate in each target DAW (Ableton, Bitwig, Reaper, FL Studio, Cubase, Studio One).
2. Add external audio input and audio-derived pitch as an optional analysis mode.
3. Make MSEG points editable, add host tempo sync and meta-modulation.
4. Improve the RECONSTRUCT pitch estimate (the requested detection pitch is still an input,
   and a strongly sub-heavy capture can lock to the sub octave).
5. Per-note MPE envelopes/timbre routing and a formal CPU benchmark at maximum settings.

See `docs/Phase0_Status.md` for the guide's acceptance criteria mapped to this build.
See `docs/UI_Gallery.md` for a complete screenshot tour of every tab and engine page.
See `docs/Palette.md` for the visual system and colour tokens.

Host validation: `./scripts/validate.ps1` (pluginval strictness 5).

---

## Licensing

JUCE 8 is dual-licensed (AGPLv3 / commercial). This project does not grant a JUCE licence.
Choose and comply with the appropriate JUCE licence before distributing binaries.
The ACNA PARACOSM name, visual direction and original DSP/workflow code are part of this
project; reference products named in the development guide are inspiration only and their
code, artwork and assets are not used.
