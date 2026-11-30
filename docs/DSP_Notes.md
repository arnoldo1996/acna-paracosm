# DSP notes

This document describes the Phase 0 DSP so the next engineer can extend it without
reverse-engineering the code.

## Voice

```
PitchBus slot (note, velocity, gate, bend)
        │
        ▼
Voice ──► ABYSS ─────┐
      ──► FRACTURE ──┼──► routing table ──► amplitude ADSR ──► stereo mix
      ──► MUTANT ────┤
      ──► PARASITE ──┤
      ──► VOID ──────┤
      ──► SUBCORE ───┘ (own envelope, not in the upper ADSR)
```

- Up to 8 voices.
- Mono/legato uses voice 0 and a 16-entry held-note stack.
- The last triggered note takes **sub focus**; older sub voices are released.
- Pitch bend: upper engines ±2 semitones; SUBCORE has its own bend range parameter.
- `PitchBus` is atomic and shared by all voices; it is the single musical authority.

### Routing table

- Engines render into individual stereo buffers. Audio and delayed-feedback edges between
  engines read the **previous block**, which makes cycles safe and bounded.
- Routes to OUTPUT read the current block (audio) or the previous block (feedback).
- FM/phase edges read the previous-block source and modulate ABYSS carrier phase or
  FRACTURE carrier phase.
- Control edges read the previous-block RMS of the source and modulate destination
  cutoff, FM index, feedback or SUBCORE pitch. The mapping is block-rate and bounded.
- Edges are published from the message thread through a seqlock-protected `RoutingTable`;
  the audio thread copies a consistent table each block.
- Cycle detection ignores explicit feedback edges but still rejects zero-delay feedback and
  gains above 0.95.

## ABYSS

- 16 frames × 2048 samples, generated additively from a shifting formant over a
  saw-like harmonic series (64 harmonics).
- Frame position and phase interpolate linearly; table lookups wrap by masking.
- Per-channel detune up to 50 cents, sine wavefolder, TPT state-variable low-pass.
- Optional phase-modulation input (FRACTURE → ABYSS).
- Delayed self-feedback is injected into the phase-modulation input through the matrix
  Feedback route, bounded by the route gain and a fixed 0.35-cycle depth.
- Captured wavetable slot is swapped atomically by RECONSTRUCT.

## FRACTURE

- Two-operator FM: sine carrier, sine modulator, frequency ratio 0.25–8.
- Feedback FM with a per-channel state offset; wavefolder after the carrier.
- Optional external input (previous ABYSS block) mixed into the carrier before folding.
- TPT low-pass after the shaper.
- Designed for metallic/neuro textures; keep index and feedback bounded (settings clamp).

## MUTANT

- Up to five detuned saw/square/triangle oscillators per channel, polyBLEP band-limited.
- Detune spreads the stack around the note; the right channel is slightly offset for width.
- Hard-sync style phase reset when oscillator 0 wraps, blended by the Sync amount.
- Ring modulation between oscillators 0 and 1.
- Drive into a TPT low-pass with resonance.
- Level defaults to 0 so the initial patch keeps the original ABYSS/FRACTURE focus.

## PARASITE

- Four tuned comb delay lines (two per channel) with fractional read and damping.
- Excited by a band-limited saw plus deterministic noise; feedback is soft-limited with
  `tanh` and clamped to 0.95.
- Self-modulation moves the delay taps with the previous output, bounded to a few samples.
- Delay lengths are clamped to the 8192-sample line, and the engine resets if the wet
  peak exceeds the safety threshold.

## VOID

- Deterministic per-voice PRNG; algorithm choices: Noise, Digital Saw, XOR Pulse.
- Adjustable bit depth (1–16) and sample-rate reduction (1–64).
- Noise amount blends into the digital algorithms.
- Output is low-pass filtered and soft-limited; the aliasing is intentional.

## SUBCORE

- Independent mono oscillator with its own ADSR.
- Waveforms: Sine, Triangle, Rounded, Harmonic, Reese (dual detuned saw + low-pass),
  Impact (short +12 semitone pitch drop).
- Glide is a per-sample one-pole towards the target note.
- DC blocker, drive compensation, `tanh` safety clip.
- Mono output is the default. Turning **Mono output** off adds a 3.4-cent detuned second
  oscillator for a narrow stereo sub; mono is recommended for club translation.
- Follow flags for pitch, gate and bend; audio-derived pitch is deliberately absent.

## HARVEST

- Preallocated stereo circular buffer, default maximum 8 s at the current sample rate.
- `beginCapture(source, seconds)` sets a target length; `pushBlock` is audio-thread safe.
- Taps: Engine (post voices), Bus (post SHARD/PHANTOM), Master (post FX).
- `copyTo`, `computeContentHash` and metadata access are message-thread helpers.

## SHARD

- 64 grains, Hann-windowed, linear interpolation, spread pan.
- Position, size (5–500 ms), density (1–100/s), scatter, pitch, reverse.
- Spawn rate is bounded; the grain pool cannot grow at runtime.

## DISSECT

- Reads HARVEST material in slices (10–500 ms) and plays them back in Forward,
  Reverse, Ping-Pong or Random order.
- Stretch 0.25–2 changes playback rate and slice duration; slice edges receive a short
  fade (about 4 ms) to avoid clicks.
- Sequence state is reset when the capture length or slice settings change.

## REBIRTH

- Four preallocated 8 s generation slots. A new capture writes the slot after the active
  one and becomes active only when complete, so playback never reads a slot being written.
- Previous/Next recall any completed generation slot.
- Captures the processed master output after FX; playback loops the generation with
  ±24 semitone pitch and reverse.
- Generation audio is intentionally not serialised into presets; the UI reports the
  current generation count and active slot.

## PHANTOM

- 2048-point Hann-window FFT analysis while not frozen.
- Picks up to 48 local spectral peaks; each becomes a sine partial with amplitude and
  a small deterministic drift.
- When frozen, partials are resynthesised continuously and mixed as a wet send.
- No latency is added to the dry path; the effect fades in/out over ~35 ms.

## RECONSTRUCT

- Mono-sums the capture, finds the strongest 4096-sample region.
- Autocorrelation over a ±35% window around the requested frequency to estimate the period.
- Extracts N successive cycles as wavetable frames, removes DC, normalises each frame,
  and crossfades the frame start/end.
- Publishes into the inactive slot, then flips an atomic index. The audio thread never
  reads a table being written.

## Master FX

Drive (`tanh` with makeup) → compressor → M/S width → output gain → soft limiter
(`tanh`) and hard clamp. No oversampling in Phase 0.

## Safety and limits

| Limit | Value |
|---|---|
| Voices | 8 |
| Capture buffer | 8 s stereo, preallocated |
| Grains | 64 |
| Phantom partials | 48 |
| Mutant stack | 5 oscillators |
| Parasite delay lines | 4 × 8192 samples |
| Void bit depth / downsample | 1–16 bits / 1–64 |
| Dissect slice | 10–500 ms, four orders |
| Routing table | 64 edges, 1–4 block inter-engine delay, seqlock-published |
| Rebirth generations | 4 preallocated slots, 8 s each, recallable |
| Events per block | 512 (ring capacity, one slot reserved) |
| Feedback gain | ≤ 0.95 |
| Output | hard clamp ±1.0 |

All DSP members are reset in `prepareToPlay` / `reset`; buffers are allocated only in
`prepare`.
