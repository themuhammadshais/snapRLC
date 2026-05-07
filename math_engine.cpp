#include "math_engine.h"
#include "constants.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>

using namespace std;

// ===========================================================================
// String-returning utility functions
// ===========================================================================

string prefixer_str(double number)
{
    if (number == 0.0) return "0.000 ";

    // SI prefix table
    struct Prefix { double scale; const char* symbol; };
    static const Prefix table[] = {
        {1e-24, "y"}, {1e-21, "z"}, {1e-18, "a"}, {1e-15, "f"},
        {1e-12, "p"}, {1e-9,  "n"}, {1e-6,  "u"}, {1e-3,  "m"},
        {1e0,   "" }, {1e3,   "k"}, {1e6,   "M"}, {1e9,   "G"},
        {1e12,  "T"}
    };

    double absval = fabs(number);
    for (auto& p : table) {
        double scaled = absval / p.scale;
        if (scaled >= 0.999 && scaled < 999.999) {
            double result = number / p.scale;
            ostringstream oss;
            oss << fixed << setprecision(3) << result << " " << p.symbol;
            return oss.str();
        }
    }

    // Fallback: just print the number
    ostringstream oss;
    oss << scientific << setprecision(3) << number << " ";
    return oss.str();
}

string capacitor_code_str(double cap)
{
    // Remove codes for capacitors smaller than 10pF as per user request
    if (cap < 10e-12) return "";

    if (cap <= 10.01e-6 && cap >= 10e-12) {
        double pf = cap * 1e12;
        int multiplier = 0;
        while (pf >= 99.5) {
            pf /= 10.0;
            multiplier++;
        }
        int sig_figs = (int)round(pf);
        ostringstream oss;
        oss << "[Code: " << sig_figs << multiplier << "]";
        return oss.str();
    }
    return "";
}

string format_resistance(double R)
{
    return prefixer_str(R) + "Ohm";
}

string format_capacitance(double C)
{
    string code = capacitor_code_str(C);
    string s = prefixer_str(C) + "F";
    if (!code.empty()) s += " " + code;
    return s;
}

string format_inductance(double L)
{
    return prefixer_str(L) + "H";
}

// ===========================================================================
// Profile application
// ===========================================================================

void apply_profile(DesignState& state)
{
    switch (state.app_choice) {
    case 0: // Precision Audio / Hi-Fi
        state.strict_small_caps = true;
        state.resistor_market_name = "Metal Film (Blue body, 1/4 Watt, low noise)";
        state.capacitor_note = "Polypropylene (PP) Film, Mica, or COG/NP0 Ceramic.\nThese preserve high fidelity audio signals without degradation.";
        state.inductor_note  = "Ferrite Core Inductor. High inductance in a small package.";
        break;
    case 1: // RF / Communications
        state.strict_small_caps = true;
        state.resistor_market_name = "Metal Film or Carbon Film (Low parasitic inductance)";
        state.capacitor_note = "COG/NP0 Ceramic or Silver Mica.\nHigh thermal stability required for RF.";
        state.inductor_note  = "Air Core Inductor or Shielded Inductor.\nAir core prevents saturation and core losses at RF frequencies.";
        break;
    case 2: // Power Supply / Heavy Filtering
        state.strict_small_caps = false;
        state.resistor_market_name = "Wirewound or Cement (High wattage: 5W-10W+)";
        state.capacitor_note = "Electrolytic, Tantalum, or large Polyester Film.\nPolarized capacitors OK for DC-biased ripple filtering.";
        state.inductor_note  = "Air Core or Iron Powder Core. Won't saturate under heavy load.";
        break;
    case 3: // General Prototyping
    default:
        state.strict_small_caps = false;
        state.resistor_market_name = "Carbon Film (Beige/tan body, 1/4 Watt)";
        state.capacitor_note = "X7R Ceramic or standard Electrolytic.\nGood for general signal processing and prototyping.";
        state.inductor_note  = "Ferrite Core Inductor. Compact and widely available.";
        break;
    }
}

