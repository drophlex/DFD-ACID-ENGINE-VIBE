/* SPDX-License-Identifier: GPL-3.0-or-later
 * DFD ACID ENGINE – a native Vibe for VIBE FM (VIBE FM SDK 27). DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB ·
 * YUCATÁN, MÉXICO. Instagram @polaris.sound.lab · YouTube PolarisSoundLab · donate: PayPal drophlex@gmail.com
 *
 * One acid / dirty electro bass voice and its 16-step (up to 64) sequencer – the engine of the web version and the VST3 / AU
 * plug-in (engine/dfd_acid.h, unchanged) – and its pattern generator: 16 styles, 4 scales, 32 variations each, 19 sounds,
 * 12 factory patterns (tools/gen_vibe_tables.mjs evaluates generator/pattern.js, the web version's generator, so the notes are the web's).
 * What the FM-1 version could not: the 480 x 320 screen, 16 pads as the steps, the four knobs + A / B, MIDI out
 * (sample-exact), CV / gate out, the DAW's song position, IN 1 as a sidechain or through the acid filter (SQUELCH),
 * the stage (a big piano roll, the styles, an XY pad) and the Editor.
 *
 * Two flows (VIBE_PARALLEL_AUDIO): the audio flow owns the engine (acid_process, transport, live notes, MIDI / CV out);
 * the control flow owns the pages, the edit copy of the patterns and the generator. What crosses:
 *   - parameters: 32-bit floats written by the control flow only (acid_param), read by the audio;
 *   - the patterns: a swap (XP + pat_req / pat_ack): the control flow fills XP when the audio has taken the last one;
 *   - live notes: a ring (one writer, one reader);  PLAY / STOP: a wanted state + a counter;
 *   - what the screen shows (step, level, cutoff …): written by the audio only.
 */
#include "vibe.h"
#include "vibe_dsp.h"
#include "vibe_gfx.h"
#include "acid_engine.h"
#include "acid_tables.h"
/* (the VIBE FM SDK has these – vibe_sdk.c – without a header in the freestanding build) */
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);

VIBE_PARALLEL_AUDIO

#define VERSION "1.2.1"
#define MAXLEN 64
#define C_BG 0x0A0A0A
#define C_PANEL 0x161616
#define C_LINE 0x2A2A2A
#define C_DIM 0x6E6E6E
#define C_TXT 0xEDEDED
#define C_LIME 0xC1FF3A
#define C_ORANGE 0xFF6A1A
#define C_CYAN 0x3AD6FF
#define C_RED 0xFF2E4C
#define C_HAZ 0xFFD21A

