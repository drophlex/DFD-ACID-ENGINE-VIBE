/* DFD ACID ENGINE · VIBE FM: the C side of the engine (acid_engine.cpp wraps engine/dfd_acid.h). GPL-3.0-or-later */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* the engine's parameter ids (engine/dfd_acid.h, enum P) – permanent */
enum {
  A_TUNE, A_OCT, A_WAVE, A_PW, A_SUB, A_NOISE, A_CUTOFF, A_RES, A_ENVMOD, A_DECAY, A_ACCENT, A_GLIDE,
  A_DRIVE, A_DRIVE2, A_TONE, A_VCADECAY, A_CRUSH_ON, A_CRUSH_BITS, A_CRUSH_RATE, A_CRUSH_MIX, A_RING_ON, A_RING_FREQ, A_RING_MIX,
  A_STUT_ON, A_STUT_LEN, A_DYN_ON, A_DYN_RATE, A_DYN_DEPTH, A_DYN_RES, A_MOD_ON, A_MOD_TYPE, A_MOD_RATE, A_MOD_DEPTH, A_MOD_FB, A_MOD_MIX,
  A_COMP_ON, A_COMP_THR, A_COMP_RATIO, A_COMP_MAKE, A_DLY_ON, A_DLY_TIME, A_DLY_FB, A_DLY_TONE, A_DLY_MIX, A_DLY_PING,
  A_REV_ON, A_REV_SIZE, A_REV_DAMP, A_REV_MIX, A_VOLUME, A_SWING, A_BPM, A_QUALITY, A_MORPH, A_SEED, A_HUMAN,
  A_TRANSPOSE, A_FILL, A_MUTE, A_AUDIO, A_VOICE, A_DETUNE, A_PDROP, A_PDEC, A_FOLD, A_PUMP_ON, A_PUMP,
  A_GROWL, A_VOWEL, A_WIDTH, A_COUNT
};
/* a step: 8 bytes, as the engine's Step */
typedef struct { int8_t note; uint8_t flags, gate, vel, ratchet, prob, cond; int8_t micro; } acid_step;
enum { AS_ON = 1, AS_ACC = 2, AS_SLIDE = 4, AS_TIE = 8 };
void acid_init(float sr);
void acid_process(float *l, float *r, int n);
void acid_squelch(const float *in, float *out, int n, float res);
void acid_param(int id, float v);
float acid_param_get(int id);
int acid_param_count(void);
const char *acid_param_id(int i);
const char *acid_param_name(int i);
float acid_param_lo(int i);
float acid_param_hi(int i);
float acid_param_def(int i);
int acid_param_steps(int i);
uint8_t *acid_pattern(int ab);
void acid_set_len(int ab, int len);
int acid_len(int ab);
void acid_play(void);
void acid_stop(void);
int acid_playing(void);
void acid_host(double quarters, int running);
void acid_live_on(int note, int vel);
void acid_live_off(int note);
void acid_panic(void);
const float *acid_tele(void);
const float *acid_scope(void);
int acid_scope_w(void);
int acid_nev(void);
void acid_ev(int i, int *at, uint8_t *st, uint8_t *d1, uint8_t *d2);
void acid_clear_ev(void);
void acid_midi_ch(int ch);
int acid_step_size(void);
#ifdef __cplusplus
}
#endif
