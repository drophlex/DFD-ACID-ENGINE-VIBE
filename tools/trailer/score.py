# The trailer's score: the drum loop (our own synthesis), the kick for IN 1, and the Vibe's events, all on a 124 BPM grid.
import numpy as np, json, wave
SR = 48000; BPM = 124; BEAT = 60 / BPM; BAR = 4 * BEAT; S16 = BEAT / 4
BARS = 30; END = BARS * BAR; TOTAL = END + 4.2
N = int(TOTAL * SR)
rng = np.random.default_rng(7)
def T(bar, beat=0, s16=0): return bar * BAR + beat * BEAT + s16 * S16

def kick(punch=1.0):
    n = int(0.55 * SR); t = np.arange(n) / SR
    f = 46 + 160 * np.exp(-t * 38) + 60 * np.exp(-t * 300)
    ph = 2 * np.pi * np.cumsum(f) / SR
    a = np.exp(-t * 6.5) * (1 - np.exp(-t * 900))
    x = np.sin(ph) * a
    x += 0.35 * punch * rng.standard_normal(n) * np.exp(-t * 400)        # the click
    return np.tanh(x * 2.2) * 0.9
def clap():
    n = int(0.45 * SR); t = np.arange(n) / SR; x = rng.standard_normal(n)
    env = np.zeros(n)
    for d in (0, 0.011, 0.022, 0.031): env += (t >= d) * np.exp(-(t - d).clip(0) * 140) * 0.8
    env += (t >= 0.031) * np.exp(-(t - 0.031).clip(0) * 14) * 0.45
    y = np.convolve(x, [1, -0.97], 'same')                            # bright
    from numpy.fft import rfft, irfft
    X = rfft(y * env); fr = np.fft.rfftfreq(n, 1 / SR); X *= np.exp(-((fr - 1500) / 1400) ** 2) + 0.15
    return irfft(X, n) * 0.9
def hat(open_=False):
    n = int((0.32 if open_ else 0.06) * SR); t = np.arange(n) / SR
    x = rng.standard_normal(n); x = np.diff(np.concatenate([[0], x])); x = np.diff(np.concatenate([[0], x]))
    return x * np.exp(-t * (11 if open_ else 70)) * (0.13 if open_ else 0.11)
def crash():
    n = int(2.4 * SR); t = np.arange(n) / SR; x = rng.standard_normal(n); x = np.diff(np.concatenate([[0], x]))
    return x * np.exp(-t * 1.6) * 0.22
def riser(dur):
    n = int(dur * SR); t = np.arange(n) / SR; x = rng.standard_normal(n)
    # a rising band of noise: a moving one-pole high-pass
    y = np.zeros(n); lp = 0; a = 0
    for i in range(0, n, 64):
        k = i / n; fc = 300 * (40 ** k); g = 1 - np.exp(-2 * np.pi * fc / SR)
        seg = x[i:i + 64]; out = np.empty_like(seg)
        for j, v in enumerate(seg): lp += g * (v - lp); out[j] = v - lp
        y[i:i + 64] = out
    return y * (t / dur) ** 2 * 0.35
def sub_drop():
    n = int(2.5 * SR); t = np.arange(n) / SR; f = 30 + 70 * np.exp(-t * 2.5)
    return np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 1.3) * 0.8

L = np.zeros(N); R = np.zeros(N); KIN = np.zeros(N)
def put(x, t, pan=0.0, g=1.0, to_in=False):
    i = int(round(t * SR)); x = x[:max(0, N - i)]
    L[i:i + len(x)] += x * g * (1 - max(0, pan)); R[i:i + len(x)] += x * g * (1 + min(0, pan))
    if to_in: KIN[i:i + len(x)] += x * g
K, CL, HC, HO, CR = kick(), clap(), hat(), hat(True), crash()
for bar in range(BARS):
    sec = 'intro' if bar < 4 else 'house' if bar < 12 else 'techno' if bar < 16 else 'dirty' if bar < 24 else 'electro' if bar < 28 else 'peak'
    for b in range(4):
        if bar >= 2 and not (bar == 15 and b >= 2):
            put(K, T(bar, b), g=0.55 if bar < 4 else 1.0, to_in=True)
        if bar >= 4 and b in (1, 3) and not (bar == 15 and b == 3): put(CL, T(bar, b), g=0.75)
        if bar >= 4: put(HO, T(bar, b, 2), pan=0.25, g=0.9)
        if sec in ('dirty', 'peak', 'techno'):
            for s in (1, 3): put(HC, T(bar, b, s), pan=-0.3, g=0.9)
    if sec in ('dirty', 'peak') and bar % 2 == 1: put(CL, T(bar, 3, 2), g=0.5)   # a pickup clap
