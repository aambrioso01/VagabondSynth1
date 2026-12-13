# UI redesign log

Design canvas (private until shared): https://claude.ai/artifact/8nt4JeDPt1JhyHTKPdqATB

Each round gets its own page on the canvas, so earlier rounds stay there to compare against.

## Fixed constraints

- Keep the pink-to-red background gradient (from `pngs/background1.png`).
  As CSS: `radial-gradient(130% 150% at 0% 0%, #F8A7C3 0%, #F2678F 32%, #EC3468 62%, #E5262E 100%)`.
- Keep the V mark, refined. Pixel-grid outline used on the canvas (9 × 10 grid):
  `M0 0H2V5H3V7H4V8H5V7H6V5H7V0H9V5H8V7H7V8H6V10H3V8H2V7H1V5H0Z`
- Controls must match the real parameters in `PluginProcessor.cpp`:
  - Layer 1 and Layer 2 each have a wave (Sine, Saw, Square, Sine+Square, Sine+Saw, Saw+Square),
    a volume, a filter type (low, high or band pass), a cutoff (20 Hz–20 kHz) and a resonance (0.5–5).
  - One ADSR envelope is shared by both layers.
  - On-screen keyboard, played from the computer keys A–; with Z / X to shift the octave.
- Mockups are 900 × 600 (the editor is 800 × 570 today).

## Round 1: directions (2026-12-13)

| | Direction | Controls | Type |
|---|---|---|---|
| A | Frosted | Translucent glass panels, white arc knobs, waveform icon buttons, ADSR knobs with a curve display | Space Grotesk |
| B | Ink modules | Near-black hardware modules, pink value arcs on dark knobs, vertical ADSR faders with cream caps | Archivo + JetBrains Mono |
| C | Pixel | White outlines with hard offset shadows, LED-segment knob rings, block-meter ADSR, yellow accent | Silkscreen + Space Mono |
| D | Bare | No panels, hairline dividers, horizontal sliders, underlined text tabs | Inter Tight |

Logo: original plus 5 refinements (clean pixel, app tile, hard shadow, smoothed, outline).

**Decision:** liked A (Frosted) and B (Ink modules). C and D dropped.

## Round 2: Ink × Frosted (2026-12-13)

| | Blend | What it takes from each |
|---|---|---|
| R2-1 | Smoked glass | B's layout and pink-arc knobs, but the modules are dark *translucent* glass, so the gradient shows through |
| R2-2 | Frost with ink controls | A's light glass panels, with solid ink knobs, ink buttons when selected, an ink envelope display, and the app-tile logo |
| R2-3 | Ink modules, frosted chrome | B's solid ink layer modules (with white arcs), but the envelope and keyboard sit on A's light glass |

**Decision:** R2-1 Smoked glass.

## Round 3: Smoked glass, refined (2026-12-13)

- **Main screen** (`Smoked.dc.html`): knobs and faders drag up and down, and a double-click resets to the
  plugin's real default. Readouts use the real parameter ranges and skews (cutoff skewed around 1 kHz,
  envelope times skewed with the centre at 10% of the range). The envelope curve follows the faders.
  Keys light up while pressed, and the octave stepper works.
- **Layer colours:** Layer 1 is pink `#FF4F87` and Layer 2 is peach `#FF9E6B`, on the strip, the arcs and the selected buttons.
- **Controls sheet** (`Controls.dc.html`): knob rest, hover, dragging, at zero and Layer 2; button and filter
  pill states; fader states; key states; final logo at 84, 38 and 22 px; colour tokens and type.

### Tokens

| Role | Value |
|---|---|
| Smoke panel | `rgba(30,6,17,.58)`, 1 px `rgba(255,255,255,.16)` border, 18 px radius, blur 16 |
| Ink | `#17080F` |
| Layer 1 / Layer 2 | `#FF4F87` / `#FF9E6B` |
| Text / muted text | `#FBE7EE` / `#D9AFC0` |
| Fader cap | `#FFE9EF` |
| Type | Archivo (labels, wide 112), JetBrains Mono (values) |

**Decision:** build R3 in JUCE.

## Built (2026-12-13)

The editor now draws everything in code; the PNG background and knob strip are no longer used.

- `ui/Theme.h`: colour tokens, fonts, the gradient, the smoke panel and the pixel V.
- `resources/fonts/`: Archivo SemiExpanded (Bold, ExtraBold) and JetBrains Mono Bold, embedded as binary data. Both SIL OFL 1.1; licence texts sit next to the fonts.
- `ui/VagabondLookAndFeel.*`: rotary knobs and vertical faders.
- `ui/Controls.*`: `Chip`, `ChoiceGroup` (wave and filter buttons bound to the choice parameters),
  `Knob`, `Fader`, `SynthKeyboard`, and value formatting.
- `ui/Panels.*`: `LayerPanel` (one per layer) and `EnvelopePanel` (curve plus ADSR faders).
- `PluginEditor.*`: header, layout at 900 × 600, and scaling when the window is resized (75–200%, fixed aspect).

Differences from the mockup:
- The panels are translucent but not blurred; over the smooth gradient the result looks the same.
- The old `Oscillator*`, `Filter*`, `Envelope*`, `sliders/` and `resources/pngBinaries.*` files were removed
  (they are still in git history). `pngs/` is kept for reference.
