/*
 * fir_filter.h
 *
 *  FIR filtre: sadece filtre hesabı var, donanım (ADC, DMA, TIM) yok.
 *  Donanım ve mod seçimi dsp_driver.c'de.
 *
 *  Tasarım (vize): MATLAB Filter Designer, Equiripple (Parks-McClellan),
 *  36 katsayı, Fs = 1000 Hz, Fpass = 10 Hz, Fstop = 200 Hz.
 *  Katsayılar sabit, fir_filter.c'deki tabloda hazır.
 *  Sinyalin yaklaşık %71'ini geçirdiği nokta (-3 dB noktası): 81 Hz.
 */

#ifndef INC_FIR_FILTER_H_
#define INC_FIR_FILTER_H_

#include <stdint.h>

#define NUM_TAPS        36U   /* FIR katsayı sayısı (MATLAB tasarımı)                       */
#define FIR_BLOCK_SIZE  16U   /* Bir seferde gelen en fazla örnek (= halfN, dsp_driver.h)   */

/* Filtreyi hazırlar.
 * first: açılışta okunan ilk ADC ölçümü (0-255). Geçmiş (State) bu sayıyla
 *        doldurulur, böylece çıkış 0'dan tırmanmaz. */
void fir_init(float first);

/* in'deki n örneği filtreler, sonucu out'a yazar (n <= FIR_BLOCK_SIZE). */
void fir_process(const float *in, float *out, uint32_t n);

#endif /* INC_FIR_FILTER_H_ */
