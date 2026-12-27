#include <Arduino.h>
#include "MathUtilities.hpp"

#ifndef USE_SINE
#define USE_SINE 0
#endif
#if !USE_SINE
#include <Arduino_LSM9DS1.h>
#endif

namespace {
float samples[mathCalc::sampleCount];
mathCalc::Analysis result;
size_t count = 0;
float sampleRate;

void fail(const char* message) {
    for (;;) {
        Serial.println(message);
        delay(1000);
    }
}

void sendFrame(unsigned long dspUs) {
    Serial.println("FFT1");
    Serial.println(sampleRate, 3);
    for (float sample : samples) {
        Serial.println(sample, 6);
    }
    for (float bin : result.magnitude) {
        Serial.println(bin, 6);
    }
    Serial.println(result.meanSquare, 6);
    Serial.println(dspUs);
}
}  // namespace

void setup() {
    Serial.begin(115200);
#if USE_SINE
    sampleRate = 100.0f;
#else
    if (!IMU.begin()) {
        fail("IMU initialization failed");
    }
    sampleRate = IMU.accelerationSampleRate();
#endif
}

void loop() {
#if USE_SINE
    samples[count] = sinf(2.0f * PI * 5.0f * count / sampleRate);
    delay(10);
#else
    if (!IMU.accelerationAvailable()) {
        return;
    }
    float x, y, z;
    if (!IMU.readAcceleration(x, y, z)) {
        count = 0;
        return;
    }
    samples[count] = x;
#endif

    if (++count == mathCalc::sampleCount) {
        count = 0;
        const unsigned long start = micros();
        if (!mathCalc::analyze(samples, result)) {
            fail("FFT initialization failed");
        }
        const unsigned long dspUs = micros() - start;
        if (Serial) {
            sendFrame(dspUs);
        }
    }
}