// ===========================================================================
// Topology text
// ===========================================================================

string get_topology_text(int filter_type)
{
    switch (filter_type) {
    case 0: // HP
        return "SERIES HIGH-PASS FILTER\n"
               "1. Connect the Capacitor (C) in series with the input signal.\n"
               "2. Connect the Resistor (R) in parallel, bridging output to Ground.";
    case 1: // LP
        return "SERIES LOW-PASS FILTER\n"
               "1. Connect the Resistor (R) in series with the input signal.\n"
               "2. Connect the Capacitor (C) in parallel, bridging output to Ground.";
    case 2: // BP
        return "SERIES RLC BAND-PASS FILTER\n"
               "1. Connect R, C, and L in series with the input.\n"
               "2. Take the output from the Inductor terminal and Ground.";
    default:
        return "";
    }
}

// ===========================================================================
// Frequency response generation
// ===========================================================================

void generate_frequency_response(int filter_type, double fc, double Q,
                                  double* freqs, double* mags, int num_points,
                                  double f_min, double f_max)
{
    if (fc <= 0) fc = 1000.0;
    if (Q <= 0)  Q  = 1.0;

    double log_min = log10(f_min);
    double log_max = log10(f_max);

    for (int i = 0; i < num_points; i++) {
        double t = (double)i / (double)(num_points - 1);
        double f = pow(10.0, log_min + t * (log_max - log_min));
        freqs[i] = f;

        double mag_linear = 1.0;
        switch (filter_type) {
        case 1: // Low-Pass: 20*log10(1 / sqrt(1 + (f/fc)^2))
            mag_linear = 1.0 / sqrt(1.0 + pow(f / fc, 2.0));
            break;
        case 0: // High-Pass: 20*log10(1 / sqrt(1 + (fc/f)^2))
            mag_linear = 1.0 / sqrt(1.0 + pow(fc / f, 2.0));
            break;
        case 2: // Band-Pass: 20*log10(1 / sqrt(1 + Q^2*(f/f0 - f0/f)^2))
        {
            double x = Q * (f / fc - fc / f);
            mag_linear = 1.0 / sqrt(1.0 + x * x);
            break;
        }
        }

        mags[i] = 20.0 * log10(mag_linear + 1e-30); // avoid log(0)
    }
}

// ===========================================================================
// High-Pass / Low-Pass filter computation (mirrors filters.cpp logic)
// ===========================================================================

struct ComboHL_E {
    double R, C, error;
};

