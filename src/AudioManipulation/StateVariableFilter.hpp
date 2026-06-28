#pragma once
#include <cmath>

enum class FilterMode { LowPass, None };

/*
  ONE POLE LOW PASS FILTER:
  Calculated like: y[n] = y[n-1] + alpha(x[n] - y[n-1])
  Where alpha (the smoothing coefficient) is calculated as:
  alpha = (2*PI*fc)/fs; 
    -> with "fc" being the cutoff frequency 
    -> and "fs" being the sample rate
*/

struct StateVariableFilter {
  float lowPass = 0.0f;
  float highPass = 0.0f;
  float bandPass = 0.0f;

  float baseCutoff = 200.0f;      // The resting frequency of the LPF
  float filterEnvDepth = 5000.0f; // How many Hz the envelope adds during Attack
  float filterResonance = 0.7f;

	void setParams(float _baseCutoff, float _envDepth, float _resonance){
		this->baseCutoff = _baseCutoff;
		this->filterEnvDepth = _envDepth;
		this->filterResonance = _resonance;
	}

  float process(float input, float cutoff, double sampleRate) {
		// 1. Safety limits: We must keep the cutoff below 1/6th of the sample rate 
		// to keep the math stable without using the expensive sine function.
		// If sample rate is 44100, max cutoff is roughly 7350Hz.
		float maxCutoff = (float)sampleRate / 6.0f;
		if (cutoff > maxCutoff) cutoff = maxCutoff;
		if (cutoff < 20.0f) cutoff = 20.0f;
					
		// Clamp resonance heavily to prevent the filter from screaming
		if (filterResonance > 0.99f) filterResonance = 0.99f; 
		if (filterResonance < 0.0f) filterResonance = 0.0f;

		// 2. Pi-Optimized Tuning (f) and Damping (q)
		// No std::sin! Just fast, simple multiplication and division.
		float f = 2.0f * (float)M_PI * cutoff / (float)sampleRate;
		float q = 1.0f - filterResonance; 

		// 3. The Chamberlin SVF Math (Unchanged)
		lowPass = lowPass + (f * bandPass);
		highPass = input - lowPass - (q * bandPass);
		bandPass = bandPass + (f * highPass);

		return lowPass; 
	}
};