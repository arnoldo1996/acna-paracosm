# Decisions proposed for the next phase

The development guide lists decisions to lock before deep implementation. This build uses
the following defaults; change them explicitly before Phase 1 expands the engine set.

| Decision | Phase 0 default | Rationale / next step |
|---|---|---|
| Target platforms | Windows 10/11 x64 built and verified; macOS x64/arm64 in CMake but unvalidated | Add CI runners and a macOS build pass |
| Maximum polyphony | 8 voices, fixed | Keep for Phase 1; expose 1–16 with CPU safeguards later |
| Engine scoping | ABYSS/FRACTURE per voice, modulators global, SUBCORE per voice with one sub-focus | Revisit if global engines are needed for pads |
| Internal sample rate | Host sample rate | Add optional internal 2x/4x oversampling for nonlinear stages |
| Oversampling | None | Must be added before heavy distortion release |
| Capture buffer | 8 s stereo maximum, preallocated per instance (~3 MB at 48 kHz) | Consider 4 s default or a user setting |
| Capture storage in presets | Metadata + hash only; audio not embedded | Add optional embedded/sidecar mode with size warning |
| External audio input | Not supported | Add when VST3 sidechain routing is designed and tested |
| Spectral processing | Real-time additive freeze; reconstruction on message thread | Keep real-time path bounded; consider background extraction later |
| MPE | Not implemented | Add per-note pitch bus slots and bend ranges |
| Release focus | Riddim/DnB-first factory patches with experimental depth | Build preset bank in productisation |
| Latency | 0 reported; PHANTOM is a wet send; no lookahead | Add latency reporting when oversampling/STFT paths arrive |
| Preset strategy | Host state, versioned schema `PARACOSM_STATE` v1.0 | Add migration tests and a preset browser |

## Points requiring a product decision

1. **SUBCORE polyphony.** Should the sub follow the last note (current), the lowest note,
   or a user-selected voice? The guide allows mono output; last-note is implemented.
2. **MSEG editing.** Fixed contour vs. a full point editor with curve tension.
3. **Crossbreed scope.** Which parameter groups are compatible, and how are routing
   differences resolved?
4. **Material ownership.** If captures are embedded, what is the maximum preset size?
5. **Matrix freedom.** How much free patching is exposed in the first commercial release
   without making the instrument too easy to silence or self-oscillate?
