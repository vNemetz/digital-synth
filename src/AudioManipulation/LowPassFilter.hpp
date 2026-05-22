#pragma once
#include <cmath>

/*
  ONE POLE LOW PASS FILTER:
  Calculated like: y[n] = y[n-1] + alpha(x[n] - y[n-1])
  Where alpha (the smoothing coefficient) is calculated as:
  alpha = (2*PI*fc)/fs; 
    -> with "fc" being the cutoff frequency 
    -> and "fs" being the sample rate
*/

struct LowPassFilter {
    float previousOutput = 0.0f; // Stores y[n-1]

    float process(float input, float cutoff, double sampleRate) {
        // Safety limits so the filter doesn't explode mathematically
        if (cutoff > 20000.0f) cutoff = 20000.0f;
        if (cutoff < 20.0f) cutoff = 20.0f;

        // Calculate the alpha coefficient
        float alpha = (2.0f * (float)M_PI * cutoff) / (float)sampleRate;
        if (alpha > 1.0f) alpha = 1.0f; // Prevent instability

        // Apply the filter math
        previousOutput += alpha * (input - previousOutput);
        return previousOutput;
    }
};