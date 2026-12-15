#include "iir_filter.h"
#include <math.h>   /* tanf() */

#define BIQUAD_COEFFS_PER_STAGE  5U   /* b0, b1, b2, a1, a2 */
#define BIQUAD_STATES_PER_STAGE  2U   /* w1, w2 (kutular)   */

typedef struct {
    uint8_t      numStages;   /* Kaç biquad art arda bağlı          */
    const float *pCoeffs;     /* numStages * 5 katsayı              */
    float       *pState;      /* numStages * 2 kutu (w1, w2)        */
} biquad_instance_f32;

static biquad_instance_f32 filter;
static float State[IIR_NUM_STAGES * BIQUAD_STATES_PER_STAGE];   /* 3 x 2 = 6 kutu     */
static float Coeffs[IIR_NUM_STAGES * BIQUAD_COEFFS_PER_STAGE];  /* 3 x 5 = 15 katsayı */

static void my_biquad_df2T_init_f32(biquad_instance_f32 *S, uint8_t numStages, const float *pCoeffs, float *pState)
{
    S->numStages = numStages;
    S->pCoeffs   = pCoeffs;
    S->pState    = pState;

    for (uint32_t i = 0U; i < (uint32_t)numStages * BIQUAD_STATES_PER_STAGE; i++) {
        pState[i] = 0.0f;
    }
}

static void my_biquad_df2T_prefill_f32(const biquad_instance_f32 *S, float x0)
{
    const float *c = S->pCoeffs;
    float       *w = S->pState;
    float        x = x0;

    for (uint8_t s = 0U; s < S->numStages; s++) {
        float b0 = c[0], b1 = c[1], b2 = c[2], a1 = c[3], a2 = c[4];

        float y = x * (b0 + b1 + b2) / (1.0f + a1 + a2);

        w[0] = y - b0 * x;            /* w1 */
        w[1] = b2 * x - a2 * y;       /* w2 */
        x  = y;                       /* Bu kademenin çıkışı, sonrakinin girişi */
        c += BIQUAD_COEFFS_PER_STAGE;
        w += BIQUAD_STATES_PER_STAGE;
    }
}

static void my_biquad_df2T_f32(const biquad_instance_f32 *S, const float *pSrc, float *pDst, uint32_t blockSize)
{
    for (uint32_t n = 0U; n < blockSize; n++) {
        float        x = pSrc[n];
        const float *c = S->pCoeffs;
        float       *w = S->pState;

        for (uint8_t s = 0U; s < S->numStages; s++) {
            float y = c[0] * x + w[0];                 /* y  = b0*x + w1        */
            w[0]    = c[1] * x - c[3] * y + w[1];      /* w1 = b1*x - a1*y + w2 */
            w[1]    = c[2] * x - c[4] * y;             /* w2 = b2*x - a2*y      */

            x  = y;                                    /* Sonraki kademeye geçer */
            c += BIQUAD_COEFFS_PER_STAGE;
            w += BIQUAD_STATES_PER_STAGE;
        }
        pDst[n] = x;
    }
}

void iir_init(float first, float fc_start)
{
    iir_set_cutoff(fc_start);
    my_biquad_df2T_init_f32(&filter, IIR_NUM_STAGES, Coeffs, State);
    my_biquad_df2T_prefill_f32(&filter, first);
}

void iir_set_cutoff(float fc)
{
    if (fc < IIR_FC_LOW)  fc = IIR_FC_LOW;
    if (fc > IIR_FC_HIGH) fc = IIR_FC_HIGH;

    const float K  = tanf(3.14159265f * fc / IIR_FS);
    const float K2 = K * K;
    float *c = Coeffs;
    float n1 = 1.0f / (1.0f + K);
    c[0] = K * n1;                 /* b0 */
    c[1] = K * n1;                 /* b1 */
    c[2] = 0.0f;                   /* b2 */
    c[3] = (K - 1.0f) * n1;        /* a1 */
    c[4] = 0.0f;                   /* a2 */
    c += BIQUAD_COEFFS_PER_STAGE;

    static const float Q[2] = { 0.618034f, 1.618034f };
    for (uint32_t s = 0U; s < 2U; s++) {
        float norm = 1.0f / (1.0f + K / Q[s] + K2);
        float b0   = K2 * norm;
        c[0] = b0;                             /* b0 */
        c[1] = 2.0f * b0;                      /* b1 */
        c[2] = b0;                             /* b2 */
        c[3] = 2.0f * (K2 - 1.0f) * norm;      /* a1 */
        c[4] = (1.0f - K / Q[s] + K2) * norm;  /* a2 */
        c += BIQUAD_COEFFS_PER_STAGE;
    }
}

void iir_process(const float *in, float *out, uint32_t n)
{
    my_biquad_df2T_f32(&filter, in, out, n);
}
