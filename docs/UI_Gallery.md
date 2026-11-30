# ACNA PARACOSM — UI gallery

Rendered at 1200 × 800 from the editor component snapshot used by the automated
test suite. The same editor is used by the VST3 build and the standalone.

The visual system is graphite/indigo with a cyan→violet accent gradient and
per-section colours; see [Palette.md](Palette.md) for the tokens.

---

## COSMOS

![Cosmos](screenshots/cosmos.png)

Header DNA code, preset bar with undo/redo, live scope, ABYSS motion macros, performance
envelope, output controls, oversampling selection and DNA actions.

---

## ENGINES

The Engines tab has internal tabs for all five GENESIS engines.

### ABYSS

![Abyss](screenshots/engine_abyss.png)

Wavetable position, fold, detune, filter, pitch, level and table source.

### FRACTURE

![Fracture](screenshots/engine_fracture.png)

Two-operator FM ratio, index, feedback, wavefold, filtering, pitch and level.

### MUTANT

![Mutant](screenshots/engine_mutant.png)

Five-oscillator analogue stack with detune, sync, ring modulation, drive, wave and
stack controls.

### PARASITE

![Parasite](screenshots/engine_parasite.png)

Feedback/resonator network with ratio, damping, self-modulation and pitch.

### VOID

![Void](screenshots/engine_void.png)

Noise, digital saw and XOR pulse algorithms with bit depth, downsampling, noise
and cutoff.

---

## MATRIX

![Matrix](screenshots/matrix.png)

Editable routing graph. Audio, FM/phase, control-rate, spectral-tilt and delayed-feedback
connections can be added with gain and 1–4 block delay. The graph validates cycles
before publishing to the audio thread.

---

## REGENESIS

![Regenesis](screenshots/regenesis.png)

HARVEST capture, DISSECT slicing/stretching, SHARD granular, PHANTOM spectral
freeze, REBIRTH generation recall and RECONSTRUCT.

---

## MUTATION

![Mutation](screenshots/mutation.png)

LFO, MSEG and random sources with destinations, plus the per-voice amplitude
envelope and glide.

---

## SUBCORE

![Subcore](screenshots/subcore.png)

Six sub waveforms, independent envelope, glide, drive, mono/stereo switch and the
pitch-authority follow flags.

---

## DNA

![DNA](screenshots/dna.png)

Patch identity, DNA code, material state, mutation amount, factory crossbreed
donor/blend, patch save/load and the preset bar undo/redo workflow.

---

## Workflow additions

- Undo/redo buttons in the preset bar and Ctrl/Cmd+Z / Shift+Ctrl/Cmd+Z.
- Pitch-bend RPN (1–24 semitones), per-channel MPE bend, pressure and timbre.
- Sustain CC64 handling.
- `.paracosm` patch save/load with HARVEST/REBIRTH sidecar WAVs and DNA crossbreed.
- Off / 2× / 4× master oversampling with host latency reporting.

---

*These are Phase 0 interface renders. The concept artwork in the development guide
remains the visual north star, not a specification of final pixels.*