/* ---------------------------------------------------------------------------------------------- parameters */
enum { X_STYLE = A_COUNT, X_SCALE, X_ROOT, X_VAR, X_INMODE, X_INAMT, X_MIDICH, X_MIDIOUT, X_KEYS, X_LEN, NPAR };
static vibe_param PL[NPAR];
static const char *GR[NPAR];
static const char *const CH_ONOFF[] = { "OFF", "ON" };
static const char *const CH_VOICE[] = { "ACID", "DIRTY", "FIDGET" };
static const char *const CH_OCT[] = { "-2", "-1", "0", "+1", "+2" };
static const char *const CH_STUT[] = { "1/4", "1/8", "1/16", "1/32" };
static const char *const CH_MOD[] = { "CHORUS", "FLANGER", "PHASER" };
static const char *const CH_DLY[] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2", "1/8T", "1/4D" };
static const char *const CH_Q[] = { "1x", "2x", "4x" };
static const char *const CH_IN[] = { "OFF", "SIDECHAIN", "SQUELCH", "BOTH" };
static const char *const CH_KEYS[] = { "TRANSPOSE", "PLAY" };
static const char *const CH_MIDI[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16" };
static const char *const CH_ROOT[] = { "C1", "C#1", "D1", "D#1", "E1", "F1", "F#1", "G1", "G#1", "A1", "A#1", "B1",
  "C2", "C#2", "D2", "D#2", "E2", "F2", "F#2", "G2", "G#2", "A2", "A#2", "B2", "C3" };
static const char *const NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static float pv[NPAR];                                  /* the control flow's copy of every value (what the engine has) */

static const char *grp(int i)
{
  if (i <= A_NOISE || i == A_VOICE || i == A_DETUNE || i == A_TUNE) return "SOUND \xC2\xB7 VOICE";
  if (i <= A_GLIDE) return "SOUND \xC2\xB7 FILTER";
  if (i <= A_VCADECAY) return "SOUND \xC2\xB7 DRIVE";
  if (i == A_PDROP || i == A_PDEC || i == A_FOLD || i == A_PUMP_ON || i == A_PUMP || i == A_GROWL || i == A_VOWEL || i == A_WIDTH) return "DIRTY \xC2\xB7 FILTH & PUMP";
  if (i <= A_RING_MIX) return "DIRTY \xC2\xB7 CRUSH & RING";
  if (i <= A_STUT_LEN) return "DIRTY \xC2\xB7 FILTH & PUMP";
  if (i <= A_MOD_MIX) return "FX \xC2\xB7 MOVEMENT";
  if (i <= A_COMP_MAKE) return "FX \xC2\xB7 COMPRESSOR";
  if (i <= A_REV_MIX) return "FX \xC2\xB7 SPACE";
  if (i == A_VOLUME || i == A_QUALITY || i == A_AUDIO || i == A_MUTE) return "FX \xC2\xB7 OUTPUT";
  return "SEQ \xC2\xB7 GROOVE";
}

static void params_build(void)
{
  for (int i = 0; i < A_COUNT; i++) {
    vibe_param *p = &PL[i];
    p->id = acid_param_id(i); p->name = acid_param_name(i);
    p->min = acid_param_lo(i); p->max = acid_param_hi(i); p->def = acid_param_def(i);
    p->steps = acid_param_steps(i); p->unit = ""; p->choices = 0;
    if (p->steps == 2) p->choices = CH_ONOFF;
    GR[i] = grp(i);
  }
  PL[A_CUTOFF].unit = "Hz"; PL[A_RING_FREQ].unit = "Hz"; PL[A_MOD_RATE].unit = "Hz"; PL[A_VOLUME].unit = "dB";
  PL[A_COMP_THR].unit = "dB"; PL[A_COMP_MAKE].unit = "dB"; PL[A_BPM].unit = "BPM"; PL[A_TUNE].unit = "st"; PL[A_TRANSPOSE].unit = "st";
  PL[A_PDROP].unit = "st"; PL[A_DECAY].unit = "s"; PL[A_GLIDE].unit = "s"; PL[A_VCADECAY].unit = "s"; PL[A_PDEC].unit = "s";
  PL[A_VOICE].choices = CH_VOICE; PL[A_OCT].choices = CH_OCT; PL[A_STUT_LEN].choices = CH_STUT; PL[A_MOD_TYPE].choices = CH_MOD;
  PL[A_DLY_TIME].choices = CH_DLY; PL[A_QUALITY].choices = CH_Q;
  PL[A_SEED].steps = 0;
  static const vibe_param X[NPAR - A_COUNT] = {
    { "gen_style", "Style", 0, ACID_NSTY - 1, 0, "", ACID_NSTY, ACID_STY_NAME },
    { "gen_scale", "Scale", 0, ACID_NSCL - 1, 0, "", ACID_NSCL, ACID_SCL_NAME },
    { "gen_root", "Root", 24, 48, 36, "", 25, CH_ROOT },
    { "gen_var", "Variation", 1, ACID_NSEED, 1, "", ACID_NSEED, 0 },
    { "in_mode", "Input", 0, 3, 0, "", 4, CH_IN },
    { "in_amount", "Input Amount", 0, 1, 0.6f, "", 0, 0 },
    { "midi_ch", "MIDI Channel", 1, 16, 1, "", 16, CH_MIDI },
    { "midi_out", "MIDI Out", 0, 1, 1, "", 2, CH_ONOFF },
    { "keys_mode", "Keys", 0, 1, 0, "", 2, CH_KEYS },
    { "length", "Length", 1, MAXLEN, 16, "steps", 0, 0 },
  };
  for (int i = A_COUNT; i < NPAR; i++) { PL[i] = X[i - A_COUNT]; GR[i] = i <= X_VAR || i == X_LEN ? "SEQ \xC2\xB7 GENERATOR" : i <= X_INAMT ? "FX \xC2\xB7 INPUT" : "SEQ \xC2\xB7 MIDI & KEYS"; }
  for (int i = 0; i < NPAR; i++) pv[i] = PL[i].def;
}

/* ---------------------------------------------------------------------------------------------- shared between the flows */
static acid_step XP[2][MAXLEN];                         /* the swap: filled by the control flow, taken by the audio */
static volatile int xlen[2] = { 16, 16 };
static volatile int pat_req, pat_ack;                   /* control counts up; audio acknowledges */
static volatile int run_want, run_req;                  /* PLAY: the wanted state, a counter */
static int run_done;
typedef struct { uint8_t on, note, vel, pad; } live_t;
static live_t LQ[64];
static volatile int lq_w, lq_r;
static volatile int a_step = -1, a_playing, a_host;     /* the audio's: for the screen */
static volatile float a_level, a_cut, a_inlevel, a_bpm;
static volatile int midi_on = 1, midi_ch, in_mode;      /* the control flow's */
static volatile float in_amt = 0.6f;
static float SR;

/* ---------------------------------------------------------------------------------------------- the control flow's state */
static acid_step ED[2][MAXLEN];                         /* the patterns being edited (A, B) */
static int elen = 16, edit_ab, sel, page, shift, help, about, rec, push_due, save_due;
static int lock_notes, lock_rhythm, sound_idx = 0, preset_idx = -1, last_style_sound = -1;
static uint64_t save_at;
static int SK[ACID_NSKEY];                              /* the generator's sound keys -> engine parameter ids */
static uint32_t rs = 0x2545F491u;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static float rndf(void) { return (rnd() >> 8) * (1.0f / 16777216.0f); }
static void mark_save(void) { save_due = 1; save_at = vibe_frames() + (uint64_t)(SR * 2); }

static void push_pattern(void)                          /* hand the edit copy to the audio (when it took the last one) */
{
  push_due = 1;
  if (pat_req != pat_ack) return;                       /* not yet: tried again at the next event / frame */
  for (int ab = 0; ab < 2; ab++) for (int i = 0; i < MAXLEN; i++) XP[ab][i] = ED[ab][i];
  xlen[0] = elen; xlen[1] = elen;
  VIBE_RELEASE();
  pat_req++; push_due = 0;
}
static void changed(void) { push_pattern(); mark_save(); }

/* a parameter changed here (a knob, a key): the engine, the host (the DAW records it) */
static void setp(int i, float v)
{
  const vibe_param *p = &PL[i];
  v = vd_clamp(v, p->min, p->max);
  if (p->steps > 1) v = (float)(int)(v + (v >= 0 ? 0.5f : -0.5f));
  pv[i] = v; vibe_param_set(i, v);
  if (i < A_COUNT) acid_param(i, v);
  else if (i == X_MIDIOUT) midi_on = v > 0.5f;
  else if (i == X_MIDICH) midi_ch = (int)v - 1;
  else if (i == X_INMODE) { in_mode = (int)v; if (in_mode) vibe_request(VIBE_REQ_AUDIO_INPUT); }
  else if (i == X_INAMT) in_amt = v;
  else if (i == X_LEN) { elen = (int)v; if (sel >= elen) sel = elen - 1; changed(); }
  if (i == A_BPM) vibe_tempo_set(v);
  mark_save();
}
static float getp(int i) { return pv[i]; }
static void togglep(int i) { setp(i, getp(i) > 0.5f ? 0 : 1); }

/* ---------------------------------------------------------------------------------------------- the generator (web/pattern.js) */
static void step_from(acid_step *d, const uint8_t *b, int root)
{
  int n = (int8_t)b[0] + root - ACID_ROOT;
  while (n < 24) n += 12; while (n > 96) n -= 12;
  d->note = (int8_t)n; d->flags = b[1]; d->gate = b[2]; d->vel = b[3]; d->ratchet = b[4]; d->prob = b[5]; d->cond = b[6]; d->micro = (int8_t)b[7];
}
static int snap(int semi, int scl)
{
  int o = semi >= 0 ? semi / 12 : -((-semi + 11) / 12), pc = semi - o * 12, best = 0, d = 99;
  for (int k = 0; k < 8 && ACID_SCL[scl][k] >= 0; k++) { int dd = ACID_SCL[scl][k] - pc; if (dd < 0) dd = -dd; if (dd < d) { d = dd; best = ACID_SCL[scl][k]; } }
  return o * 12 + best;
}
static int pick(int sty)
{
  int t = 0; for (int k = 0; k < 12; k++) t += ACID_PAL[sty][k].w;
  int x = (int)(rndf() * (float)t);
  for (int k = 0; k < 12; k++) { x -= ACID_PAL[sty][k].w; if (x < 0 && ACID_PAL[sty][k].w) return ACID_PAL[sty][k].semi; }
  return 0;
}
static void mutate(acid_step *s, int n, float amount)   /* the web's mutate(): new notes from the style's own palette */
{
  int sty = (int)getp(X_STYLE), scl = (int)getp(X_SCALE), root = (int)getp(X_ROOT);
  for (int i = 0; i < n; i++) {
    acid_step *x = &s[i];
    if (!lock_notes && i % 16 && rndf() < amount * 0.5f) { int nn = root + snap(pick(sty), scl); while (nn < 24) nn += 12; while (nn > 96) nn -= 12; x->note = (int8_t)nn; }
    if (!lock_rhythm && i % 16 && rndf() < amount * 0.3f) x->flags ^= AS_ON;
    if (rndf() < amount * 0.58f) x->flags ^= AS_ACC;
    if (rndf() < amount * 0.3f) { int can = i > 0 && (s[i - 1].flags & AS_ON) && s[i - 1].note != x->note; if ((x->flags & AS_SLIDE) || !can) x->flags &= ~AS_SLIDE; else x->flags |= AS_SLIDE; }
    if (!lock_rhythm && rndf() < amount * 0.22f) x->ratchet = x->ratchet == 1 ? (uint8_t)(2 + (rnd() % 3)) : 1;
    if (rndf() < amount * 0.2f) { int g = x->gate + (int)((rndf() - 0.5f) * 40); x->gate = (uint8_t)(g < 10 ? 10 : g > 100 ? 100 : g); }
    if (i == 0) x->flags &= ~(AS_SLIDE | AS_TIE);
    x->vel = (x->flags & AS_ACC) ? 127 : (x->vel > 110 ? 104 : x->vel);
  }
}
static void generate(void)                              /* the current style / scale / root / variation into the edited pattern */
{
  int sty = (int)getp(X_STYLE), scl = (int)getp(X_SCALE), root = (int)getp(X_ROOT), var = (int)getp(X_VAR) - 1;
  acid_step *d = ED[edit_ab], old[MAXLEN];
  for (int i = 0; i < MAXLEN; i++) old[i] = d[i];
  for (int i = 0; i < 16; i++) step_from(&d[i], ACID_PAT[sty][scl][var][i], root);
  for (int b = 16; b < MAXLEN; b += 16) {                /* longer lines: the same motif, a little different each bar */
    for (int i = 0; i < 16; i++) d[b + i] = d[i];
    rs = 0x9E3779B9u ^ (uint32_t)(sty * 131 + var * 977 + b);
    mutate(&d[b], 16, b == 48 ? 0.32f : 0.18f);
  }
  for (int i = 0; i < MAXLEN; i++) {                     /* the locks (the web's applyLock) */
    if (lock_notes) d[i].note = old[i].note;
    if (lock_rhythm) { d[i].flags = (uint8_t)((d[i].flags & ~(AS_ON | AS_TIE)) | (old[i].flags & (AS_ON | AS_TIE))); d[i].gate = old[i].gate; d[i].ratchet = old[i].ratchet; }
  }
  preset_idx = -1; changed();
}
static void apply_sound(int k)                          /* one of the 19 sounds: its keys, the rest of the sound keys at default */
{
  if (k < 0 || k >= ACID_NSND) return;
  for (int j = 0; j < ACID_NSKEY; j++) if (SK[j] >= 0) setp(SK[j], (ACID_SND[k].has >> j) & 1 ? ACID_SND[k].v[j] : PL[SK[j]].def);
  sound_idx = k;
}
static void set_style(int sty, int with_sound)
{
  setp(X_STYLE, (float)sty);
  if (with_sound && sty != last_style_sound) { apply_sound(ACID_STY_SOUND[sty]); last_style_sound = sty; if (!a_host) setp(A_BPM, ACID_STY_BPM[sty]); }
  generate();
}
static int pid(const char *id) { for (int i = 0; i < A_COUNT; i++) if (!strcmp(acid_param_id(i), id)) return i; return -1; }
static void load_preset(int k)
{
  const acid_preset_t *p = &ACID_PRE[k];
  for (int i = 0; i < A_COUNT; i++) if (i != A_BPM && i != A_QUALITY && i != A_VOLUME && i != A_AUDIO && i != A_MORPH && i != A_SWING) setp(i, PL[i].def);
  for (int j = 0; j < 24 && p->keys[j]; j++) { int i = pid(p->keys[j]); if (i >= 0) setp(i, p->vals[j]); }
  if (!a_host) setp(A_BPM, p->bpm);
  setp(X_STYLE, p->style); last_style_sound = p->style;
  for (int i = 0; i < 16; i++) step_from(&ED[0][i], p->pat[i], ACID_ROOT);
  for (int b = 16; b < MAXLEN; b += 16) for (int i = 0; i < 16; i++) ED[0][b + i] = ED[0][i];
  for (int i = 0; i < MAXLEN; i++) ED[1][i] = ED[0][i];
  rs = 0x51ED27u + (uint32_t)k; mutate(ED[1], MAXLEN, 0.3f);
  preset_idx = k; changed();
}
static void dirty_go(void)                              /* the DIRTY LAB in one press: a dirty style, a dirty sound, a new line */
{
  int sty = ACID_NSTY_MAIN + (int)(rnd() % (ACID_NSTY - ACID_NSTY_MAIN));
  setp(X_VAR, (float)(1 + rnd() % ACID_NSEED)); setp(X_SCALE, 0);
  apply_sound(ACID_NSTY_MAIN + (int)(rnd() % (ACID_NSND - ACID_NSTY_MAIN)));
  last_style_sound = sty; setp(X_STYLE, (float)sty); setp(A_PUMP_ON, 1);
  generate();
}

/* ---------------------------------------------------------------------------------------------- storage (patterns, pages) */
typedef struct { uint32_t magic; int16_t len, edit_ab, sel, page, lock_n, lock_r, sound, preset; acid_step p[2][MAXLEN]; } saved_t;
#define MAGIC 0xDFDAC1D1u
static void save_now(void)
{
  static saved_t s;
  s.magic = MAGIC; s.len = (int16_t)elen; s.edit_ab = (int16_t)edit_ab; s.sel = (int16_t)sel; s.page = (int16_t)page;
  s.lock_n = (int16_t)lock_notes; s.lock_r = (int16_t)lock_rhythm; s.sound = (int16_t)sound_idx; s.preset = (int16_t)preset_idx;
  for (int ab = 0; ab < 2; ab++) for (int i = 0; i < MAXLEN; i++) s.p[ab][i] = ED[ab][i];
  vibe_store_write("state.bin", &s, (int)sizeof s);
  save_due = 0;
}
static int load_saved(void)
{
  static saved_t s;
  if (vibe_store_read("state.bin", &s, (int)sizeof s) != (int)sizeof s || s.magic != MAGIC) return 0;
  elen = s.len < 1 || s.len > MAXLEN ? 16 : s.len; edit_ab = s.edit_ab & 1; sel = s.sel % elen; page = s.page % 6;
  lock_notes = s.lock_n; lock_rhythm = s.lock_r; sound_idx = s.sound; preset_idx = s.preset;
  for (int ab = 0; ab < 2; ab++) for (int i = 0; i < MAXLEN; i++) ED[ab][i] = s.p[ab][i];
  return 1;
}

/* ---------------------------------------------------------------------------------------------- pages */
enum { PG_GEN, PG_SOUND, PG_VOICE, PG_DIRTY, PG_FX, PG_SEQ };   /* (1.1: GEN first – the start page is K1) */
static const char *const PG_NAME[6] = { "GEN", "SOUND", "VOICE", "DIRTY", "FX", "SEQ" };
static const uint32_t PG_COL[6] = { C_ORANGE, C_LIME, C_CYAN, C_HAZ, 0xB07CFF, 0xFFFFFF };
/* the knobs of each page: row 1 (encoders 1-4), row 2 (SHIFT + encoders 1-4); -1 = a SEQ step value */
static const int KNOB[6][8] = {
  { X_STYLE, X_SCALE, X_ROOT, X_VAR, A_BPM, A_SWING, A_MORPH, A_HUMAN },
  { A_CUTOFF, A_RES, A_ENVMOD, A_DECAY, A_ACCENT, A_GLIDE, A_DRIVE, A_DRIVE2 },
  { A_WAVE, A_PW, A_SUB, A_NOISE, A_DETUNE, A_VCADECAY, A_PDEC, A_TONE },
  { A_FOLD, A_GROWL, A_VOWEL, A_PUMP, A_PDROP, A_CRUSH_BITS, A_CRUSH_MIX, A_WIDTH },
  { A_DLY_MIX, A_DLY_FB, A_DLY_TIME, A_REV_MIX, A_MOD_MIX, A_MOD_RATE, X_INAMT, A_VOLUME },
  { -1, -2, -3, -4, -5, -6, -7, X_LEN },
};
static const char *const SEQ_NAME[7] = { "NOTE", "GATE", "VELOCITY", "RATCHET", "CHANCE", "CONDITION", "MICRO" };
static const uint8_t CONDS[16] = { 0, 1, 2, 3, 4, 16, 24, 17, 25, 33, 18, 26, 34, 42, 22, 78 };
static const char *const COND_NAME[16] = { "ALWAYS", "FILL", "!FILL", "1ST", "!1ST", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "1:8", "8:8" };
static const char *const SOFT[6][6] = {
  { "GEN", "MUTATE", "LOCK N", "LOCK R", "MAKE B", "PRESET" },
  { "VOICE", "SAW/SQ", "SOUND<", "SOUND>", "QUALITY", "FILL" },
  { "VOICE", "OCT -", "OCT +", "MUTE", "KEYS", "MIDI" },
  { "PUMP", "CRUSH", "RING", "STUTTER", "DIRTY!", "DIRTY>" },
  { "DELAY", "REVERB", "MOD", "DYN", "COMP", "INPUT" },
  { "ACCENT", "SLIDE", "TIE", "A / B", "PAGE", "REST" },
};
static int soft_lit(int f)                              /* a soft key's light: its toggle is on */
{
  switch (page) {
  case PG_SOUND: return f == 0 ? getp(A_VOICE) > 0 : f == 1 ? getp(A_WAVE) > 0.5f : f == 4 ? getp(A_QUALITY) > 1 : f == 5 ? getp(A_FILL) > 0.5f : 0;
  case PG_VOICE: return f == 3 ? getp(A_MUTE) > 0.5f : f == 4 ? getp(X_KEYS) > 0.5f : f == 5 ? midi_on : 0;
  case PG_DIRTY: return f == 0 ? getp(A_PUMP_ON) > 0.5f : f == 1 ? getp(A_CRUSH_ON) > 0.5f : f == 2 ? getp(A_RING_ON) > 0.5f : f == 3 ? getp(A_STUT_ON) > 0.5f : 0;
  case PG_GEN: return f == 2 ? lock_notes : f == 3 ? lock_rhythm : 0;
  case PG_FX: return f == 0 ? getp(A_DLY_ON) > 0.5f : f == 1 ? getp(A_REV_ON) > 0.5f : f == 2 ? getp(A_MOD_ON) > 0.5f : f == 3 ? getp(A_DYN_ON) > 0.5f : f == 4 ? getp(A_COMP_ON) > 0.5f : f == 5 ? in_mode > 0 : 0;
  case PG_SEQ: { const acid_step *s = &ED[edit_ab][sel]; return f == 0 ? (s->flags & AS_ACC) != 0 : f == 1 ? (s->flags & AS_SLIDE) != 0 : f == 2 ? (s->flags & AS_TIE) != 0 : f == 3 ? edit_ab : f == 5 ? !(s->flags & AS_ON) : 0; }
  }
  return 0;
}
static void soft_press(int f, int down)
{
  if (page == PG_SOUND && f == 5) { setp(A_FILL, down ? 1 : 0); return; }        /* FILL: held */
  if (page == PG_DIRTY && f == 3) { setp(A_STUT_ON, down ? 1 : 0); return; }     /* STUTTER: held */
  if (!down) return;
  acid_step *s = &ED[edit_ab][sel];
  switch (page) {
  case PG_SOUND:
    if (f == 0) setp(A_VOICE, (float)(((int)getp(A_VOICE) + 1) % 3));
    if (f == 1) setp(A_WAVE, getp(A_WAVE) > 0.5f ? 0 : 1);
    if (f == 2) apply_sound((sound_idx + ACID_NSND - 1) % ACID_NSND);
    if (f == 3) apply_sound((sound_idx + 1) % ACID_NSND);
    if (f == 4) setp(A_QUALITY, (float)(((int)getp(A_QUALITY) + 1) % 3));
    break;
  case PG_VOICE:
    if (f == 0) setp(A_VOICE, (float)(((int)getp(A_VOICE) + 1) % 3));
    if (f == 1) setp(A_OCT, getp(A_OCT) - 1);
    if (f == 2) setp(A_OCT, getp(A_OCT) + 1);
    if (f == 3) togglep(A_MUTE);
    if (f == 4) togglep(X_KEYS);
    if (f == 5) togglep(X_MIDIOUT);
    break;
  case PG_DIRTY:
    if (f == 0) togglep(A_PUMP_ON);
    if (f == 1) togglep(A_CRUSH_ON);
    if (f == 2) togglep(A_RING_ON);
    if (f == 4) dirty_go();
    if (f == 5) apply_sound(sound_idx < ACID_NSTY_MAIN || sound_idx + 1 >= ACID_NSND ? ACID_NSTY_MAIN : sound_idx + 1);
    break;
  case PG_GEN:
    if (f == 0) { setp(X_VAR, (float)(1 + rnd() % ACID_NSEED)); generate(); }
    if (f == 1) { rs ^= (uint32_t)vibe_frames() * 2654435761u; mutate(ED[edit_ab], elen, 0.38f); changed(); }
    if (f == 2) { lock_notes = !lock_notes; mark_save(); }
    if (f == 3) { lock_rhythm = !lock_rhythm; mark_save(); }
    if (f == 4) { for (int i = 0; i < MAXLEN; i++) ED[1][i] = ED[0][i]; rs ^= (uint32_t)vibe_frames(); mutate(ED[1], elen, 0.3f); changed(); }
    if (f == 5) load_preset(shift ? (preset_idx <= 0 ? ACID_NPRE - 1 : preset_idx - 1) : (preset_idx + 1) % ACID_NPRE);
    break;
  case PG_FX:
    if (f == 0) togglep(A_DLY_ON);
    if (f == 1) togglep(A_REV_ON);
    if (f == 2) { if (shift) setp(A_MOD_TYPE, (float)(((int)getp(A_MOD_TYPE) + 1) % 3)); else togglep(A_MOD_ON); }
    if (f == 3) togglep(A_DYN_ON);
    if (f == 4) togglep(A_COMP_ON);
    if (f == 5) setp(X_INMODE, (float)((in_mode + 1) % 4));
    break;
  case PG_SEQ:
    if (f == 0) { s->flags ^= AS_ACC; s->vel = (s->flags & AS_ACC) ? 127 : 100; }
    if (f == 1) s->flags ^= AS_SLIDE;
    if (f == 2) s->flags ^= AS_TIE;
    if (f == 3) edit_ab ^= 1;
    if (f == 4) sel = (sel / 16 + 1) * 16 < elen ? (sel / 16 + 1) * 16 : 0;
    if (f == 5) { if (shift) { for (int i = 0; i < MAXLEN; i++) ED[edit_ab][i].flags = 0; } else s->flags ^= AS_ON; }
    changed();
    break;
  }
}
static void seq_knob(int k, float d)                    /* the selected step's values (SEQ page) */
{
  acid_step *s = &ED[edit_ab][sel];
  int v;
  switch (k) {
  case 0: v = s->note + (int)d; s->note = (int8_t)(v < 12 ? 12 : v > 108 ? 108 : v); s->flags |= AS_ON; break;
  case 1: v = s->gate + (int)(d * 5); s->gate = (uint8_t)(v < 5 ? 5 : v > 100 ? 100 : v); break;
  case 2: v = s->vel + (int)(d * 4); s->vel = (uint8_t)(v < 1 ? 1 : v > 127 ? 127 : v); break;
  case 3: v = s->ratchet + (int)d; s->ratchet = (uint8_t)(v < 1 ? 1 : v > 8 ? 8 : v); break;
  case 4: v = s->prob + (int)(d * 5); s->prob = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
  case 5: { int c = 0; for (int j = 0; j < 16; j++) if (CONDS[j] == s->cond) c = j; c += (int)d; c = c < 0 ? 0 : c > 15 ? 15 : c; s->cond = CONDS[c]; break; }
  case 6: v = s->micro + (int)(d * 5); s->micro = (int8_t)(v < -50 ? -50 : v > 50 ? 50 : v); break;
  }
  changed();
}
static float acc_enc[8];
static void knob(int k, float det)                      /* encoder k (0-3), row 2 with SHIFT */
{
  int slot = k + (shift ? 4 : 0), i = KNOB[page][slot];
  if (i < 0) {
    acc_enc[slot] += det; int d = (int)acc_enc[slot]; if (!d) return; acc_enc[slot] -= (float)d;
    seq_knob(-i - 1, (float)d); return;
  }
  const vibe_param *p = &PL[i];
  if (p->steps > 1 || i == X_LEN) {
    acc_enc[slot] += det; int d = (int)acc_enc[slot]; if (!d) return; acc_enc[slot] -= (float)d;
    setp(i, getp(i) + (float)d);
    if (i == X_STYLE) set_style((int)getp(X_STYLE), 1);
    else if (i == X_SCALE || i == X_ROOT || i == X_VAR) generate();
    return;
  }
  if (i == A_CUTOFF || i == A_RING_FREQ) setp(i, getp(i) * vd_exp2(det / 24.0f));
  else if (i == A_BPM) setp(i, getp(i) + det);
  else setp(i, getp(i) + det * (p->max - p->min) / 100.0f);
}

/* ---------------------------------------------------------------------------------------------- init */
static uint16_t STAGE[960 * 540];
static int stage_drag = -1;
static int crv_steps(const char *tab, const char *card, float *pts, int max)   /* the Editor's graph: the line */
{
  (void)tab; (void)card; int n = elen < max ? elen : max;
  for (int i = 0; i < n; i++) pts[i] = (ED[edit_ab][i].flags & AS_ON) ? vd_clamp((ED[edit_ab][i].note - 24) / 48.0f, 0.04f, 1) : 0;
  return n;
}
static const vibe_card CARDS[] = {
  { "FILTER", 6, "the acid: cutoff, resonance, envelope, accent, slide" }, { "VOICE", 6, "ACID saw / square, DIRTY 7-saw wall, FIDGET" },
  { "DRIVE", 6, 0 }, { "FILTH & PUMP", 6, "the DIRTY LAB: wavefold, pitch zap, sidechain pump, stutter" }, { "CRUSH & RING", 6, 0 },
  { "GENERATOR", 6, "16 styles x 4 scales x 32 variations - GEN, MUTATE on the device" }, { "GROOVE", 6, 0 }, { "MIDI & KEYS", 6, 0 },
  { "MOVEMENT", 6, 0 }, { "SPACE", 6, 0 }, { "COMPRESSOR", 6, 0 }, { "INPUT", 6, "IN 1: SIDECHAIN ducks the acid, SQUELCH plays it through the acid filter" },
  { "OUTPUT", 6, "DARK FUNK DURCAL DESIGN - POLARIS SOUND LAB, YUCATAN - donate: PayPal drophlex@gmail.com" },
};
void vibe_on_init(float sample_rate)
{
  SR = sample_rate;
  acid_init(sample_rate);
  params_build();
  vibe_notes(VIBE_NOTES);
  vibe_params(PL, NPAR);
  vibe_param_groups(GR);
  vibe_editor_cards(CARDS, (int)(sizeof CARDS / sizeof CARDS[0]));
  vibe_editor_accent(C_LIME);
  vibe_editor_tab_color("SOUND", C_LIME); vibe_editor_tab_color("DIRTY", C_HAZ); vibe_editor_tab_color("FX", 0xB07CFF); vibe_editor_tab_color("SEQ", C_ORANGE);
  vibe_editor_control(A_CUTOFF, VIBE_CTL_XY_X); vibe_editor_control(A_RES, VIBE_CTL_XY_Y);
  vibe_editor_control(A_TONE, VIBE_CTL_BIPOLAR); vibe_editor_control(A_TUNE, VIBE_CTL_BIPOLAR); vibe_editor_control(A_TRANSPOSE, VIBE_CTL_BIPOLAR);
  vibe_editor_control(X_STYLE, VIBE_CTL_MENU); vibe_editor_control(X_SCALE, VIBE_CTL_MENU); vibe_editor_control(X_ROOT, VIBE_CTL_MENU); vibe_editor_control(A_VOICE, VIBE_CTL_MENU);
  vibe_editor_curve("GENERATOR", crv_steps);
  vibe_param_help(A_FOLD, "Filth: a wavefolder after the filter - the dirty electro growl");
  vibe_param_help(A_PUMP, "How deep the sidechain pump ducks on every beat");
  vibe_param_help(A_GROWL, "Growl: a formant filter that makes the bass talk, opened by the envelope and the accent");
  vibe_param_help(A_VOWEL, "The growl's vowel at rest: u - o - a - e - i");
  vibe_param_help(A_WIDTH, "Stereo width for the saw walls; folds back to mono cleanly");
  vibe_param_help(X_INMODE, "IN 1: SIDECHAIN = your kick ducks the acid; SQUELCH = your signal through the acid filter, in time");
  vibe_param_help(A_PDROP, "Each note starts this many semitones high and falls: the zap");
  vibe_editor_button("GENERATOR", "GEN", 1); vibe_editor_button("GENERATOR", "MUTATE", 2); vibe_editor_button("FILTH & PUMP", "DIRTY!", 3);
  vibe_tempo_set(PL[A_BPM].def);
  vibe_clock_out(1);
  vibe_stage(STAGE, 960, 540, C_BG, 0);
  vf_mode(VF_ON_HOLD); vf_clicks(1);   /* (1.1: DATA turns the variation – the pattern, as on every Vibe; ENTER held = FOCUS) */
  for (int j = 0; j < ACID_NSKEY; j++) SK[j] = pid(ACID_SKEY[j]);
  if (!load_saved()) { apply_sound(0); last_style_sound = 0; load_preset(0); page = PG_GEN; }   /* it plays at once: NIGHT SIGNAL */
  push_pattern();
  vibe_label(VB_PLAY, "PLAY"); vibe_label(VB_STOP, "STOP"); vibe_label(VB_REC, "STEP");
  for (int k = 0; k < 6; k++) vibe_label(VB_K1 + k, PG_NAME[k]);
}

/* ---------------------------------------------------------------------------------------------- events */
static void live(int on, int note, int vel)
{
  int w = lq_w, nx = (w + 1) & 63; if (nx == lq_r) return;
  LQ[w].on = (uint8_t)on; LQ[w].note = (uint8_t)note; LQ[w].vel = (uint8_t)vel;
  VIBE_RELEASE(); lq_w = nx;
}
static void pad_hit(int i)
{
  int st = (sel / 16) * 16 + i; if (st >= elen) return;
  acid_step *s = &ED[edit_ab][st];
  if (shift) s->flags ^= AS_ACC;
  else if (page != PG_SEQ || st == sel) s->flags ^= AS_ON;
  sel = st; changed();
}
static void tab_touch(int x) { int p = x / 80; if (p >= 0 && p < 6) page = p; }
/* 1.2.5 (README: Touch): what you see can be tapped – the same geometry as the drawing (header tabs 80 px, the info row
   under it, the lane at draw_lane(16, 66, 448, 110)); each tap does what the key / encoder there does. */
static void next_line(void) { setp(X_VAR, (float)(((int)getp(X_VAR)) % ACID_NSEED + 1)); generate(); }
static void play_toggle(void);
static void touch_down(int x, int y)
{
  if (y < 34) { tab_touch(x); return; }
  if (y < 66) {                                              /* the info row: the name, BPM, A / B, PLAY */
    if (x >= 400) play_toggle();
    else if (x >= 300 && x < 345) { edit_ab ^= 1; changed(); }
    else if (x < 290) next_line();                           /* as DATA: the next line */
    return;
  }
  if (y < 176 && x >= 16 && x < 16 + 448) {                 /* a step of the lane: select it (and open SEQ); */
    int st = (sel / 16) * 16 + (x - 16) / 28;                /* on SEQ, a tap on the selected step = ENTER    */
    if (st >= elen) return;
    if (page == PG_SEQ && st == sel) ED[edit_ab][sel].flags ^= AS_ON; else { sel = st; page = PG_SEQ; }
    changed(); return;
  }
}
static void stage_event(const vibe_event *e);
static void play_toggle(void) { if (a_host) return; run_want = !(run_want); VIBE_RELEASE(); run_req++; }

void vibe_on_event(const vibe_event *e)
{
  if (push_due) push_pattern();
  if (help || about) {
    if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_HOME || e->id == VB_RETURN || e->id == VB_MENU)) { help = about = 0; }
    if (e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PARAM && e->type != VIBE_EV_SAVE && e->type != VIBE_EV_TRANSPORT) return;
  }
  int id, r = vf_event(e, &id);
  if (r != VF_NO) return;
  switch (e->type) {
  case VIBE_EV_NOTE: {
    int n = e->id, v = (int)(e->value * 127.0f); if (v < 1) v = 1;
    if (e->down && rec) {                                /* STEP: the key writes the selected step and moves on */
      acid_step *s = &ED[edit_ab][sel]; s->note = (int8_t)n; s->flags |= AS_ON; if (v > 112) s->flags |= AS_ACC;
      sel = (sel + 1) % elen; changed();
      if (!a_playing) live(1, n, v);
    } else if (e->down && a_playing && getp(X_KEYS) < 0.5f) {   /* TRANSPOSE: the line follows the key (C3 = as written) */
      setp(A_TRANSPOSE, (float)(n - 48));
    } else live(e->down, n, v);
    break;
  }
  case VIBE_EV_PAD: if (e->down) pad_hit(e->id); break;
  case VIBE_EV_ENCODER:
    if (e->id <= VE_4) knob(e->id, e->value);
    else if ((e->id == VE_A || e->id == VE_B) && page == PG_SEQ) {   /* 1.2.2: the SEQ page works from the knobs alone (no pads):  */
      static float sacc[2]; int w = e->id == VE_B; sacc[w] += e->value;            /* A = the step (1–64, the view follows its   */
      int d = (int)sacc[w]; sacc[w] -= (float)d;                                    /* 16-step block), B = that step's note;      */
      if (shift) { if (w) setp(A_RES, getp(A_RES) + e->value * 0.01f); else setp(A_CUTOFF, getp(A_CUTOFF) * vd_exp2(e->value / 24.0f)); }
      else if (d && !w) { sel = ((sel + d) % elen + elen) % elen; changed(); }      /* SHIFT + A / B: cutoff / resonance          */
      else if (d) { acid_step *s = &ED[edit_ab][sel]; int v = s->note + d; s->note = (int8_t)(v < 12 ? 12 : v > 108 ? 108 : v);
        s->flags |= AS_ON; changed(); if (!a_playing) { live(1, s->note, 100); live(0, s->note, 0); } }
    }
    else if (e->id == VE_A) { if (shift) setp(A_VOLUME, getp(A_VOLUME) + e->value * 0.5f); else setp(A_CUTOFF, getp(A_CUTOFF) * vd_exp2(e->value / 24.0f)); }
    else if (e->id == VE_DATA) { static float dacc; dacc += e->value; int d = (int)dacc; dacc -= (float)d;
      if (d) { setp(X_VAR, (float)((((int)getp(X_VAR) - 1 + d) % ACID_NSEED + ACID_NSEED) % ACID_NSEED + 1)); generate(); } }
    else if (e->id == VE_B) { if (shift) { if (!a_host) setp(A_BPM, getp(A_BPM) + e->value); } else setp(A_RES, getp(A_RES) + e->value * 0.01f); }
    break;
  case VIBE_EV_BUTTON:
    if (e->id == VB_SHIFT) { shift = e->down; break; }
    if (e->id >= VB_F1 && e->id <= VB_F6) { soft_press(e->id - VB_F1, e->down); break; }
    if (!e->down) break;
    if (e->id >= VB_K1 && e->id <= VB_K6) page = e->id - VB_K1;
    else if (e->id == VB_LEFT) page = (page + 5) % 6;
    else if (e->id == VB_RIGHT) page = (page + 1) % 6;
    else if (e->id == VB_PLAY) play_toggle();
    else if (e->id == VB_STOP) { if (!a_host) { run_want = 0; VIBE_RELEASE(); run_req++; } live(0, 255, 0); if (shift) setp(A_TRANSPOSE, 0); }
    else if (e->id == VB_REC) rec = !rec;
    else if (e->id == VB_HOME) help = 1;
    else if (e->id == VB_MENU) about = 1;
    else if (e->id == VB_RETURN) { page = PG_GEN; rec = 0; }
    else if (e->id == VB_ENTER || e->id == VB_DATA_PUSH) { if (page == PG_SEQ) { ED[edit_ab][sel].flags ^= AS_ON; changed(); } else { setp(X_VAR, (float)(1 + rnd() % ACID_NSEED)); generate(); } }
    else if (e->id == VB_OCT_DOWN) { int o = vibe_keys_octave_get(); if (o > 0) vibe_keys_octave(o - 1); }
    else if (e->id == VB_OCT_UP) { int o = vibe_keys_octave_get(); if (o < 7) vibe_keys_octave(o + 1); }
    break;
  case VIBE_EV_PARAM:
    if (e->id < NPAR) {                                  /* the DAW / a controller: the value is the host's already */
      int i = e->id; pv[i] = e->value;
      if (i < A_COUNT) acid_param(i, e->value);
      else if (i == X_MIDIOUT) midi_on = e->value > 0.5f;
      else if (i == X_MIDICH) midi_ch = (int)e->value - 1;
      else if (i == X_INMODE) { in_mode = (int)e->value; if (in_mode) vibe_request(VIBE_REQ_AUDIO_INPUT); }
      else if (i == X_INAMT) in_amt = e->value;
      else if (i == X_LEN) { elen = (int)vd_clamp(e->value, 1, MAXLEN); if (sel >= elen) sel = 0; push_pattern(); }
      if (i == A_BPM) vibe_tempo_set(e->value);
    }
    break;
  case VIBE_EV_EDITOR:
    if (e->id == 1) { setp(X_VAR, (float)(1 + rnd() % ACID_NSEED)); generate(); }
    if (e->id == 2) { mutate(ED[edit_ab], elen, 0.38f); changed(); }
    if (e->id == 3) dirty_go();
    break;
  case VIBE_EV_PEDAL: if (e->id == VIBE_PEDAL_SWITCH) setp(A_FILL, e->down ? 1 : 0); break;
  case VIBE_EV_TOUCH: if (e->id == VIBE_TOUCH_DOWN) touch_down(VIBE_TOUCH_X(e), VIBE_TOUCH_Y(e));
    else if (e->id == VIBE_TOUCH_DOWN && VIBE_TOUCH_Y(e) >= 66 && VIBE_TOUCH_Y(e) < 176) { int i = (VIBE_TOUCH_X(e) - 16) / 28; if (i >= 0 && i < 16) pad_hit(i); }
    break;
  case VIBE_EV_STAGE: stage_event(e); break;
  case VIBE_EV_SAVE: save_now(); break;
  default: break;
  }
}