std::vector<FilterResult> compute_hi_low_pass(const DesignState& state)
{
    double cutoff = state.cutoff_frequency;
    double tol    = state.math_tolerance;
    bool   strict = state.strict_small_caps;

    vector<ComboHL_E> combos;
    auto add_combo = [&](double R, double C, double err) {
        for (auto& cb : combos)
            if (cb.R == R && cb.C == C) return;
        combos.push_back({R, C, err});
    };

    // TIER 1: strict small caps
    for (int i = 0; i < number_of_capacitors; i++) {
        double tc = commercially_viable_capacitors[i];
        if (strict && tc > 1.01e-6) continue;
        if (tc <= 0) continue; // Safety check
        double ideal_R = 1.0 / (2.0 * pi * cutoff * tc);
        for (int j = 0; j < number_of_resistors; j++) {
            double tr = commercially_viable_resistors[j];
            if (std::abs(ideal_R - tr) <= tr * tol)
                add_combo(tr, tc, std::abs(ideal_R - tr) / ideal_R);
        }
    }

    // TIER 2: expand to 10uF
    if (combos.empty() && strict) {
        for (int i = 0; i < number_of_capacitors; i++) {
            double tc = commercially_viable_capacitors[i];
            if (tc > 1.01e-6 && tc <= 10.01e-6) {
                if (tc <= 0) continue; // Safety check
                double ideal_R = 1.0 / (2.0 * pi * cutoff * tc);
                for (int j = 0; j < number_of_resistors; j++) {
                    double tr = commercially_viable_resistors[j];
                    if (std::abs(ideal_R - tr) <= tr * tol)
                        add_combo(tr, tc, std::abs(ideal_R - tr) / ideal_R);
                }
            }
        }
    }

    // TIER 3: full expansion
    if (combos.empty()) {
        for (int i = 0; i < number_of_capacitors; i++) {
            double tc = commercially_viable_capacitors[i];
            if (tc <= 0) continue; // Safety check
            double ideal_R = 1.0 / (2.0 * pi * cutoff * tc);
            for (int j = 0; j < number_of_resistors; j++) {
                double tr = commercially_viable_resistors[j];
                if (std::abs(ideal_R - tr) <= tr * tol)
                    add_combo(tr, tc, std::abs(ideal_R - tr) / ideal_R);
            }
        }
    }

    // Sort by error
    sort(combos.begin(), combos.end(), [](const ComboHL_E& a, const ComboHL_E& b) {
        return a.error < b.error;
    });

    // Build results
    vector<FilterResult> results;
    int count = min(4, (int)combos.size());

    if (count == 0) {
        // FALLBACK: find the closest R×C combination to the target frequency
        double best_err = 1e30;
        double best_R = 0, best_C = 0;
        for (int i = 0; i < number_of_capacitors; i++) {
            double tc = commercially_viable_capacitors[i];
            if (tc <= 0) continue;
            double ideal_R = 1.0 / (2.0 * pi * cutoff * tc);
            // Find the closest resistor
            for (int j = 0; j < number_of_resistors; j++) {
                double tr = commercially_viable_resistors[j];
                double actual_f = 1.0 / (2.0 * pi * tr * tc);
                double err = std::abs(actual_f - cutoff) / cutoff;
                if (err < best_err) {
                    best_err = err;
                    best_R = tr;
                    best_C = tc;
                }
            }
        }

        FilterResult fr;
        fr.R = best_R;  fr.C = best_C;  fr.L = 0;
        fr.error = best_err;
        fr.actual_freq = 1.0 / (2.0 * pi * fr.R * fr.C);
        fr.actual_bw = 0; fr.actual_q = 0;
        fr.actual_lower = 0; fr.actual_upper = 0;
        fr.is_fallback = true;
        fr.err_pct = std::abs(cutoff - fr.actual_freq) / cutoff * 100.0;
        fr.r_display = format_resistance(best_R);
        fr.c_display = format_capacitance(best_C);
        fr.l_display = "";
        fr.cap_code  = capacitor_code_str(best_C);
        fr.label     = "NEAREST MATCH (Best Available)";
        results.push_back(fr);
    } else {
        for (int i = 0; i < count; i++) {
            FilterResult fr;
            fr.R = combos[i].R;
            fr.C = combos[i].C;
            fr.L = 0;
            fr.error = combos[i].error;
            fr.actual_freq = 1.0 / (2.0 * pi * fr.R * fr.C);
            fr.err_pct = std::abs(cutoff - fr.actual_freq) / cutoff * 100.0;
            fr.actual_bw = 0; fr.actual_q = 0;
            fr.actual_lower = 0; fr.actual_upper = 0;
            fr.is_fallback = false;
            fr.r_display = format_resistance(fr.R);
            fr.c_display = format_capacitance(fr.C);
            fr.l_display = "";
            fr.cap_code  = capacitor_code_str(fr.C);
            fr.label = (i == 0) ? "RECOMMENDED BEST SET" : ("ALTERNATIVE " + to_string(i));
            results.push_back(fr);
        }
    }
    return results;
}

// ===========================================================================
// Band-Pass filter computation (mirrors filters.cpp logic)
// ===========================================================================

