#pragma once

#include <stddef.h>

namespace mathCalc {
constexpr size_t sampleCount = 100;
constexpr size_t fftSize = 128;
constexpr size_t binCount = fftSize / 2 + 1;
static_assert(sampleCount <= fftSize, "FFT buffer too small");

struct Analysis {
    float magnitude[binCount];
    float meanSquare;
};

// Returns false if CMSIS cannot initialize the transform.
bool analyze(const float (&samples)[sampleCount], Analysis& result);
}  // namespace mathCalc
