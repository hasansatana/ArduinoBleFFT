#include "MathUtilities.hpp"
#include <arm_math.h>
#include <math.h>

namespace mathCalc {
bool analyze(const float (&samples)[sampleCount], Analysis& result) {
    arm_rfft_fast_instance_f32 fft;
    if (arm_rfft_fast_init_f32(&fft, fftSize) != ARM_MATH_SUCCESS) {
        return false;
    }

    // CMSIS modifies its input. Preserve the original window for serial output.
    float padded[fftSize] = {};
    float packed[fftSize];
    float sumSquares = 0;
    for (size_t i = 0; i < sampleCount; ++i) {
        padded[i] = samples[i];
        sumSquares += samples[i] * samples[i];
    }
    result.meanSquare = sumSquares / sampleCount;
    arm_rfft_fast_f32(&fft, padded, packed, 0);

    // The first pair holds two real coefficients, DC and Nyquist.
    result.magnitude[0] = fabsf(packed[0]);
    result.magnitude[fftSize / 2] = fabsf(packed[1]);
    arm_cmplx_mag_f32(packed + 2, result.magnitude + 1, binCount - 2);
    return true;
}
}  // namespace mathCalc
