// DFD ACID ENGINE · VIBE FM: the engine of the web version and the plug-in (engine/dfd_acid.h), unchanged, behind a small C API
// for the Vibe (main.c). Built freestanding (no libc, no heap, no exceptions); memset / memcpy come from the VIBE FM SDK.
// DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · MÉRIDA, YUCATÁN, MÉXICO · GPL-3.0-or-later
#include "../engine/dfd_acid.h"
#include "acid_engine.h"
using namespace dfd;

inline void *operator new(decltype(sizeof(0)), void *p) noexcept { return p; }   // placement new (no <new> without libc)
// The engine lives in zeroed memory (.bss: nothing in the .wasm, no constructor at load time) and is built in acid_init.
alignas(Engine) static unsigned char Emem[sizeof(Engine)];
static Engine &E = *reinterpret_cast<Engine *>(Emem);
alignas(Ladder) static unsigned char Smem[sizeof(Ladder)];
static Ladder &SQ = *reinterpret_cast<Ladder *>(Smem);   // IN 1 / IN 2 through the acid filter (SQUELCH)
static float sqCut = 500;

extern "C" {
void acid_init(float sr) { new (Emem) Engine(); new (Smem) Ladder(); E.init(sr); E.midiOut = true; SQ.reset(); }
void acid_process(float *l, float *r, int n) {
  const int want = (int)E.params[P_QUALITY], os = want <= 0 ? 1 : want == 1 ? 2 : 4;
  if (os != E.os) E.setQuality(want);                       // the quality changes here, in the audio flow
  int at = 0;
  while (at < n) { const int k = n - at > MAXBLOCK ? MAXBLOCK : n - at; E.process(l + at, r + at, k); at += k; }
}
void acid_squelch(const float *in, float *out, int n, float res) {   // the input through a ladder that follows the acid's filter
  const float target = E.tele[4] < 40 ? 40 : E.tele[4];
  const float step = (target - sqCut) / (float)(n > 0 ? n : 1);
  for (int i = 0; i < n; i++) { sqCut += step; out[i] = SQ.run(in[i] * 0.8f, sqCut, res, E.sr); }
}
void acid_param(int id, float v) {   // (the quality: only stored here – the audio flow switches it, see acid_process)
  if (id == P_QUALITY) { E.params[id] = (float)(int)(clampf(v, 0, 2) + 0.5f); return; }
  E.setParam(id, v);
}
float acid_param_get(int id) { return id >= 0 && id < P_COUNT ? E.params[id] : 0; }
int acid_param_count(void) { return P_COUNT; }
const char *acid_param_id(int i) { return PARAMS[i].id; }
const char *acid_param_name(int i) { return PARAMS[i].name; }
float acid_param_lo(int i) { return PARAMS[i].lo; }
float acid_param_hi(int i) { return PARAMS[i].hi; }
float acid_param_def(int i) { return PARAMS[i].def; }
int acid_param_steps(int i) { return PARAMS[i].steps; }
uint8_t *acid_pattern(int ab) { return (uint8_t *)E.pat[ab ? 1 : 0].s; }
void acid_set_len(int ab, int len) { E.pat[ab ? 1 : 0].len = clampi(len, 1, MAXSTEPS); }
int acid_len(int ab) { return E.pat[ab ? 1 : 0].len; }
void acid_play(void) { E.play(); }
void acid_stop(void) { E.stop(); }
int acid_playing(void) { return E.playing ? 1 : 0; }
void acid_host(double quarters, int running) { E.hostPosition(quarters, running != 0); }
void acid_live_on(int note, int vel) { E.liveNote(note, vel); }
void acid_live_off(int note) { E.liveOff(note); }
void acid_panic(void) { E.releaseAll(); }
const float *acid_tele(void) { return E.tele; }
const float *acid_scope(void) { return E.scope; }
int acid_scope_w(void) { return E.scopeW; }
int acid_nev(void) { return E.nev; }
void acid_ev(int i, int *at, uint8_t *st, uint8_t *d1, uint8_t *d2) { *at = E.ev[i].at; *st = E.ev[i].st; *d1 = E.ev[i].d1; *d2 = E.ev[i].d2; }
void acid_clear_ev(void) { E.nev = 0; }
void acid_midi_ch(int ch) { E.midiCh = ch & 15; }
int acid_step_size(void) { return (int)sizeof(Step); }
}