struct ComboBP_E {
    double R, C, L, error;
};

std::vector<FilterResult> compute_band_pass(const DesignState& state)
{
    double center_freq = state.cutoff_frequency;
    double Q           = state.q_factor;
    double tol         = state.math_tolerance;
    bool   strict      = state.strict_small_caps;
    double Bandwidth   = center_freq / Q;

    vector<ComboBP_E> combos;
    auto add_combo = [&](double R, double C, double L, double err) {
        for (auto& cb : combos)
            if (cb.R == R && cb.C == C && cb.L == L) return;
        combos.push_back({R, C, L, err});
    };

    // TIER 1
    for (int i = 0; i < number_of_inductors; i++) {
        double tl = commercially_viable_inductors[i];
        for (int k = 0; k < number_of_capacitors; k++) {
            double tc = commercially_viable_capacitors[k];
            if (strict && tc > 1.01e-6) continue;
            if (tl <= 0 || tc <= 0) continue; // Safety check
            double ideal_C = 1.0 / (4.0 * pow(pi, 2) * pow(center_freq, 2) * tl);
            if (std::abs(ideal_C - tc) <= tc * tol) {
                double ideal_R = Bandwidth * 2.0 * pi * tl;
                for (int j = 0; j < number_of_resistors; j++) {
                    double tr = commercially_viable_resistors[j];
                    if (std::abs(ideal_R - tr) <= tr * tol) {
                        double total_err = std::abs(ideal_C - tc)/tc + std::abs(ideal_R - tr)/tr;
                        add_combo(tr, tc, tl, total_err);
                    }
                }
            }
        }
    }

    // TIER 2
    if (combos.empty() && strict) {
        for (int i = 0; i < number_of_inductors; i++) {
            double tl = commercially_viable_inductors[i];
            for (int k = 0; k < number_of_capacitors; k++) {
                double tc = commercially_viable_capacitors[k];
                if (tc > 1.01e-6 && tc <= 10.01e-6) {
                    if (tl <= 0 || tc <= 0) continue; // Safety check
                    double ideal_C = 1.0 / (4.0 * pow(pi, 2) * pow(center_freq, 2) * tl);
                    if (std::abs(ideal_C - tc) <= tc * tol) {
                        double ideal_R = Bandwidth * 2.0 * pi * tl;
                        for (int j = 0; j < number_of_resistors; j++) {
                            double tr = commercially_viable_resistors[j];
                            if (std::abs(ideal_R - tr) <= tr * tol) {
                                double total_err = std::abs(ideal_C - tc)/tc + std::abs(ideal_R - tr)/tr;
                                add_combo(tr, tc, tl, total_err);
                            }
                        }
                    }
                }
            }
        }
    }

    // TIER 3
    if (combos.empty()) {
        for (int i = 0; i < number_of_inductors; i++) {
            double tl = commercially_viable_inductors[i];
            for (int k = 0; k < number_of_capacitors; k++) {
                double tc = commercially_viable_capacitors[k];
                if (tl <= 0 || tc <= 0) continue; // Safety check
                double ideal_C = 1.0 / (4.0 * pow(pi, 2) * pow(center_freq, 2) * tl);
                if (std::abs(ideal_C - tc) <= tc * tol) {
                    double ideal_R = Bandwidth * 2.0 * pi * tl;
                    for (int j = 0; j < number_of_resistors; j++) {
                        double tr = commercially_viable_resistors[j];
                        if (std::abs(ideal_R - tr) <= tr * tol) {
                            double total_err = std::abs(ideal_C - tc)/tc + std::abs(ideal_R - tr)/tr;
                            add_combo(tr, tc, tl, total_err);
                        }
                    }
                }
            }
        }
    }

    sort(combos.begin(), combos.end(), [](const ComboBP_E& a, const ComboBP_E& b) {
        return a.error < b.error;
    });

    vector<FilterResult> results;
    int count = min(4, (int)combos.size());

    if (count == 0) {
        // FALLBACK: find the closest L×C×R combination to the target frequency
        double best_err = 1e30;
        double best_R = 0, best_C = 0, best_L = 0;
        for (int i = 0; i < number_of_inductors; i++) {
            double tl = commercially_viable_inductors[i];
            if (tl <= 0) continue;
            for (int k = 0; k < number_of_capacitors; k++) {
                double tc = commercially_viable_capacitors[k];
                if (tc <= 0) continue;
                double actual_f = 1.0 / (2.0 * pi * sqrt(tl * tc));
                double freq_err = std::abs(actual_f - center_freq) / center_freq;
                if (freq_err < best_err) {
                    // Find the closest resistor for bandwidth
                    double ideal_R = Bandwidth * 2.0 * pi * tl;
                    double closest_R = commercially_viable_resistors[0];
                    double closest_R_err = 1e30;
                    for (int j = 0; j < number_of_resistors; j++) {
                        double tr = commercially_viable_resistors[j];
                        double r_err = std::abs(ideal_R - tr) / (ideal_R > 0 ? ideal_R : 1.0);
                        if (r_err < closest_R_err) {
                            closest_R_err = r_err;
                            closest_R = tr;
                        }
                    }
                    best_err = freq_err;
                    best_R = closest_R;
                    best_C = tc;
                    best_L = tl;
                }
            }
        }

        FilterResult fr;
        fr.R = best_R; fr.C = best_C; fr.L = best_L;
        fr.error = best_err;
        fr.actual_freq = 1.0 / (2.0 * pi * sqrt(fr.L * fr.C));
        fr.actual_bw = fr.R / (2.0 * pi * fr.L);
        fr.actual_q = fr.actual_freq / fr.actual_bw;
        fr.actual_lower = sqrt(pow(fr.actual_freq,2) + pow(fr.actual_bw/2.0,2)) - fr.actual_bw/2.0;
        fr.actual_upper = sqrt(pow(fr.actual_freq,2) + pow(fr.actual_bw/2.0,2)) + fr.actual_bw/2.0;
        fr.is_fallback = true;
        fr.err_pct = std::abs(center_freq - fr.actual_freq) / center_freq * 100.0;
        fr.r_display = format_resistance(best_R);
        fr.c_display = format_capacitance(best_C);
        fr.l_display = format_inductance(best_L);
        fr.cap_code  = capacitor_code_str(best_C);
        fr.label = "NEAREST MATCH (Best Available)";
        results.push_back(fr);
    } else {
        for (int i = 0; i < count; i++) {
            FilterResult fr;
            fr.R = combos[i].R; fr.C = combos[i].C; fr.L = combos[i].L;
            fr.error = combos[i].error;
            fr.actual_freq  = 1.0 / (2.0 * pi * sqrt(fr.L * fr.C));
            fr.actual_bw    = fr.R / (2.0 * pi * fr.L);
            fr.actual_q     = fr.actual_freq / fr.actual_bw;
            fr.actual_lower = sqrt(pow(fr.actual_freq,2) + pow(fr.actual_bw/2.0,2)) - fr.actual_bw/2.0;
            fr.actual_upper = sqrt(pow(fr.actual_freq,2) + pow(fr.actual_bw/2.0,2)) + fr.actual_bw/2.0;
            fr.is_fallback = false;
            fr.err_pct = std::abs(center_freq - fr.actual_freq) / center_freq * 100.0;
            fr.r_display = format_resistance(fr.R);
            fr.c_display = format_capacitance(fr.C);
            fr.l_display = format_inductance(fr.L);
            fr.cap_code  = capacitor_code_str(fr.C);
            fr.label = (i == 0) ? "RECOMMENDED BEST SET" : ("ALTERNATIVE " + to_string(i));
            results.push_back(fr);
        }
    }
    return results;
}