/* ---------------------------------------------------------------------------------------------- the audio flow */
static float sc_env, sqbuf[VIBE_MAX_BLOCK]; static float in_guard = 1.0f;   /* IN 1: the guard on the sum */
static inline float in_knee(float x)   /* linear up to -3 dBFS, then a soft knee that never passes -1 dBFS */
{
  const float t = 0.7f, room = 0.891f - 0.7f; float a = x < 0 ? -x : x;
  if (a <= t) return x; a = t + room * vd_tanh((a - t) / room); return x < 0 ? -a : a;
}
static int host_was, own_run, gate_cv;
void vibe_on_audio(const float *in, float *l, float *r, int n)
{
  /* the patterns: take a new copy when the control flow made one */
  int pq = pat_req;
  if (pq != pat_ack) {
    VIBE_ACQUIRE();
    for (int ab = 0; ab < 2; ab++) { uint8_t *d = acid_pattern(ab); const uint8_t *s = (const uint8_t *)XP[ab]; for (int i = 0; i < MAXLEN * 8; i++) d[i] = s[i]; acid_set_len(ab, xlen[ab]); }
    pat_ack = pq;
  }
  /* live notes */
  while (lq_r != lq_w) { VIBE_ACQUIRE(); live_t q = LQ[lq_r]; lq_r = (lq_r + 1) & 63; if (q.note == 255) acid_panic(); else if (q.on) acid_live_on(q.note, q.vel); else acid_live_off(q.note); }
  /* the transport: the DAW (or a MIDI clock) leads when it plays, else our own PLAY */
  const vibe_transport_info *tp = vibe_transport();
  int hp = tp->has && tp->playing;
  if (hp) { if (tp->bpm > 0) { acid_param(A_BPM, tp->bpm); a_bpm = tp->bpm; } double q = tp->beat;
    if (!host_was) { double st = q * 4.0, fl = (double)(long long)st; if (st >= 0 && st - fl < 0.15) q = fl / 4.0; }   /* the start lands a hair after the beat: play that step */
    acid_host(q, 1); host_was = 1; own_run = 0; }
  else {
    if (host_was) { acid_host(0, 0); host_was = 0; }
    a_bpm = acid_param_get(A_BPM);
    int rq = run_req;
    if (rq != run_done) { VIBE_ACQUIRE(); run_done = rq; if (run_want && !own_run) { acid_play(); vibe_transport_out(1); own_run = 1; } else if (!run_want && own_run) { acid_stop(); vibe_transport_out(0); own_run = 0; } }
  }
  a_host = hp;
  acid_midi_ch(midi_ch);
  acid_process(l, r, n);
  /* IN 1: the sidechain and the squelch */
  if (in && in_mode) {
    float amt = in_amt, pk = 0;
    if (in_mode >= 2) acid_squelch(in, sqbuf, n, vd_clamp(acid_param_get(A_RES) * 0.92f, 0, 0.95f));
    for (int i = 0; i < n; i++) {
      float x = in[i], a = x < 0 ? -x : x; if (a > pk) pk = a;
      sc_env += (a - sc_env) * (a > sc_env ? 0.02f : 0.0004f);
      float o = 0;
      if (in_mode >= 2) o = vd_tanh(sqbuf[i] * (1.0f + amt * 2.0f)) * amt;
      float g = (in_mode & 1) ? 1.0f - amt * vd_clamp(sc_env * 4.0f, 0, 1) : 1.0f;
      /* Dec 2026: the sum used to be clamped at full scale, so a loud input or squelch crunched on every peak. Now a
         gain guard turns the sum down to -1 dBFS (instant down, ~70 ms back up) instead of cutting the waveform off. */
      float sl = l[i] * g + o, sr2 = r[i] * g + o, spk = vd_absf(sl) > vd_absf(sr2) ? vd_absf(sl) : vd_absf(sr2);
      { const float want = spk > 0.7f ? 0.7f / spk : 1.0f;                            /* aims the sum at -3 dBFS:   */
        in_guard += (want - in_guard) * (want < in_guard ? 0.02f : 0.0003f); }          /* ~1 ms down, ~70 ms back up */
      l[i] = in_knee(sl * in_guard); r[i] = in_knee(sr2 * in_guard);                     /* the knee rounds what's over */
    }
    a_inlevel = pk > a_inlevel ? pk : a_inlevel * 0.95f;
  }
  /* MIDI out (sample-exact) and CV / gate */
  int ne = acid_nev();
  for (int k = 0; k < ne; k++) {
    int at; uint8_t st, d1, d2; acid_ev(k, &at, &st, &d1, &d2);
    if (at >= n) at = n - 1;
    if (midi_on) vibe_midi_send_at(st, d1, d2, at);
    if ((st & 0xF0) == 0x90 && d2) { vibe_cv_out(vd_clamp((d1 - 24) / 12.0f, 0, 5)); vibe_gate_out(1); gate_cv = d1; }
    else if (((st & 0xF0) == 0x80 || ((st & 0xF0) == 0x90 && !d2)) && d1 == gate_cv) vibe_gate_out(0);
  }
  acid_clear_ev();
  const float *t = acid_tele();
  a_playing = t[0] > 0.5f; a_step = a_playing ? (int)t[1] : -1; a_level = t[3]; a_cut = t[4];
}

