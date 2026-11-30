# Phase 0 status

Reference: *ACNA PARACOSM Development Guide v1.0* (21 November 2026).

## Guide acceptance criteria

| Area | Guide pass condition | Status in this build | Evidence |
|---|---|---|---|
| Plugin | Load/save/close/reopen in supported DAWs; state restores | **pluginval strictness 5 passes**; VST3 instantiates, renders and round-trips state. DAW-by-DAW validation still pending. | `ParacosmPluginLoadTest`, pluginval |
| MIDI | Notes, chords, legato, rapid retriggers; no stuck notes | Poly, mono and legato allocation; note-off, sustain CC64, pitch-bend RPN, per-channel MPE bend/pressure/timbre, all-notes-off and stealing. | `VoiceManagerTests`, `PluginSmokeTests` |
| SUBCORE | Follows musical intent while upper engines distort; no accidental spectral tracking | Pitch comes only from `PitchBus`; own envelope, glide, octave, bend range and waveforms. Audio pitch tracking absent. | `SubVoiceTests`, code review |
| Capture | Repeated engine/master capture without allocation or glitches | Preallocated 8 s stereo buffer; atomic request; source taps; no RT allocation; automated capture of 24,000 samples. | `HarvestTests`, `PluginSmokeTests` |
| Routing | Valid paths work; invalid feedback rejected or constrained | Editable audio/FM/control/spectral graph; cycles, duplicate edges, zero-delay feedback and gain > 0.95 rejected; inter-engine sends delayed 1–4 blocks. | `AudioGraphTests`, `RoutingTests`, pluginval |
| Resynthesis | Captured material becomes stable wavetable source | Autocorrelation + cycle extraction into 8–12 frames; normalisation, finite output test. | `ReconstructTests`, `PluginSmokeTests` |
| Performance | Max voices/graph within documented limits | 8 voices, 8 s capture, 64 grains, 48 phantom partials; selectable 2×/4× master oversampling; live CPU meter. **No formal benchmark yet.** | constants / editor |
| State | DNA + material references restore deterministically or missing material is reported | Patch state and DNA saved; `.paracosm` files include optional sidecar WAVs for HARVEST/REBIRTH, host presets keep metadata only. | `StateTests`, patch-file tests, `getMaterialStatus()` |

## Guide section 17 — immediate next actions

1. **JUCE/CMake VST3 skeleton** — done (`CMakeLists.txt`, VST3 + Standalone targets).
2. **Central event and pitch bus before engine collection** — done (`EventBus`, `PitchBus`, `VoiceManager`).
3. **One clean oscillator path, one FM path, SUBCORE PURE/FOLLOW** — done; SUBCORE also has Triangle, Rounded, Harmonic, Reese and Impact.
4. **Automated tests for pitch tracking, glide, retrigger and state** — done for pitch slots, glide, retrigger/release and state; host-level pitch-bend RPN is not yet implemented.
5. **HARVEST + first capture-to-wavetable workflow** — done end to end.

## Deliberate deviations / notes

- **MUTANT, PARASITE and VOID are implemented** (Phase 7 expansion, partial), together with
  DISSECT, REBIRTH, new modulation destinations and a factory preset bar. Full free graph
  editing remains.
- **Fixed matrix subset.** The matrix is now an editable audio/FM graph with a lock-free
  seqlock publication path. Spectral/control-rate route kinds and per-connection delay
  lengths are still future work.
- **PHANTOM is an additive spectral freeze send**, not an STFT passthrough. This avoids
  adding latency to the main voice path; the frozen spectrum is resynthesised from up to
  48 partials. It is genuinely spectral, but it is not a phase vocoder.
- **ABYSS→FRACTURE is one block delayed** to keep the graph acyclic. FRACTURE→ABYSS is
  same-block phase modulation.
- **Captured audio is not embedded in presets.** Metadata + hash are saved. This matches
  the guide's warning about unlimited audio in presets; a sidecar/embed option is future work.
- **Oversampling** is applied to the master drive stage (Off/2×/4×) with host latency
  reporting. Engine-level oversampling is still future work.
- **MPE** supports per-channel bend, pressure and timbre. Per-note envelopes and
  per-note modulation routings are not yet exposed.
- **Captured audio sidecars** are written beside `.paracosm` patch files; host preset
  state still uses metadata only. Sidecars are resampled on load if the session rate
  differs.
- **MSEG is a fixed contour** with rate/depth/destination; point editing is deferred.
- **DNA crossbreed** blends curated timbre, envelope, modulation and FX parameter groups
  towards a donor factory preset while preserving routing, voice mode and output safety.

## Suggested next sprint

1. Run pluginval / DAW validation on Windows and macOS.
2. Add spectral and control-rate graph connections and per-connection delay times.
3. Implement REBIRTH generation history and crossbreed.
4. Add user preset save/load and undo/redo.
5. Add a CPU/latency panel and voice stealing policy controls.
