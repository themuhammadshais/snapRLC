#ifndef MATH_ENGINE_H
#define MATH_ENGINE_H

#include "design_state.h"
#include <vector>
#include <string>

// ---------------------------------------------------------------------------
// Core computation functions (GUI-friendly, no cout)
// ---------------------------------------------------------------------------

// Compute HP or LP filter component combinations
std::vector<FilterResult> compute_hi_low_pass(const DesignState& state);

// Compute Band-Pass filter component combinations
std::vector<FilterResult> compute_band_pass(const DesignState& state);

// Get topology recommendation text
std::string get_topology_text(int filter_type);

// ---------------------------------------------------------------------------
// Frequency response for plotting
// ---------------------------------------------------------------------------

// Generate logarithmically-spaced frequency points and magnitude in dB
// filter_type: 0=HP, 1=LP, 2=BP
// fc: cutoff/center frequency in Hz
// Q: quality factor (only used for BP)
// freqs[]: output frequency array (Hz)
// mags[]:  output magnitude array (dB)
// num_points: size of arrays
void generate_frequency_response(int filter_type, double fc, double Q,
                                  double* freqs, double* mags, int num_points,
                                  double f_min, double f_max);

// ---------------------------------------------------------------------------
// Profile application (sets notes/flags on DesignState)
// ---------------------------------------------------------------------------
void apply_profile(DesignState& state);

// ---------------------------------------------------------------------------
// String-returning utility functions
// ---------------------------------------------------------------------------
std::string prefixer_str(double number);
std::string capacitor_code_str(double cap);
std::string format_resistance(double R);
std::string format_capacitance(double C);
std::string format_inductance(double L);

#endif // MATH_ENGINE_H
