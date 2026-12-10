# The trailer

`docs/video/DFD-ACID-ENGINE-VIBE-trailer.mp4` – 62 seconds at 124 BPM. The acid is the Vibe itself (the released
`.wasm`, run block by block): its display, its stage and its pads are what it drew. The drums are a loop of our own
synthesis, and the kick goes into IN 1 (SIDECHAIN), so it ducks the acid the way it would on the device.

    python3 score.py                                    # drums.wav, kick_in.wav, score.json (the Vibe's button presses)
    node render.mjs dfd-acid-engine.wasm score.json     # vibe.wav, screen.mkv, stage.mkv, pads.json
    # mix: vibe x1.35 + drums x0.42 -> compressor, limiter, loudnorm -14 LUFS -> mix.wav
    python3 compose.py                                  # picture.mkv (pip install cairocffi opencv-python soundfile)
