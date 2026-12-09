**DFD ACID ENGINE 1.2 · a native Vibe for VIBE FM.** An acid and dirty electro bass machine with a pattern generator.

**New in 1.2.5 – touch and the remote's knobs:** tap what you see – the tabs in the header open their page; in the row under it, the name writes the next line (as DATA), A / B switches the pattern and PLAY / STOP starts it; a tap on a step of the lane selects it on the SEQ page, a second tap switches it on / off. The knobs report where they stand (vibe_led_ring, SDK 29), so on the VIBE's iPad page the knobs and rings turn along with the values. Built with the current VIBE FM SDK.

**New in 1.2.4 – a clean output, the same grit:** the output stage no longer bends the whole mix. It used to be a tanh on every sample behind a limiter that dropped within one sample on a peak; now the output is linear and a leveler (over -4 dBFS) and a 1.5 ms look-ahead limiter (-1 dBFS) turn the peaks down instead. The compressor (on by default) follows the peak of the last 25–50 ms instead of riding every cycle of the bass. IN 1 (SIDECHAIN / SQUELCH) is no longer clipped at full scale: a gain guard and a soft knee keep the sum clean. DRIVE, OVERDRIVE, FILTH and the DIRTY LAB keep all their character – the grit lives in the knobs, not in the output. Measured from the .wasm: waveform bending at factory settings 0.00 % (was 0.7 %), with the DIRTY LAB maxed 2.9 % (was 6.8 %); IN 1 SQUELCH with a hot input: 0 clipped samples (were 27,304 in 13 s). The knobs' positions are reported to the VIBE's remote page (SDK 29), so its knobs turn along. The same engine change as the web and plug-in versions (drophlex/DFD-ACID-ENGINE 7debe65).

**New in 1.2.3 – the sequencer from the knobs:** on the SEQ page, encoder A picks the step (1–64, the view follows its 16-step block) and encoder B sets that step's note, heard as you turn it when stopped. SHIFT + A / B stay cutoff / resonance, so you can shape the filter while you program. The whole sequencer now works without pads: on the VIBE box and in the plug-in. Thanks to Sven Trogus for the idea.

**In 1.2 – the sound:**
- The acid filter keeps its scream when you drive it: the drive now saturates the input on its own and the resonance loop keeps its headroom (before, a hard-driven line went dull). ACID HOUSE / ACID TECHNO are rebuilt as the classic early-90s squelch – resonance on the edge, hard accents, overdrive after the filter.
- DIRTY LAB: 11 sounds of heavy late-2000s electro – detuned saw walls, wavefolding, two overdrives, crush, sidechain pump. New: TALKING FILTH, BROKEN SPEAKER, ACID FILTH.
- GROWL and VOWEL: a formant filter that makes the bass talk, opened by the envelope and the accent. WIDTH: mono-safe stereo.
- The DIRTY page: FILTH · GROWL · VOWEL · PUMP (SHIFT: pitch drop · crush bits · crush mix · width); SOUND and DIRTY name the current sound. 2 new factory patterns (14).
- A new 70-second video. All sound design is original: no samples, no copied riffs.

**In 1.1:** GEN is the first page (K1, the start page); DATA steps through the lines and ENTER writes a new one – the same gestures as every Vibe; a 60-second video; the manual rewritten in English and Spanish.

- `dfd-acid-engine.zip`: drop it onto the VIBE FM VST window.
- `dfd-acid-engine.wasm`: drop it onto the device in the VIBE FM Playground.
- `manual/`: the manual in English and Spanish.

It uses the 480 × 320 screen, the 16 pads as the steps, the four knobs plus A / B, IN 1 (sidechain and squelch), sample-exact MIDI out, CV / gate, the DAW's song position, the stage and the Editor.

Built and checked by GitHub Actions with the VIBE FM SDK (`vibe-check` passes). Tested by its owner in VIBE FM VST and in the Playground, and in the VIBE FM emulator.

DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · YUCATÁN, MÉXICO · Instagram @polaris.sound.lab · YouTube PolarisSoundLab
Free and open source (GPL-3.0) · Donate: https://www.paypal.com/donate/?business=drophlex%40gmail.com&currency_code=MXN
