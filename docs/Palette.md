# Visual system — 2020s synth palette

ACNA PARACOSM uses a graphite/indigo surface system with a cyan→violet accent
gradient and per-section colour coding. The goal is a modern instrument UI:
high-contrast, glassy, calm at rest and vivid under the fingers.

## Core tokens

| Token | Hex | Use |
|---|---|---|
| `background` | `#07080D` | Window base |
| `panel` | `#121520` | Panel gradient top |
| `panelDeep` | `#0A0C13` | Panel gradient bottom, inset controls |
| `line` | `#262C3D` | Borders, grid, tracks |
| `text` | `#EEF1FB` | Primary labels |
| `textDim` | `#7D879F` | Secondary/micro labels |
| `cyan` | `#4CE7FF` | Primary accent, focus, values |
| `violet` | `#8B5CFF` | Secondary accent, gradient end |
| `magenta` | `#FF54D4` | Generative/DNA, spectral |
| `lime` | `#C9FF5E` | Material/regenesis |
| `amber` | `#FFB75C` | Performance/cross-mod/void |
| `warning` | `#FF5F7D` | Errors/rejected routes |

## Section colours

| Section | Accent |
|---|---|
| Cosmos / motion / scope | Cyan |
| ABYSS | Cyan |
| FRACTURE | Violet |
| MUTANT | Magenta |
| PARASITE | Lime |
| VOID | Amber |
| Matrix routing | Magenta |
| Matrix cross-mod | Amber |
| HARVEST / DISSECT / SHARD | Lime |
| PHANTOM | Violet |
| REBIRTH | Magenta |
| LFO | Cyan |
| MSEG | Violet |
| RANDOM | Magenta |
| Envelope | Amber |
| Subcore | Cyan |
| Sub follow | Amber |
| DNA identity | Violet |
| DNA mutation | Magenta |

## Form language

- 8 px panel radii, 5 px control radii.
- 1 px borders at low contrast; a 1.6 px accent rail along each panel top.
- Knobs: recessed graphite disc, cyan→violet value arc, soft glow, white pointer,
  glowing centre dot.
- Tabs: text-only with a 2 px accent underline on the active tab.
- Scope: cyan waveform with a vertical cyan-to-transparent fill.
- Background: indigo-to-black vertical gradient with low-opacity cyan, violet and
  magenta radial glows and faint horizontal guides.
- Typography: compact uppercase micro-labels; bright numeric values.

The interface is intentionally dark so the instrument can sit beside modern
hosts without a bright frame, while the accent colours carry the energy.
