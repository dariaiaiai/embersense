/*
 * IIR (infinite impulse response) smoothing -- Electrical Engineering / DSP.
 *
 * Two complementary recursive smoothers used on the sensor stream:
 *   - ema_t   : single-pole exponential moving average (cheap drift removal)
 *   - biquad_t: a 2nd-order (biquad) section, transposed-direct-form-II, with
 *               an RBJ-cookbook low-pass designer.
 */
#ifndef EMBERSENSE_DSP_IIR_H
#define EMBERSENSE_DSP_IIR_H

/* --- single-pole exponential moving average ----------------------------- */
typedef struct {
    float alpha;  /* smoothing factor in (0,1] */
    float y;      /* last output */
    int primed;
} ema_t;

void ema_init(ema_t *e, float alpha);
float ema_step(ema_t *e, float x);

/* --- 2nd-order IIR (biquad) section -------------------------------------- */
typedef struct {
    float b0, b1, b2, a1, a2;  /* normalised coefficients (a0 == 1) */
    float z1, z2;              /* transposed-DF2 state */
} biquad_t;

void biquad_reset(biquad_t *bq);
float biquad_step(biquad_t *bq, float x);

/* Design a low-pass biquad for cutoff fc (Hz) at sample rate fs (Hz), Q. */
void biquad_design_lowpass(biquad_t *bq, float fs, float fc, float q);

#endif /* EMBERSENSE_DSP_IIR_H */
