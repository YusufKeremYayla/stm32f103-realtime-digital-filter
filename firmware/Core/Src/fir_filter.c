#include "fir_filter.h"

typedef struct {
    uint16_t numTaps;
    float *pState;
    const float *pCoeffs;
} fir_instance_f32;

static fir_instance_f32 filter1;
static float State[FIR_BLOCK_SIZE + NUM_TAPS - 1U]; // Durum (geçmiş) tamponu

static const float Coeffs[NUM_TAPS] = {
		1.044726838926e-05  ,  7.381821858659e-05 ,  0.000283814494307  ,  0.0007547258959236,
		0.001489764607338   ,  0.002161191993284  ,  0.001949415898098  ,  -0.0002975749787672,
		-0.005379191268091  ,  -0.01264056969305  ,  -0.0190220081338   ,  -0.01910321909716,
		-0.006731993407864  ,  0.02201592803316   ,  0.06582399924534   ,  0.1168503000288,
		0.1624067362577     ,  0.1893543148853    ,  0.1893543148853    ,  0.1624067362577,
		0.1168503000288     ,  0.06582399924534   ,  0.02201592803316   ,  -0.006731993407864,
		-0.01910321909716   ,  -0.0190220081338   ,  -0.01264056969305  ,  -0.005379191268091,
		-0.0002975749787672 ,  0.001949415898098  ,  0.002161191993284  ,  0.001489764607338,
		0.0007547258959236  ,  0.000283814494307  ,  7.381821858659e-05 ,  1.044726838926e-05
};

static void my_fir_init_f32(fir_instance_f32 *S, uint16_t numTaps, const float *pCoeffs, float *pState)
{
    S->numTaps = numTaps;
    S->pCoeffs = pCoeffs;
    S->pState  = pState;
    for (uint16_t i = 0; i < (FIR_BLOCK_SIZE + numTaps - 1U); i++)
    {
        pState[i] = 0.0f;
    }
}

static void my_fir_f32(const fir_instance_f32 *S, const float *pSrc, float *pDst, uint32_t blockSize)
{
    float *pState = S->pState;
    const float *pCoeffs = S->pCoeffs;
    uint16_t numTaps = S->numTaps;

    for (uint32_t i = 0; i < blockSize; i++)
    {
        pState[numTaps - 1U + i] = pSrc[i];
    }

    for (uint32_t n = 0; n < blockSize; n++)
    {
        float acc = 0.0f;
        for (uint16_t k = 0; k < numTaps; k++)
        {
            acc += pCoeffs[k] * pState[numTaps - 1U + n - k];
        }
        pDst[n] = acc;
    }

    for (uint16_t i = 0; i < (numTaps - 1U); i++) {
        pState[i] = pState[blockSize + i];
    }
}

void fir_init(float first)
{
    my_fir_init_f32(&filter1, NUM_TAPS, Coeffs, State);

    for (uint32_t i = 0U; i < (FIR_BLOCK_SIZE + NUM_TAPS - 1U); i++)
    {
        State[i] = first;
    }
}

void fir_process(const float *in, float *out, uint32_t n)
{
    my_fir_f32(&filter1, in, out, n);
}