/* ---------------------------------------------------------------------------------------------- drawing */
static void fmt(int i, char *b)                         /* a parameter's value as text */
{
  float v = getp(i); const vibe_param *p = &PL[i];
  if (p->choices && p->steps > 1) { int k = (int)(v - p->min + 0.5f); const char *s = p->choices[k < 0 ? 0 : k >= p->steps ? p->steps - 1 : k]; strcpy(b, s); return; }
  if (i == X_VAR || i == X_LEN || i == A_SEED) { vg_itoa((int)v, b); return; }
  if (i == A_CUTOFF || i == A_RING_FREQ) { vg_itoa((int)(v + 0.5f), b); strcpy(b + strlen(b), " Hz"); return; }
  if (i == A_BPM) { vg_ftoa(v, 1, b); return; }
  if (p->unit[0]) { vg_ftoa(v, vd_absf(p->max - p->min) > 20 ? 0 : 2, b); strcpy(b + strlen(b), " "); strcpy(b + strlen(b), p->unit); return; }
  if (p->min == 0 && p->max <= 1) { vg_itoa((int)(v * 100 + 0.5f), b); strcpy(b + strlen(b), "%"); return; }
  vg_ftoa(v, 2, b);
}
static void note_name(int n, char *b) { strcpy(b, NN[(n % 12 + 12) % 12]); char o[6]; vg_itoa(n / 12 - 1, o); strcpy(b + strlen(b), o); }
static void seq_fmt(int k, char *b)
{
  const acid_step *s = &ED[edit_ab][sel];
  switch (k) {
  case 0: note_name(s->note, b); break;
  case 1: vg_itoa(s->gate, b); strcpy(b + strlen(b), "%"); break;
  case 2: vg_itoa(s->vel, b); break;
  case 3: vg_itoa(s->ratchet, b); strcpy(b + strlen(b), "x"); break;
  case 4: vg_itoa(s->prob, b); strcpy(b + strlen(b), "%"); break;
  case 5: { int c = 0; for (int j = 0; j < 16; j++) if (CONDS[j] == s->cond) c = j; strcpy(b, COND_NAME[c]); break; }
  default: vg_itoa(s->micro, b); strcpy(b + strlen(b), "%"); break;
  }
}
static float knob_frac(int i)
{
  const vibe_param *p = &PL[i]; float v = getp(i);
  if (i == A_CUTOFF || i == A_RING_FREQ) return vd_log2(v / p->min) / vd_log2(p->max / p->min);
  return (v - p->min) / (p->max - p->min);
}
static void draw_lane(int x0, int y0, int w, int h, int big)   /* the 16 steps on view: notes as bars, accent, slide, the playhead */
{
  const acid_step *P = ED[edit_ab]; int base = (sel / 16) * 16, cw = w / 16, ps = a_step;
  int lo = 127, hi = 0;
  for (int i = 0; i < elen; i++) if (P[i].flags & AS_ON) { if (P[i].note < lo) lo = P[i].note; if (P[i].note > hi) hi = P[i].note; }
  if (lo > hi) { lo = 36; hi = 48; } if (hi - lo < 12) { int m = (hi + lo) / 2; lo = m - 6; hi = m + 6; }
  for (int k = 0; k < 16; k++) {
    int st = base + k, x = x0 + k * cw;
    uint32_t bgc = (k / 4) & 1 ? 0x121212 : 0x181818;
    if (st >= elen) { vg_rect(x + 1, y0, cw - 2, h, 0x0E0E0E); continue; }
    vg_rect(x + 1, y0, cw - 2, h, bgc);
    if (st == ps) vg_rect(x + 1, y0, cw - 2, h, 0x2C3A12);
    const acid_step *s = &P[st];
    if (s->flags & AS_ON) {
      int yy = y0 + h - 8 - (int)((float)(s->note - lo) / (float)(hi - lo) * (float)(h - 22));
      int bw = (int)((float)(cw - 4) * (s->flags & AS_TIE ? 1.0f : vd_clamp(s->gate / 100.0f, 0.25f, 1)));
      uint32_t c = s->flags & AS_ACC ? C_ORANGE : C_LIME;
      if (s->flags & AS_TIE) c = vg_mix(c, 0x777777, 0.4f);
      vg_round(x + 2, yy - (big ? 8 : 5), bw, big ? 16 : 10, 3, c);
      if (s->ratchet > 1) for (int j = 1; j < s->ratchet; j++) vg_rect(x + 2 + j * bw / s->ratchet, yy - 6, 1, 12, C_BG);
      if ((s->flags & AS_SLIDE) && st > 0 && (P[st - 1].flags & AS_ON)) {
        int py = y0 + h - 8 - (int)((float)(P[st - 1].note - lo) / (float)(hi - lo) * (float)(h - 22));
        vg_line((float)x - 2, (float)py, (float)x + 3, (float)yy, big ? 3 : 2, C_CYAN);
      }
      if (s->prob < 100) vg_rect(x + 2, y0 + h - 4, (cw - 4) * s->prob / 100, 2, C_DIM);
    }
    if (st == sel && page == PG_SEQ) vg_frame(x + 1, y0, cw - 2, h, big ? 3 : 2, 0xFFFFFF);
  }
}
static void draw_header(void)
{
  vg_rect(0, 0, 480, 34, C_PANEL);
  for (int p = 0; p < 6; p++) {
    int x = p * 80; uint32_t c = PG_COL[p];
    if (p == page) { vg_rect(x, 0, 80, 34, c); vg_text(PG_NAME[p], x + 40, 9, VG_BOLD, C_BG, VG_CENTER); }
    else vg_text(PG_NAME[p], x + 40, 9, VG_BOLD, vg_mix(c, C_PANEL, 0.35f), VG_CENTER);
  }
  char b[48], t[16];
  int sty = (int)getp(X_STYLE);
  if ((page == PG_SOUND || page == PG_DIRTY) && sound_idx >= 0 && sound_idx < ACID_NSND) {   /* (1.2) the sound pages name the sound */
    strcpy(b, "SOUND  "); strcpy(b + strlen(b), ACID_SND[sound_idx].name);
    vg_text(b, 12, 42, VG_MED, sound_idx >= ACID_NSTY_MAIN ? C_HAZ : C_LIME, VG_LEFT);
  } else {
    strcpy(b, preset_idx >= 0 ? ACID_PRE[preset_idx].name : ACID_STY_NAME[sty]);
    vg_text(b, 12, 42, VG_MED, sty >= ACID_NSTY_MAIN ? C_HAZ : C_TXT, VG_LEFT);
  }
  vg_ftoa(a_host ? a_bpm : getp(A_BPM), 1, t); strcpy(b, t); strcpy(b + strlen(b), a_host ? " BPM DAW" : " BPM");
  vg_text(b, 300, 42, VG_MED, a_host ? C_CYAN : C_TXT, VG_RIGHT);
  strcpy(b, edit_ab ? "B" : "A"); vg_text(b, 318, 42, VG_MED, edit_ab ? C_ORANGE : C_LIME, VG_LEFT);
  if (getp(A_TRANSPOSE) != 0) { vg_itoa((int)getp(A_TRANSPOSE), t); strcpy(b, getp(A_TRANSPOSE) > 0 ? "+" : ""); strcpy(b + strlen(b), t); vg_text(b, 360, 42, VG_MED, C_CYAN, VG_RIGHT); }
  if (rec) vg_text("STEP", 368, 42, VG_MED, C_RED, VG_LEFT);
  vg_round(412, 40, 58, 20, 4, a_playing ? C_LIME : C_LINE);
  vg_text(a_playing ? "PLAY" : "STOP", 441, 42, VG_BOLD, a_playing ? C_BG : C_DIM, VG_CENTER);
}
static const char *const HELP_ROWS[] = {
  "PADS", "steps on / off", "SHIFT + PAD", "accent", "KEYS", "transpose / play", "ENC 1-4", "the values shown",
  "SHIFT + ENC", "the second row", "ENC A / B", "cutoff / resonance", "SHIFT + A / B", "volume / tempo",
  "F1-F6", "the page's actions", "K1-K6  < >", "the six pages", "PLAY / STOP", "run (DAW leads)",
  "REC", "step input (keys)", "DATA", "the next line", "ENTER", "a new line (GEN)", "SHIFT + STOP", "transpose to 0", "MENU", "credits, donate", "RETURN", "the GEN page", "SEQ: A / B", "step / its note", "SEQ: SHIFT+A/B", "cutoff / res" };
