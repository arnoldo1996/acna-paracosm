# Phase 0 test report

Date: 22 November 2026
Configuration: Windows x64, MSVC 19.44, Release, JUCE 8.0.9
Build directory: `build/`

## Unit / integration suite

Command:

```powershell
build\ParacosmTests_artefacts\Release\ParacosmTests.exe
```

Result:

```
PARACOSM tests: PASS (0 failures)
```

Coverage:

- `EventBus` FIFO and bounded overflow
- `PitchBus` slots, gate and clamped bend
- `Wavetable` factory validity, frame count, finite bounded output
- `AudioGraph` validation, duplicates, cycle rejection, feedback delay/gain rules
- `Envelope` attack/sustain/release and inactivity
- `SubVoice` mono rendering bounds and glide
- `MutantEngine`, `ParasiteEngine`, `VoidEngine` finite/bounded rendering
- `Harvest` capture length, readback and hash
- `Reconstruct` 55 Hz detection, frame extraction, normalisation
- `Shard` granular finite/bounded output
- `Dissect` slice/reorder/stretch playback and `Rebirth` capture/loop generations
- `Presets` factory list, init restore, crossbreed, patch-file save/load and custom marking
- `VoiceManager` sustain-pedal hold/release, pitch-bend range and per-channel MPE bend
- MPE channel pressure and timbre modulation
- Off/2×/4× oversampling rendering
- CPU load meter in the editor header
- Undo/redo buttons and keyboard shortcuts
- `.paracosm` sidecar WAV save/load for HARVEST and REBIRTH material
- `Dissect`/`Rebirth` generation recall
- `Routing` publisher consistency, voice output following the routing table and control edges
- `Phantom` partial extraction and frozen wet signal
- `LFO`, `MSEG`, `Random` bounds
- `State` APVTS round-trip and stable DNA code
- `Presets` factory preset application, init reset and custom marking
- `VoiceManager` poly release and mono retrigger
- `PluginSmoke` render, capture, reconstruct, state, editor creation and mutation
- `UiLayout` panel bounds
- `Stress` 800 randomized blocks at 44.1 kHz + oversized-block guard

## Host-level VST3 check

Command:

```powershell
build\ParacosmPluginLoadTest_artefacts\Release\ParacosmPluginLoadTest.exe
```

Result:

```
Discovered: ACNA PARACOSM / VST3
Rendered finite=yes peak=0.545858 stateBytes=7667
PARACOSM VST3 load: PASS
```

This scans the packaged `.vst3` bundle through JUCE's VST3 host code, instantiates it,
prepares at 44.1 kHz / 512 samples, renders a note, and round-trips plugin state.

## UI check

The editor was created and snapshotted at 1200 × 800 during the smoke test. All seven
tabs laid out without zero-sized or overlapping panels (see `UiLayout`), and all five
internal engine pages were captured. The full gallery is in `docs/UI_Gallery.md`.
A manual standalone launch stayed alive and closed with exit code 0.

## Installation artefact

`scripts/build-installer.ps1` produces:

- `dist/ACNA_PARACOSM_v0.1.0_Setup.exe` — Inno Setup 6 installer
- `dist/ACNA_PARACOSM_v0.1.0_Portable.zip` — VST3 + standalone + docs

Installer targets:

- VST3 → `{commoncf}\VST3\ACNA PARACOSM.vst3`
- Standalone → `{autopf}\ACNA Audio\ACNA PARACOSM`
- Start-menu shortcut, optional desktop shortcut, uninstaller

Requires administrator rights. The binary is unsigned.

## Not covered yet

- Real DAW-by-DAW validation (Ableton, Bitwig, Reaper, FL Studio, Cubase, Studio One)
- Oversampling and a formal CPU/memory benchmark at the maximum configuration
- macOS build and notarisation
- Automated audio-quality / spectral regression comparisons

## pluginval

Command:

```powershell
./scripts/validate.ps1
```

Result with pluginval v1.0.4, strictness 5, default sample rates (44.1/48/96 kHz)
and block sizes (64–1024):

```
SUCCESS
```

All pluginval test groups passed, including Automation, Editor Automation,
Automatable Parameters, bus layout, state and processing tests.
