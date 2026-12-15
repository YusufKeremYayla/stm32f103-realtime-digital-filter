#include "dsp_driver.h"
#include "fir_filter.h"
#include "iir_filter.h"
#include <math.h>

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim3;
extern DMA_HandleTypeDef hdma_tim3_ch4_up;

#define ADC_8BIT(x)  ((uint8_t)((x) >> 4))
#define ADC_CH_SAYISI  2U   /* ADC1'in her tetikte okuduğu kanal sayısı: sinyal + pot */

/* Ayar kontrolleri: yanlış ayarda derleme burada durur */
#if (TEST_MODE < 1) || (TEST_MODE > 4)
#error "TEST_MODE 1-4 arası olmalı (dsp_driver.h)"
#endif
#if (halfN > FIR_BLOCK_SIZE)
#error "halfN, FIR_BLOCK_SIZE değerinden büyük olamaz (fir_filter.h)"
#endif

volatile uint16_t adc_buffer[N * ADC_CH_SAYISI];

volatile uint16_t dac_buffer[N] = {0};

#if (TEST_MODE == 1)
static const uint8_t sine_table[N] = {
    128, 152, 176, 198, 218, 234, 245, 253,
    255, 253, 245, 234, 218, 198, 176, 152,
    128, 103,  79,  57,  37,  21,  10,   2,
      0,   2,  10,  21,  37,  57,  79, 103
};
#endif

volatile int flag_half = 0;
volatile int flag_full = 0;

static uint16_t adc_read_channel(uint32_t channel)
{
    uint32_t cr1  = ADC1->CR1;
    uint32_t cr2  = ADC1->CR2;
    uint32_t sqr1 = ADC1->SQR1;
    uint32_t sqr3 = ADC1->SQR3;

    ADC1->CR1  = cr1 & ~ADC_CR1_SCAN;    /* Tarama kapalı: sadece 1. sıradaki kanal */
    ADC1->SQR1 = sqr1 & ~ADC_SQR1_L;     /* Dizi uzunluğu: 1 dönüşüm                */
    ADC1->SQR3 = channel;                /* 1. sıraya istenen kanal                 */
    ADC1->CR2  = (cr2 & ~ADC_CR2_EXTSEL) | ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG | ADC_CR2_ADON; /* EXTSEL=111: SWSTART */
    ADC1->CR2 |= ADC_CR2_SWSTART;
    uint32_t t = 100000U;
    while (((ADC1->SR & ADC_SR_EOC) == 0U) && (--t != 0U)) { }
    uint16_t v = (uint16_t)(ADC1->DR & 0x0FFFU);   /* DR okununca EOC bayrağı silinir */

    ADC1->CR2  = cr2;                    /* Ayarları geri yükle */
    ADC1->SQR3 = sqr3;
    ADC1->SQR1 = sqr1;
    ADC1->CR1  = cr1;
    return v;
}
static float fc_now;      /* Kesim frekansı (Hz): rampayla hedefe yaklaşan değer         */
static float fc_applied;  /* Katsayıları en son hesaplanan kesim frekansı (Hz)           */

static uint16_t pot_average(uint32_t start)
{
    uint32_t sum = 0U;
    for (uint32_t i = 0U; i < halfN; i++) {
        sum += adc_buffer[(start + i) * ADC_CH_SAYISI + 1U];   /* tek sıralar: pot */
    }
    return (uint16_t)(sum / halfN);
}

static float pot_to_fc(uint16_t raw)
{
    return POT_FC_MIN + (POT_FC_MAX - POT_FC_MIN) * ((float)raw / 4095.0f);
}

static void pot_ramp_update(uint16_t pot_raw)
{
    float target = pot_to_fc(pot_raw);
    fc_now += POT_RAMP_ALPHA * (target - fc_now);

    if (fabsf(fc_now - fc_applied) >= POT_FC_STEP) {
        fc_applied = fc_now;
        iir_set_cutoff(fc_applied);
    }
}

void filter_init(void)
{
    HAL_ADCEx_Calibration_Start(&hadc1);

    fc_now     = pot_to_fc(adc_read_channel(ADC_CHANNEL_0));
    fc_applied = fc_now;

    float first = (float)ADC_8BIT(adc_read_channel(ADC_CHANNEL_1));
    fir_init(first);
    iir_init(first, fc_now);
    for (uint32_t i = 0U; i < N; i++)
    {

#if (TEST_MODE == 1)
        dac_buffer[i] = sine_table[i];
#else
        dac_buffer[i] = (uint16_t)(first + 0.5f);
#endif
    }

    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, N * ADC_CH_SAYISI);

    HAL_DMA_Start(&hdma_tim3_ch4_up, (uint32_t)dac_buffer, (uint32_t)&GPIOB->ODR, N);
    __HAL_TIM_ENABLE_DMA(&htim3, TIM_DMA_UPDATE);

    HAL_TIM_Base_Start(&htim3);
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        flag_half = 1;
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        flag_full = 1;
    }
}

void filter_process(void)
{
    if (flag_half) {
        flag_half = 0;
        process_half_buffer();
    }

    if (flag_full) {
        flag_full = 0;
        process_Cplt_buffer();
    }
}

static void process_block(uint32_t start)
{
    float in_f32[halfN];
    float out_f32[halfN];

    for (uint32_t i = 0U; i < halfN; i++) {
        in_f32[i] = (float)ADC_8BIT(adc_buffer[(start + i) * ADC_CH_SAYISI]);   /* çift sıralar: sinyal */
    }

    pot_ramp_update(pot_average(start));

#if (TEST_MODE == 1)
    (void)in_f32;
    for (uint32_t i = 0U; i < halfN; i++) {
        out_f32[i] = (float)sine_table[start + i];   /* Mod 1: sinüs     */
    }
#elif (TEST_MODE == 2)
    for (uint32_t i = 0U; i < halfN; i++) {
        out_f32[i] = in_f32[i];                      /* Mod 2: filtresiz */
    }
#elif (TEST_MODE == 3)
    fir_process(in_f32, out_f32, halfN);             /* Mod 3: sabit FIR */
#else
    iir_process(in_f32, out_f32, halfN);             /* Mod 4: potlu IIR */
#endif

    for (uint32_t i = 0U; i < halfN; i++) {
        float val = out_f32[i];
        if (val < 0.0f)   val = 0.0f;
        if (val > 255.0f) val = 255.0f;
        dac_buffer[start + i] = (uint16_t)(val + 0.5f);
    }
}

void process_half_buffer(void)
{
    process_block(0U);
}

void process_Cplt_buffer(void)
{
    process_block(halfN);
}