/* the display's fonts have no accented capitals: É, Á drawn as E, A with an accent on top (the credit stays exact) */
static void text_es(const char *u, int x, int y, int font, uint32_t c, int align)
{
  char plain[96]; int acc[8], na = 0, j = 0;
  for (int i = 0; u[i] && j < 95; i++) {
    unsigned char a = (unsigned char)u[i], b = (unsigned char)u[i + 1];
    if (a == 0xC3 && (b == 0x89 || b == 0x81 || b == 0x8D || b == 0x93)) { if (na < 8) acc[na++] = j; plain[j++] = b == 0x89 ? 'E' : b == 0x81 ? 'A' : b == 0x8D ? 'I' : 'O'; i++; }
    else plain[j++] = (char)a;
  }
  plain[j] = 0;
  int w = vg_text_width(plain, font), x0 = align == VG_CENTER ? x - w / 2 : align == VG_RIGHT ? x - w : x;
  vg_text(plain, x0, y, font, c, VG_LEFT);
  int big = (font & VG_X2) ? 2 : 1;
  for (int k = 0; k < na; k++) {
    char pre[96]; for (int i = 0; i < acc[k]; i++) pre[i] = plain[i]; pre[acc[k]] = 0;
    char one[2] = { plain[acc[k]], 0 };
    float cx = (float)(x0 + (acc[k] ? vg_text_width(pre, font) : 0)) + vg_text_width(one, font) * 0.55f;
    vg_line(cx - 1.0f * big, (float)y - 0.5f * big, cx + 2.5f * big, (float)y - 3.5f * big, 1.6f * big, c);
  }
}
static void draw_about(void)
{
  vg_clear(C_BG);
  vg_text("DFD ACID ENGINE", 240, 24, VG_BIG, C_LIME, VG_CENTER);
  vg_text("VERSION " VERSION "  -  A VIBE, BUILT WITH THE VIBE FM SDK", 240, 56, VG_SMALL, C_DIM, VG_CENTER);
  vg_text("DARK FUNK DURCAL DESIGN", 240, 96, VG_MED, C_TXT, VG_CENTER);
  vg_text("DESARROLLADO EN POLARIS SOUND LAB", 240, 118, VG_MED, C_TXT, VG_CENTER);
  text_es("M\xC3\x89RIDA, YUCAT\xC3\x81N, M\xC3\x89XICO", 240, 142, VG_MED, C_TXT, VG_CENTER);
  vg_text("Instagram @polaris.sound.lab  -  YouTube PolarisSoundLab", 240, 176, VG_SMALL, C_CYAN, VG_CENTER);
  vg_round(90, 206, 300, 44, 8, C_ORANGE);
  vg_text("DONATE  -  PayPal: drophlex@gmail.com", 240, 220, VG_BOLD, C_BG, VG_CENTER);
  vg_text("Free and open source (GPL-3.0): github.com/drophlex/DFD-ACID-ENGINE", 240, 266, VG_SMALL, C_DIM, VG_CENTER);
  vg_text("MENU or RETURN closes", 240, 292, VG_SMALL, C_DIM, VG_CENTER);
}
static uint32_t pad_col[16]; static float pad_lv[16]; static int leds_ok;
static void leds(void)
{
  int base = (sel / 16) * 16;
  for (int k = 0; k < 16; k++) {
    int st = base + k; const acid_step *s = &ED[edit_ab][st]; uint32_t c = 0x000000; float lv = 0;
    if (st < elen) {
      if (s->flags & AS_ON) { c = s->flags & AS_ACC ? C_ORANGE : s->flags & AS_SLIDE ? C_CYAN : C_LIME; lv = 0.55f; }
      if (st == a_step) { c = 0xFFFFFF; lv = 1; }
      else if (st == sel && page == PG_SEQ) { c = 0xFFFFFF; lv = (vibe_frames() / (uint64_t)(SR * 0.25f)) & 1 ? 0.6f : 0.15f; }
    }
    if (!leds_ok || c != pad_col[k] || lv != pad_lv[k]) { vibe_led_pad(k, c, lv); pad_col[k] = c; pad_lv[k] = lv; }
  }
  static int last[32]; int now[32];
  for (int f = 0; f < 6; f++) now[f] = soft_lit(f) ? 1 : 0;
  for (int k = 0; k < 6; k++) now[6 + k] = page == k;
  now[12] = a_playing; now[13] = rec; now[14] = shift;
  for (int j = 0; j < 15; j++) if (!leds_ok || now[j] != last[j]) {
    last[j] = now[j];
    if (j < 6) vibe_led_button(VB_F1 + j, PG_COL[page], now[j] ? 1.0f : 0.08f);
    else if (j < 12) vibe_led_button(VB_K1 + j - 6, PG_COL[j - 6], now[j] ? 1.0f : 0.12f);
    else if (j == 12) vibe_led_button(VB_PLAY, C_LIME, now[j] ? 1.0f : 0.1f);
    else if (j == 13) vibe_led_button(VB_REC, C_RED, now[j] ? 1.0f : 0.1f);
  }
  static int lab_page = -1;
  if (lab_page != page) { lab_page = page; for (int f = 0; f < 6; f++) vibe_label(VB_F1 + f, SOFT[page][f]); }
  leds_ok = 1;
}
void vibe_on_draw(uint16_t *fb)
{
  /* SDK 29: where the knobs stand, every frame – a remote's knobs (the VIBE's iPad page) turn along */
  for (int k = 0; k < 4; k++) { int i = KNOB[page][k + (shift ? 4 : 0)]; if (i >= 0) { float f = knob_frac(i); vibe_led_ring(VE_1 + k, f < 0 ? 0 : f > 1 ? 1 : f, PL[i].min < 0 && PL[i].max > 0); } }
  if (page == PG_SEQ && !shift) vibe_led_ring(VE_A, elen > 1 ? (float)sel / (float)(elen - 1) : 0, 0);
  else { float f = knob_frac(shift ? A_VOLUME : A_CUTOFF); vibe_led_ring(VE_A, f < 0 ? 0 : f > 1 ? 1 : f, 0); }
  if (!(page == PG_SEQ && !shift)) { float f = knob_frac(shift ? A_BPM : A_RES); vibe_led_ring(VE_B, f < 0 ? 0 : f > 1 ? 1 : f, 0); }
  (void)fb;
  if (push_due) push_pattern();
  if (save_due && vibe_frames() >= save_at) save_now();
  leds();
  if (help) { static char t[24]; strcpy(t, "DFD ACID ENGINE - "); strcpy(t + strlen(t), PG_NAME[page]); vg_controls(t, HELP_ROWS, (int)(sizeof HELP_ROWS / sizeof HELP_ROWS[0] / 2)); return; }
  if (about) { draw_about(); return; }
  vg_clear(C_BG);
  draw_header();
  draw_lane(16, 66, 448, 110, 0);
  if (elen > 16) { char b[24], t[8]; vg_itoa((sel / 16) * 16 + 1, b); strcpy(b + strlen(b), "-"); vg_itoa((sel / 16) * 16 + 16 < elen ? (sel / 16) * 16 + 16 : elen, t);
    strcpy(b + strlen(b), t); strcpy(b + strlen(b), " / "); vg_itoa(elen, t); strcpy(b + strlen(b), t); vg_text(b, 462, 68, VG_SMALL, C_DIM, VG_RIGHT); }
  /* the four knobs: row 1 big, row 2 (SHIFT) below */
  uint32_t pc = PG_COL[page];
  for (int k = 0; k < 4; k++) {
    int x = k * 120, a = KNOB[page][k + (shift ? 4 : 0)], bq = KNOB[page][k + (shift ? 0 : 4)];
    char v[32], v2[32];
    const char *nm = a < 0 ? SEQ_NAME[-a - 1] : PL[a].name;
    if (a < 0) seq_fmt(-a - 1, v); else fmt(a, v);
    vg_rect(x + 6, 182, 108, 96, C_PANEL);
    vg_text(nm, x + 60, 186, VG_SMALL, shift ? C_TXT : vg_mix(pc, C_TXT, 0.3f), VG_CENTER);
    vg_text(v, x + 60, 204, VG_BIG, C_TXT, VG_CENTER);
    float fr = a < 0 ? 0 : vd_clamp(knob_frac(a), 0, 1);
    vg_rect(x + 14, 234, 92, 5, C_LINE); if (a >= 0) vg_rect(x + 14, 234, (int)(92 * fr), 5, pc);
    const char *n2 = bq < 0 ? SEQ_NAME[-bq - 1] : PL[bq].name;
    if (bq < 0) seq_fmt(-bq - 1, v2); else fmt(bq, v2);
    vg_text(n2, x + 60, 246, VG_SMALL, C_DIM, VG_CENTER);
    vg_text(v2, x + 60, 262, VG_SMALL, vg_mix(C_TXT, C_BG, 0.3f), VG_CENTER);
  }
  /* the soft keys */
  for (int f = 0; f < 6; f++) {
    int x = f * 80, lit = soft_lit(f);
    vg_rect(x + 2, 286, 76, 32, lit ? pc : C_PANEL);
    vg_text(SOFT[page][f], x + 40, 294, VG_BOLD, lit ? C_BG : C_TXT, VG_CENTER);
  }
  /* the level and the filter, on the lane's right edge */
  vg_rect(470, 66, 6, 110, C_PANEL); { int lh = (int)(vd_clamp(a_level, 0, 1) * 110); vg_rect(470, 176 - lh, 6, lh, a_level > 0.9f ? C_RED : C_LIME); }
  if (in_mode) { vg_rect(2, 66, 6, 110, C_PANEL); int ih = (int)(vd_clamp(a_inlevel, 0, 1) * 110); vg_rect(2, 176 - ih, 6, ih, C_CYAN); }
  vf_begin();
  for (int k = 0; k < 4; k++) vf_encoder(VE_1 + k, k * 120 + 6, 182, 108, 96);
  for (int f = 0; f < 6; f++) vf_key(VB_F1 + f, f * 80 + 2, 286, 76, 32);
  vf_end(pc);
}

