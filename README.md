# STM32F103 Real-Time Digital Filter

Real-time FIR and potentiometer-tunable IIR digital filters running on an STM32F103C8 (Cortex-M3, no FPU), simulated in Proteus and verified against MATLAB.

![Proteus schematic](docs/images/proteus_schematic.png)

## Overview

A 10 Hz signal mixed with 500 Hz noise is sampled at 1 kHz, filtered on the microcontroller and written back out through an 8-bit DAC. The same hardware runs two filters:

| | FIR | IIR |
|---|---|---|
| Design | Parks-McClellan (equiripple), designed in MATLAB | 5th-order Butterworth, bilinear transform with pre-warping |
| Coefficients | 36, fixed, from MATLAB | 15, computed on the MCU at run time |
| Cutoff | 81.3 Hz (−3 dB) | 20-200 Hz, set with a potentiometer |
| Structure | Direct form | 3 cascaded sections (1st order + 2 biquads), transposed direct form II |
| Phase | Linear, 17.5 ms constant delay | Non-linear, 6.2-7.9 ms delay |
| Work per 16-sample block | 576 multiply-accumulates | 240 multiplications |

When the potentiometer is turned, the MCU recomputes the IIR coefficients with the bilinear transform equations. The cutoff moves towards the new value in small steps so the output does not jump.

## Signal chain

1. **Analog front end:** summing amplifier and level shifter (signal moved to 0.3-2.7 V), RC filter (10 kΩ / 10 nF), into PA1 (ADC1_IN1).
2. **Potentiometer:** 1 kΩ between 3.3 V and GND, wiper on PA0 (ADC1_IN0).
3. **Sampling:** TIM3 update event (TRGO) triggers ADC1 every 1 ms. ADC1 scans both channels, 12-bit results are shifted to 8 bits. DMA1 Channel 1 fills a circular buffer.
4. **Processing:** double buffer of 32 samples, each half (16 samples, 16 ms) is filtered while the other half fills.
5. **Output:** DMA1 Channel 3, triggered by the same TIM3 event, writes the output buffer to GPIOB (PB0-PB7) → DAC0808 → op-amp I/V converter (Rf = 3.3 kΩ, Cf = 470 nF, about 103 Hz) → VOUT.

System clock: HSI / 2 × 16 = 64 MHz. TIM3: prescaler 63, auto-reload 999 → 1 kHz.

## Test modes

Selected with `TEST_MODE` in `firmware/Core/Inc/dsp_driver.h` (rebuild after changing it).

| Mode | What it does | Checks |
|---|---|---|
| 1 | Writes a 32-point sine table to the DAC | Timer, DMA, DAC and output stage |
| 2 | Copies ADC samples straight to the DAC | ADC and the whole chain without a filter |
| 3 | FIR filter | FIR filter |
| 4 | IIR filter, cutoff from the potentiometer | IIR filter and coefficient calculation |

## Results

- **IIR coefficients:** At 81.2 Hz the coefficients computed on the MCU match MATLAB's second-order sections to four decimal places.
- **IIR gain:** After removing the zero-order hold and output RC filter effects from the measured gain, the filter gain matches the MATLAB response within 0.01 (10-150 Hz).
- **IIR phase:** Filter delays derived from the measured input-output delay match MATLAB within 0.1 ms (10-100 Hz).
- **Potentiometer:** The gain measured at the cutoff frequency matches the expected value at 0 %, 34 %, 50 % and 100 % pot positions (20, 81.2, 110 and 200 Hz).
- **FIR gain:** Within 0.1 dB of the MATLAB response between 25 and 125 Hz.
- **FIR phase:** The measured delay stays at 17.4 ms from 10 to 125 Hz (MATLAB: 17.5 ms), which confirms linear phase.
- **Total latency at 10 Hz:** 51.5 ms with the FIR filter, 40.2 ms with the IIR filter. 32 ms of this comes from the double buffer.

![MATLAB IIR response, fc = 81.2 Hz](docs/images/matlab_iir_response.png)

## Repository layout

```
firmware/   STM32CubeIDE project (Core/Src: dsp_driver.c, fir_filter.c, iir_filter.c, main.c)
proteus/    Proteus 8.13 project (schematic and simulation)
matlab/     MATLAB Filter Designer sessions (.fda) and the exported FIR coefficients
docs/       Images used in this README
```

Code comments are in Turkish.

## Building and simulating

1. **Firmware:** In STM32CubeIDE choose *File → Import → Existing Projects into Workspace* and select the `firmware` folder. Build the project. The output is `firmware/Debug/bitirme_tasarim_ADC.hex`.
2. **Proteus:** Open `proteus/digital_filter_fir_iir.pdsprj`. Double-click the STM32F103C8 and set *Program File* to the `.hex` file from step 1.
3. **ADC model fix:** In Proteus 8.13, the STM32F103C8 model reads 0 on every ADC channel. The cause is the switch between the pin and the ADC (`U16_SW8`), which is defined as a digital primitive in the model file. To fix it, copy `CM3_STM32F103C8.MDF` from the Proteus `MODELS` folder, change `PRIMITIVE=DIGITAL` to `PRIMITIVE=PASSIVE` on the `U16_SW8,DSWITCH` line, and point the MCU's *MODFILE* property to the edited copy. The modified model file is not included here because it belongs to Labcenter.

## Tools

STM32CubeIDE and STM32CubeMX (HAL), Proteus 8.13, MATLAB R2024a with Signal Processing Toolbox.

## About

Electrical-Electronics Engineering Design project, Sakarya University of Applied Sciences, 2026.
Author: Yusuf Kerem Yayla. Supervisor: Dr. Ahmet Karaca.

## License

The project code is released under the MIT License (see `LICENSE`). The STM32 HAL and CMSIS files in `firmware/Drivers` keep their own licenses from STMicroelectronics and Arm.
