#ifndef DSP_DRIVER_H
#define DSP_DRIVER_H

#include "main.h"
#include <stdint.h>

/* Boyut Tanımlamaları */
#define N         32U             // Toplam DMA tampon boyutu (32 örnek = 32 ms)
#define halfN     (N / 2U)        // Yarım tampon boyutu (16 örnek = 16 ms)

/* ============================================================================
 * MOD SEÇİMİ (TEST_MODE): değiştirip yeniden derle
 *   1: Sinüs      - Sadece DAC testi (ADC kullanılmaz)
 *   2: Filtresiz  - 8-Bit ADC -> DAC doğrudan aktarım
 *   3: FIR        - Sabit, vizede MATLAB'da tasarlanan 36 katsayı (fir_filter.c)
 *                   -3 dB noktası 81 Hz. Pot bu modda çıkışı etkilemez.
 *   4: IIR        - 5. derece Butterworth (iir_filter.c), kesim frekansı potla 20-200 Hz
 *                   FIR ile aynı sınırda karşılaştırmak için pot %34 -> 81 Hz
 * ============================================================================ */
#define TEST_MODE 4

/* Pin CubeMX'te ayarlı, adı main.h'da (CubeMX üretir):
 *  POT = PA0 -> ADC1 kanal 0 (sinyalden hemen sonra, 2. sırada okunur)
 */

/* Pot ayarları (Mod 4) */
#define POT_FC_MIN      20.0f     /* Pot en altta: kesim 20 Hz (10 Hz'lik sinyal hiç kesilmesin) */
#define POT_FC_MAX      200.0f    /* Pot en üstte: kesim 200 Hz (vizedeki ölçüm aralığı 25-200 Hz) */
#define POT_RAMP_ALPHA  0.1f      /* Rampa hızı: her 16 ms'de hedefe kalan farkın %10'u kadar yaklaşır */
#define POT_FC_STEP     0.1f      /* Kesim bu kadar (Hz) değişmeden katsayılar yeniden hesaplanmaz */

/* Fonksiyon Prototipleri */
void filter_init(void);
void filter_process(void);
void process_half_buffer(void);
void process_Cplt_buffer(void);
#endif