/* ---------------------------------------------------------------------------------------------- the stage (plugin, browser) */
#define RX 40
#define RY 96
#define RW 608
#define RH 236
#define XYX 676
#define XYY 96
#define XYW 244
#define XYH 236
static const char *const SBTN[6] = { "PLAY", "GEN", "MUTATE", "DIRTY!", "A / B", "FILL" };
void vibe_on_stage(uint16_t *fb, int w, int h)
{
  (void)fb; (void)w; (void)h;
  char b[64];
  vg_clear(C_BG);
  vg_text("DFD ACID ENGINE", 40, 14, VG_BIG | VG_X2, C_LIME, VG_LEFT);
  text_es("DARK FUNK DURCAL DESIGN  -  DESARROLLADO EN POLARIS SOUND LAB  -  M\xC3\x89RIDA, YUCAT\xC3\x81N, M\xC3\x89XICO", 40, 66, VG_BOLD, C_DIM, VG_LEFT);
  vg_round(808, 18, 112, 30, 6, a_playing ? C_LIME : C_PANEL); vg_text(a_playing ? "PLAYING" : "STOPPED", 864, 25, VG_BOLD, a_playing ? C_BG : C_DIM, VG_CENTER);
  { char t[16]; vg_ftoa(a_host ? a_bpm : getp(A_BPM), 1, t); strcpy(b, t); strcpy(b + strlen(b), a_host ? " BPM  DAW" : " BPM"); vg_text(b, 796, 25, VG_BOLD, a_host ? C_CYAN : C_TXT, VG_RIGHT); }
  int sty = (int)getp(X_STYLE);
  strcpy(b, preset_idx >= 0 ? ACID_PRE[preset_idx].name : ACID_STY_NAME[sty]);
  vg_text(b, 920, 64, VG_MED, sty >= ACID_NSTY_MAIN ? C_HAZ : C_TXT, VG_RIGHT);
  /* the piano roll: the 16 steps on view (= the pads) */
  vg_rect(RX - 4, RY - 4, RW + 8, RH + 8, C_PANEL);
  draw_lane(RX, RY, RW, RH, 1);
  /* the XY pad: cutoff (x) x resonance (y), the scope behind it */
  vg_rect(XYX, XYY, XYW, XYH, C_PANEL);
  { const float *sc = acid_scope(); int w0 = acid_scope_w();
    for (int i = 1; i < 120; i++) { float a = sc[(w0 + 136 + i * 1) & 255], c = sc[(w0 + 136 + i - 1) & 255];
      vg_line(XYX + (i - 1) * 2.03f, XYY + XYH / 2 - c * 90, XYX + i * 2.03f, XYY + XYH / 2 - a * 90, 2, 0x2D4A12); } }
  { float fx = vd_clamp(knob_frac(A_CUTOFF), 0, 1), fy = vd_clamp(getp(A_RES), 0, 1);
    float cx = XYX + fx * XYW, cy = XYY + (1 - fy) * XYH;
    vg_line(cx, XYY, cx, XYY + XYH, 1, C_LINE); vg_line(XYX, cy, XYX + XYW, cy, 1, C_LINE);
    vg_circle(cx, cy, stage_drag == 100 ? 16 : 12, C_LIME); vg_circle(cx, cy, 5, C_BG);
    fmt(A_CUTOFF, b); vg_text(b, XYX + 8, XYY + 6, VG_BOLD, C_TXT, VG_LEFT);
    fmt(A_RES, b); strcpy(b + strlen(b), " RES"); vg_text(b, XYX + XYW - 8, XYY + 6, VG_BOLD, C_TXT, VG_RIGHT);
    vg_text("CUTOFF x RESONANCE  (encoders A / B)", XYX + XYW / 2, XYY + XYH + 8, VG_SMALL, C_DIM, VG_CENTER); }
  vg_text("STEPS = THE 16 PADS  -  click: on / off  -  shift-click: accent  -  wheel: note", RX, RY + RH + 8, VG_SMALL, C_DIM, VG_LEFT);
  /* the styles: 2 rows of 8 (= GEN page, encoder 1) */
  for (int s = 0; s < ACID_NSTY; s++) {
    int x = RX + (s % 8) * 110, y = 360 + (s / 8) * 40, on = s == sty;
    uint32_t c = s >= ACID_NSTY_MAIN ? C_HAZ : C_LIME;
    vg_round(x, y, 104, 34, 6, on ? c : C_PANEL);
    vg_text(ACID_STY_NAME[s], x + 52, y + 9, VG_SMALL, on ? C_BG : vg_mix(c, C_TXT, 0.4f), VG_CENTER);
  }
  /* the big buttons (= PLAY, GEN F1, MUTATE F2, DIRTY! DIRTY F5, A / B SEQ F4, FILL SOUND F6) */
  for (int k = 0; k < 6; k++) {
    int x = RX + k * 147, lit = k == 0 ? a_playing : k == 4 ? edit_ab : k == 5 ? getp(A_FILL) > 0.5f : 0;
    uint32_t c = k == 3 ? C_HAZ : k == 0 ? C_LIME : C_ORANGE;
    vg_round(x, 450, 140, 44, 8, lit ? c : C_PANEL); vg_frame(x, 450, 140, 44, 2, c);
    vg_text(SBTN[k], x + 70, 460, VG_MED | VG_X2, lit ? C_BG : c, VG_CENTER);
  }
  vg_text("Instagram @polaris.sound.lab  \xC2\xB7  YouTube PolarisSoundLab  \xC2\xB7  DONATE: PayPal drophlex@gmail.com  \xC2\xB7  free & open source (GPL-3.0)", 480, 512, VG_SMALL, C_DIM, VG_CENTER);
}
static void stage_event(const vibe_event *e)
{
  int x = VIBE_STAGE_X(e), y = VIBE_STAGE_Y(e);
  if (e->id == VIBE_STAGE_UP) { if (stage_drag == 205) setp(A_FILL, 0); stage_drag = -1; return; }
  if (e->id == VIBE_STAGE_WHEEL) {
    if (x >= RX && x < RX + RW && y >= RY && y < RY + RH) { int k = (x - RX) * 16 / RW, st = (sel / 16) * 16 + k; if (st < elen) { sel = st; acid_step *s = &ED[edit_ab][st]; int v = s->note + (int)e->value; s->note = (int8_t)(v < 12 ? 12 : v > 108 ? 108 : v); s->flags |= AS_ON; changed(); } }
    if (x >= XYX && y >= XYY && y < XYY + XYH) setp(A_CUTOFF, getp(A_CUTOFF) * vd_exp2(e->value / 12.0f));
    return;
  }
  if (e->id == VIBE_STAGE_DOWN) {
    if (x >= RX && x < RX + RW && y >= RY && y < RY + RH) { int k = (x - RX) * 16 / RW; int sh = shift; shift = (e->midi[1] & VIBE_STAGE_MOD_SHIFT) != 0; pad_hit(k); shift = sh; return; }
    if (x >= XYX && x < XYX + XYW && y >= XYY && y < XYY + XYH) stage_drag = 100;
    for (int s = 0; s < ACID_NSTY; s++) { int bx = RX + (s % 8) * 110, by = 360 + (s / 8) * 40; if (x >= bx && x < bx + 104 && y >= by && y < by + 34) { set_style(s, 1); return; } }
    for (int k = 0; k < 6; k++) { int bx = RX + k * 147; if (x >= bx && x < bx + 140 && y >= 450 && y < 494) {
      if (k == 0) play_toggle(); if (k == 1) { setp(X_VAR, (float)(1 + rnd() % ACID_NSEED)); generate(); }
      if (k == 2) { mutate(ED[edit_ab], elen, 0.38f); changed(); } if (k == 3) dirty_go(); if (k == 4) edit_ab ^= 1;
      if (k == 5) { setp(A_FILL, 1); stage_drag = 205; } return; } }
  }
  if ((e->id == VIBE_STAGE_DOWN || e->id == VIBE_STAGE_MOVE) && stage_drag == 100) {
    float fx = vd_clamp((float)(x - XYX) / XYW, 0, 1), fy = vd_clamp(1 - (float)(y - XYY) / XYH, 0, 1);
    setp(A_CUTOFF, PL[A_CUTOFF].min * vd_exp2(fx * vd_log2(PL[A_CUTOFF].max / PL[A_CUTOFF].min)));
    setp(A_RES, fy);
  }
}