# the snare roll into the DIRTY LAB, the risers, the crashes
for i in range(8): put(CL, T(15, 2, i), g=0.25 + i * 0.07)
put(riser(2 * BAR), T(2), g=0.7); put(riser(BAR), T(15), g=1.0); put(riser(2 * BAR), T(26), g=0.8)
for bar in (4, 8, 12, 16, 24, 28): put(CR, T(bar), g=1.0)
put(K, T(30)); put(CR, T(30), g=1.3); put(sub_drop(), T(30), g=0.9, to_in=True)
pk = max(np.abs(L).max(), np.abs(R).max()); L /= pk; R /= pk; KIN /= np.abs(KIN).max()
def wav(fn, chans):
    a = np.clip(np.stack(chans, 1), -1, 1); a = (a * 32767).astype('<i2')
    with wave.open(fn, 'wb') as w: w.setnchannels(len(chans)); w.setsampwidth(2); w.setframerate(SR); w.writeframes(a.tobytes())
wav('drums.wav', [L, R]); wav('kick_in.wav', [KIN * 0.9])

# ---- the Vibe's events: [type, id, down, value]  (3 button, 4 encoder, 13 editor, 10 param)
EV = []
def ev(t, *e): EV.append({'t': round(t, 4), 'ev': list(e)})
def btn(t, i, hold=0.04): ev(t, 3, i, 1, 0); ev(t + hold, 3, i, 0, 0)
def enc(t, i, d): ev(t, 4, i, 0, d)
F = lambda k: k - 1                      # F1..F6 = 0..5
KP = lambda k: 9 + k                     # K1..K6 = 10..15 (pages GEN SOUND VOICE DIRTY FX SEQ)
SHIFT, PLAY, STOP = 6, 23, 22
VE1, VEA, VEB, VDATA = 0, 4, 5, 6
pre = 0.06                               # a hair before the bar: the change lands on the downbeat
# the start: GEN page, FILTER HOUSE, the filter shut, IN 1 = SIDECHAIN (FX page F6 once)
btn(0.01, KP(5)); btn(0.03, F(6)); btn(0.05, KP(1))
enc(0.07, VE1, 2)                        # ACID HOUSE -> FILTER HOUSE (its own sound)
enc(0.12, VEA, -44)                      # the cutoff way down
for i in range(64): enc(T(0) + 0.2 + i * (T(4) - 0.4) / 64, VEA, 0.9)   # it opens over four bars
# HOUSE: bars 4-11; at 8 ACID HOUSE with the resonance up, the cutoff breathing per bar
enc(T(8) - pre, VE1, -2); enc(T(8) - pre + 0.02, VEB, 16)
for bar in range(8, 12):
    for i in range(8): enc(T(bar) + i * BAR / 16, VEA, -3)
    for i in range(8): enc(T(bar) + BAR / 2 + i * BAR / 16, VEA, 3)
enc(T(10) - pre, VDATA, 1)
# TECHNO: bars 12-15
enc(T(12) - pre, VE1, 1); enc(T(14) - pre, VDATA, 3)
# the break: the DIRTY page, STUTTER held for the last two beats of bar 15
btn(T(15) - 0.2, KP(4)); ev(T(15, 2), 3, F(4), 1, 0); ev(T(16) - 0.03, 3, F(4), 0, 0)
# DIRTY LAB: one press, then DIRTY> every two bars, CRUSH for bars 20-21
btn(T(16) - pre, F(5))
for bar in (18, 20, 22): btn(T(bar) - pre, F(6))
btn(T(20) - pre + 0.03, F(2)); btn(T(22) - pre + 0.03, F(2))
# ELECTRO: the factory preset DFD / TALKING FILTH (SHIFT + F6 on GEN)
btn(T(24) - 0.3, KP(1)); ev(T(24) - pre - 0.02, 3, SHIFT, 1, 0); btn(T(24) - pre, F(6)); ev(T(24) - pre + 0.05, 3, SHIFT, 0, 0)
enc(T(26) - pre, VDATA, 1)
# PEAK: back to ACID TECHNO, the resonance up, FILL held for the last bar
enc(T(28) - pre, VE1, -12); enc(T(28) - pre + 0.02, VEB, 10)
btn(T(29) - 0.3, KP(2)); ev(T(29), 3, F(6), 1, 0); ev(T(30) - 0.02, 3, F(6), 0, 0)
EV.sort(key=lambda s: s['t'])
SECTIONS = [(0, 'intro'), (4, 'FILTER HOUSE'), (8, 'ACID HOUSE'), (12, 'ACID TECHNO'), (16, 'DIRTY LAB'), (24, 'TALKING FILTH'), (28, 'ACID TECHNO'), (30, 'end')]
json.dump({'seconds': TOTAL, 'bpm': BPM, 'end': END, 'steps': EV, 'input': 'kick_in.wav', 'sections': [(T(b), n) for b, n in SECTIONS]}, open('score.json', 'w'), indent=0)
print('total', TOTAL, 'events', len(EV))
