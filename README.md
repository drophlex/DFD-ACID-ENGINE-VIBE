# DFD ACID ENGINE · Vibe for VIBE FM

**Acid and dirty electro bass machine, a native Vibe for VIBE FM.** It has one squelching voice (acid saw or square, a wall of seven detuned saws, or fidget) and a 16-step sequencer that goes up to 64 steps. The pattern generator writes usable lines in 16 styles. It runs in your DAW through VIBE FM VST, in the browser (the Playground) and on the VIBE FM hardware, all from the same `.wasm`.

*[Español abajo](#español)*

![The stage: piano roll, styles, XY pad](docs/images/stage.png)

**DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · YUCATÁN, MÉXICO**
Instagram [@polaris.sound.lab](https://www.instagram.com/polaris.sound.lab/) · YouTube [PolarisSoundLab](https://www.youtube.com/PolarisSoundLab)

[▶ **Trailer (62 s)**](docs/video/DFD-ACID-ENGINE-VIBE-trailer.mp4) · [**YouTube**](https://youtube.com/shorts/a-la2oUTdow) · [**70-second walkthrough**](docs/video/DFD-ACID-ENGINE-VIBE-demo.mp4) · [⤓ **Download**](https://github.com/drophlex/DFD-ACID-ENGINE-VIBE/releases/latest) · [📘 **Manual EN**](manual/DFD-ACID-ENGINE-Vibe-Manual-EN.pdf) · [**ES**](manual/DFD-ACID-ENGINE-Vibe-Manual-ES.pdf)

[![Donate with PayPal](https://img.shields.io/badge/Donate-PayPal-FF6A1A?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=drophlex%40gmail.com&currency_code=MXN)

It's free and open source (GPL-3.0). If it makes your tracks better, a donation keeps the lab running.

> **🏆 DFD ACID ENGINE is in the VIBE Box Challenge.** Voting on The Firmware Hub runs **19–26 December 2026**: [vote for it here](https://thefirmwarehub.com/lab/#contest) – one hub account, one vote (a link by mail, no password). Like it already? Give it a ♡ on [its card](https://thefirmwarehub.com/platform/#instruments) and tell a friend who makes music.
>
> **🏆 DFD ACID ENGINE participa en el VIBE Box Challenge.** La votación en The Firmware Hub es del **19 al 26 de diciembre de 2026**: [vota aquí](https://thefirmwarehub.com/lab/#contest) – una cuenta del hub, un voto (un enlace por correo, sin contraseña).

## What it does

- **GEN:** 16 styles × 4 scales × 32 variations, plus 12 factory patterns. Turning a knob gives you a new line instantly. The styles are acid house, acid techno, filter house, big beat, rave, braindance, electro, hypnotic, dirty house, fidget, and the DIRTY LAB's octave pump, zap bounce, grind 16ths, call & response, stab gate and drop ride. Each style recreates a genre's technique (its rhythm grid, note palette, and accent and slide habits); none of them copies a riff.
- **MUTATE, LOCK NOTES, LOCK RHYTHM and MAKE B:** vary a line without losing it, then morph between A and B.
- **The DIRTY LAB:** filth (a wavefolder), pitch zap, a sidechain pump locked to the beat, crush, ring and stutter. **DIRTY!** gives you a dirty style, a dirty sound and a new line with one press.
- **21 sounds:** each style has its own sound – ACID HOUSE and ACID TECHNO are the screaming early-90s squelch, resonance on the edge and pushed through overdrive – plus the DIRTY LAB's heavy late-2000s electro: ROTTEN SAW, TEUTON GRIND, TALKING FILTH, ZAP CANNON, OCTAVE MONSTER, BROKEN SPEAKER, SQUEAL PIG, ACID FILTH, GUTTER STAB, BASS SLAB and RAVE SIREN. All original synthesis: no samples, no copied riffs.
- **GROWL & WIDTH (1.2):** a formant filter that makes the bass talk (u-o-a-e-i, opened by the envelope and the accent) and a mono-safe stereo width for the saw walls.
- **The engine of the web version and the plug-in, unchanged:** a 4-pole ladder with drive, accent and slide, 1×/2×/4× oversampling, crush, ring, stutter, dynamic filter, chorus/flanger/phaser, compressor, delay and reverb.

## What it uses that the FM-1 can't

| VIBE feature | in DFD ACID ENGINE |
|---|---|
| **480 × 320 screen** | 6 pages (GEN · SOUND · VOICE · DIRTY · FX · SEQ), the line drawn as a piano roll, 8 values a page |
| **16 pads** | the steps: tap to switch on or off, SHIFT + tap for an accent; they light up with the line and the playhead |
| **4 knobs + A / B / DATA** | the page's values; A / B are always cutoff and resonance; DATA steps through the lines |
| **Audio input (IN 1)** | **SIDECHAIN** lets your kick duck the acid. **SQUELCH** plays your voice or guitar through the acid filter, in time with the line. **BOTH** does both |
| **MIDI out** | every note, sample-exact, with slide as legato plus CC 102/103 (slide and accent) and MIDI clock |
| **CV / Gate** | note (1 V/oct) and gate out for your modular |
| **The DAW's song position** | follows the song: tempo, start, loops |
| **The stage** | a big piano roll, the 16 styles, an XY pad for cutoff × resonance, and GEN / MUTATE / DIRTY! / FILL buttons |
| **The Editor** | 13 cards with every parameter automatable, plus GEN / MUTATE / DIRTY! buttons and the line as a curve |
| **Extra memory** | 2,048 generated patterns built in |

## Controls

| | |
|---|---|
| **PADS** | steps on / off (SHIFT: accent). On the SEQ page, a tap selects the step and a second tap switches it |
| **KEYS** | while playing they **transpose** the line (C3 = as written); when stopped they play the voice. **REC** = STEP: keys write the selected step |
| **Encoders 1–4** | the four values shown. SHIFT + encoder changes the second row |
| **A / B** | cutoff / resonance (SHIFT: volume / tempo). **On the SEQ page:** A picks the step (1–64, the view follows its 16-step block) and B sets its note; SHIFT + A / B stay cutoff / resonance, so the whole sequencer works from the knobs, also without pads |
| **F1–F6** | the page's actions, shown on the screen (GEN, MUTATE, PRESET, DIRTY!, PUMP …) |
| **K1–K6, ◀ ▶** | GEN · SOUND · VOICE · DIRTY · FX · SEQ (GEN, the start page, on K1) |
| **DATA · ENTER** | the next line · a new line (SEQ: the step on / off) · ENTER held: FOCUS |
| **PLAY / STOP** | run and stop (the DAW leads when it plays). SHIFT + STOP sets the transpose back to 0 |
| **HOME** | what every control does · **MENU**: credits and donate · **RETURN**: the GEN page |

The full manual is in [`manual/`](manual/), in English and Spanish.

## Build it

You need Zig 0.13.0, Node 18+ and the [VIBE FM SDK](https://github.com/Vibe-FM-SDK/vibe-fm-sdk):

```sh
git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk.git ../vibe-fm-sdk
SDK=../vibe-fm-sdk sh build.sh                            # -> build/dfd-acid-engine.wasm + .zip
node ../vibe-fm-sdk/tools/vibe-check.mjs build/dfd-acid-engine.wasm
```

Drop `build/dfd-acid-engine.zip` onto the VIBE FM VST window, or drop the `.wasm` onto the device in the Playground. GitHub Actions builds and checks every push. A tag `v*` publishes a release with the `.wasm`.

**Layout:** `dfd-acid-engine/main.c` is the Vibe (pages, pads, the stage, the two flows). `dfd-acid-engine/acid_engine.cpp` wraps the engine. `engine/dfd_acid.h` is the engine shared with the web version and the VST3 / AU plug-in. `generator/pattern.js` is the web version's generator. `tools/gen_vibe_tables.mjs` evaluates the generator for every style, scale and variation. The web version, the plug-in and the FM-1 firmware live in [drophlex/DFD-ACID-ENGINE](https://github.com/drophlex/DFD-ACID-ENGINE).

Built with the VIBE FM SDK (Apache-2.0, © Sven Trogus). All sound is synthesized; there are no samples. No artist's or manufacturer's material is used.

---

## Español

**Máquina de bajos acid y dirty electro, como Vibe nativo para VIBE FM.** Tiene una voz (acid saw/square, un muro de 7 saws, fidget) y un secuenciador de 16 a 64 pasos. El generador escribe líneas que sí se usan, en 16 estilos. Funciona en tu DAW (VIBE FM VST), en el navegador (Playground) y en el hardware VIBE FM, siempre con el mismo `.wasm`.

- **GEN:** 16 estilos × 4 escalas × 32 variaciones y 12 patrones de fábrica. Giras un knob y suena una línea nueva al instante.
- **DIRTY LAB:** filth, zap, pump con sidechain, crush, ring y stutter. **DIRTY!** te da todo de un golpe.
- **Entrada de audio:** con **SIDECHAIN** tu bombo agacha el acid; con **SQUELCH** tu voz o guitarra pasa por el filtro acid, a tiempo.
- **MIDI out** exacto, **CV / Gate**, sincronía con el DAW, **Stage** grande con piano roll, estilos y pad XY, y **Editor** con todo automatizable.
- **DATA** = la siguiente línea, **ENTER** = una nueva, **GEN** es la primera página (K1).
- **Pads** = los pasos. **Teclas** = transponer (tocando) o tocar (parado). **HOME** = ayuda. **MENU** = créditos y donativo.

El manual completo en español está en [`manual/`](manual/).

**DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · YUCATÁN, MÉXICO** — Gratis y de código abierto (GPL-3.0). [Dona con PayPal](https://www.paypal.com/donate/?business=drophlex%40gmail.com&currency_code=MXN).
