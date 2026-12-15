/*
 * iir_filter.h
 *
 *  Created on: 1 Ara 2026
 *      Author: yusuf
 *
 *  IIR filtre: sadece filtre hesabı var, donanım (ADC, DMA, TIM) yok.
 *  Donanım ve mod seçimi dsp_driver.c'de.
 *
 *  Yapı: 3 biquad art arda (kaskad), her biri Transposed Direct Form II.
 *  Tasarım: Butterworth alçak geçiren, 5. derece, Fs = 1000 Hz.
 *  Kesim frekansı (-3 dB noktası, sinyalin %71'inin geçtiği yer) sabit değil:
 *  pot ile 20-200 Hz arasında ayarlanır, 15 katsayıyı STM32 çalışırken
 *  kendisi hesaplar (iir_set_cutoff). MATLAB karşılığı: butter(5, fc/500).
 */

#ifndef INC_IIR_FILTER_H_
#define INC_IIR_FILTER_H_

#include <stdint.h>

#define IIR_NUM_STAGES  3U        /* Kaç biquad art arda bağlı (5. derece = 1 + 2 + 2)     */
#define IIR_FS          1000.0f   /* Örnekleme frekansı (Hz), TIM3 = 1 kHz                 */
#define IIR_FC_LOW      5.0f      /* Güvenli alt sınır (Hz)                                */
#define IIR_FC_HIGH     400.0f    /* Güvenli üst sınır (Hz), Fs/2'nin (500 Hz) altı        */

/* Filtreyi hazırlar.
 * first:    açılışta okunan ilk ADC ölçümü (0-255). Kutular (w1, w2)
 *           "giriş hep first'müş" gibi doldurulur, çıkış 0'dan tırmanmaz.
 * fc_start: başlangıç kesim frekansı (Hz), potun açılıştaki yeri. */
void iir_init(float first, float fc_start);

/* Kesim frekansını fc (Hz) yapar, 15 katsayıyı yeniden hesaplar. */
void iir_set_cutoff(float fc);

/* in'deki n örneği filtreler, sonucu out'a yazar. */
void iir_process(const float *in, float *out, uint32_t n);

#endif /* INC_IIR_FILTER_H_ */
