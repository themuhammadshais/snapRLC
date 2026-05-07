#include "filters.h"
#include "constants.h"
#include "utils.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <cmath>

using namespace std;

// Structures for Multi-Combination Output
struct ComboHL {
    double R;
    double C;
    double error;
};

struct ComboBP {
    double R;
    double C;
    double L;
    double error;
};

void automatic_topology_recommendation(int type)
{
    cout << "                -------------------------------------------------------------------" << endl;
    cout << "                                   Recommended Circuit Topology" << endl;
    cout << "                -------------------------------------------------------------------" << endl;
    if (type == 1)
    {
        cout << "                RECOMMENDATION: Series High-Pass Filter" << endl;
        cout << "                CONNECTION INSTRUCTIONS:" << endl;
        cout << "                1. Connect the Capacitor (C) in series with the input signal." << endl;
        cout << "                2. Connect the Resistor (R) in parallel, bridging the output of filter to Ground." << endl;
    }
    else if (type == 2)
    {
        cout << "                RECOMMENDATION: Series Low-Pass Filter" << endl;
        cout << "                CONNECTION INSTRUCTIONS:" << endl;
        cout << "                1. Connect the Resistor (R) in series with the input signal." << endl;
        cout << "                2. Connect the Capacitor (C) in parallel, bridging the output to Ground." << endl;
    }
    else if (type == 3)
    {
        cout << "                RECOMMENDATION: Series RLC Band-Pass Filter" << endl;
        cout << "                CONNECTION INSTRUCTIONS:" << endl;
        cout << "                1. Respectively connect the Resistor (Rs), Capacitor (C), and Inductor (L) in series with the input." << endl;
        cout << "                2. Take the output from the remaining terminal of the Inductor and Ground." << endl;
    }
    cout << "                -------------------------------------------------------------------" << endl << endl;
}


// High Pass Filter / Low Pass Filter 
void hi_low_pass_filter(double cutoff)
{
    vector<ComboHL> combos;
    auto add_combo = [&](double test_resistor, double test_capacitor, double error_margin) {
        for (const auto& cb : combos) {
            if (cb.R == test_resistor && cb.C == test_capacitor) return;
        }
        combos.push_back({test_resistor, test_capacitor, error_margin});
    };

    // TIER 1: STRICT MICA/FILM PRIORITY (<= 1uF ONLY)
    for (int i = 0; i < number_of_capacitors; i++)
    {
        double test_capacitor = commercially_viable_capacitors[i];
        if (strict_small_caps && test_capacitor > 1.01e-6) continue; // Skip large caps if application dictates

        double ideal_resistance = 1.0 / (2 * pi * cutoff * test_capacitor);
        for (int j = 0; j < number_of_resistors; j++)
        {
            double test_resistor = commercially_viable_resistors[j];
            if (std::abs(ideal_resistance - test_resistor) <= test_resistor * math_tolerance) 
            {
                add_combo(test_resistor, test_capacitor, std::abs(ideal_resistance - test_resistor) / ideal_resistance);
            }
        }
    }

    // TIER 2: EXPANSION (If tight audio/RF bounds couldn't be met)
    if (combos.empty() && strict_small_caps) 
    {
        cout << "                [!] No standard values found under 1μF within your " << (math_tolerance * 100) << "% tolerance limit." << endl;
        cout << "                Expanding search up to 10μF (May require parallel wiring of film caps)..." << endl;
        for (int i = 0; i < number_of_capacitors; i++) {
            double test_capacitor = commercially_viable_capacitors[i];
            if (test_capacitor > 1.01e-6 && test_capacitor <= 10.01e-6) {
                double ideal_resistance = 1.0 / (2 * pi * cutoff * test_capacitor);
                for (int j = 0; j < number_of_resistors; j++) {
                    double test_resistor = commercially_viable_resistors[j];
                    if (std::abs(ideal_resistance - test_resistor) <= test_resistor * math_tolerance) {
                        add_combo(test_resistor, test_capacitor, std::abs(ideal_resistance - test_resistor) / ideal_resistance);
                    }
                }
            }
        }
    }

    // TIER 3: TOTAL EXPANSION TO ELECTROLYTICS
    if (combos.empty())
    {
        if (strict_small_caps) {
            cout << "                [!] Still no matches found. Forcing expansion into Electrolytic (μF) range..." << endl;
        } else {
            cout << "                [!] Expanding search bounds across all component arrays..." << endl;
        }
        
        for (int i = 0; i < number_of_capacitors; i++) {
            double test_capacitor = commercially_viable_capacitors[i];
            double ideal_resistance = 1.0 / (2 * pi * cutoff * test_capacitor);
            for (int j = 0; j < number_of_resistors; j++) {
                double test_resistor = commercially_viable_resistors[j];
                if (std::abs(ideal_resistance - test_resistor) <= test_resistor * math_tolerance) {
                    add_combo(test_resistor, test_capacitor, std::abs(ideal_resistance - test_resistor) / ideal_resistance);
                }
            }
        }
    }

    // FINAL FALLBACK: Find the nearest available R×C combination.
    if (combos.empty())
    {
        cout << "                [!] No viable standard components found within your " << (math_tolerance * 100) << "% tolerance limit." << endl;
        cout << "                NEAREST MATCH: Searching all components for closest frequency..." << endl;
        
        double best_err = 1e30;
        double best_R = 0, best_C = 0;
        for (int i = 0; i < number_of_capacitors; i++) {
            double tc = commercially_viable_capacitors[i];
            if (tc <= 0) continue;
            for (int j = 0; j < number_of_resistors; j++) {
                double tr = commercially_viable_resistors[j];
                double actual_f = 1.0 / (2 * pi * tr * tc);
                double err = std::abs(actual_f - cutoff) / cutoff;
                if (err < best_err) {
                    best_err = err;
                    best_R = tr;
                    best_C = tc;
                }
            }
        }

        double actual_fc = 1.0 / (2 * pi * best_R * best_C);
        double err_pct = std::abs(cutoff - actual_fc) / cutoff * 100.0;

        cout << "                --- NEAREST MATCH (Best Available) ---" << endl;
        cout << "                Resistors: " << endl;
        cout << "                "; prefixer(best_R); cout << "Ohm" << endl;
        cout << "                Type: " << resistor_market_name << endl;
        cout << "                Capacitors: " << endl;
        cout << "                "; prefixer(best_C); cout << "F"; print_capacitor_code(best_C); cout << endl;
        cout << "                -------------------------------------------" << endl;
        cout << "                Actual Cutoff: " << fixed << setprecision(2) << actual_fc << " Hz (" << err_pct << "% Error)" << endl;
        return;
    }

    // Sort using inline lambda to replace the old global compare function
    sort(combos.begin(), combos.end(), [](const ComboHL& a, const ComboHL& b) {
        return a.error < b.error;
    });
    
    int print_count = min(4, (int)combos.size());
    for (int i = 0; i < print_count; i++) 
    {
        if (i == 0) cout << "                --- RECOMMENDED BEST SET ---" << endl;
        else cout << "                --- ALTERNATIVE " << i << " ---" << endl;
        
        // Actual EE Math
        double actual_fc = 1.0 / (2 * pi * combos[i].R * combos[i].C);
        double err_pct = std::abs(cutoff - actual_fc) / cutoff * 100.0;

        cout << "                Resistors: " << endl;
        cout << "                "; prefixer(combos[i].R); cout << "Ω" << endl;
        cout << "                Type: " << resistor_market_name << endl;
        cout << "                Capacitors: " << endl;
        cout << "                "; prefixer(combos[i].C); cout << "F"; print_capacitor_code(combos[i].C); cout << endl;
        cout << "                -------------------------------------------" << endl;
        cout << "                Actual Cutoff: " << fixed << setprecision(2) << actual_fc << " Hz (" << err_pct << "% Error)" << endl << endl;
    }
}


// Band Pass filter / Resistor Calculator
void band_pass(double center_freq)
{
    double Bandwidth = center_freq / q_factor;

    vector<ComboBP> combos;
    auto add_combo = [&](double test_resistor, double test_capacitor, double test_inductor, double total_error) {
        for (const auto& cb : combos) {
            if (cb.R == test_resistor && cb.C == test_capacitor && cb.L == test_inductor) return;
        }
        combos.push_back({test_resistor, test_capacitor, test_inductor, total_error});
    };

    // TIER 1: STRICT MICA/FILM PRIORITY (<= 1uF ONLY)
    for (int i = 0; i < number_of_inductors; i++)
    {
        double test_inductor = commercially_viable_inductors[i];
        for (int k = 0; k < number_of_capacitors; k++)
        {
            double test_capacitor = commercially_viable_capacitors[k];
            if (strict_small_caps && test_capacitor > 1.01e-6) continue; // STRICT limit

            double ideal_capacitance = 1.0 / (4 * pow(pi, 2) * pow(center_freq, 2) * test_inductor);
            if (std::abs(ideal_capacitance - test_capacitor) <= test_capacitor * math_tolerance) 
            {
                double ideal_resistance = Bandwidth * 2 * pi * test_inductor;
                for (int j = 0; j < number_of_resistors; j++)
                {
                    double test_resistor = commercially_viable_resistors[j];
                    if (std::abs(ideal_resistance - test_resistor) <= test_resistor * math_tolerance) 
                    {
                        double total_error = (std::abs(ideal_capacitance - test_capacitor)/test_capacitor) + (std::abs(ideal_resistance - test_resistor)/test_resistor);
                        add_combo(test_resistor, test_capacitor, test_inductor, total_error);
                    }
                }
            }
        }
    }

    // TIER 2: EXPANSION (If tight audio/RF bounds couldn't be met)
    if (combos.empty() && strict_small_caps)
    {
        cout << "                [!] No standard values found under 1μF. Expanding search up to 10μF..." << endl;
        for (int i = 0; i < number_of_inductors; i++) {
            double test_inductor = commercially_viable_inductors[i];
            for (int k = 0; k < number_of_capacitors; k++) {
                double test_capacitor = commercially_viable_capacitors[k];
                if (test_capacitor > 1.01e-6 && test_capacitor <= 10.01e-6) {
                    double ideal_capacitance = 1.0 / (4 * pow(pi, 2) * pow(center_freq, 2) * test_inductor);
                    if (std::abs(ideal_capacitance - test_capacitor) <= test_capacitor * math_tolerance) {
                        double ideal_resistance = Bandwidth * 2 * pi * test_inductor;
                        for (int j = 0; j < number_of_resistors; j++) {
                            double test_resistor = commercially_viable_resistors[j];
                            if (std::abs(ideal_resistance - test_resistor) <= test_resistor * math_tolerance) {
                                double total_error = (std::abs(ideal_capacitance - test_capacitor)/test_capacitor) + (std::abs(ideal_resistance - test_resistor)/test_resistor);
                                add_combo(test_resistor, test_capacitor, test_inductor, total_error);
                            }
                        }
                    }
                }
            }
        }
    }

    // TIER 3: TOTAL EXPANSION TO ELECTROLYTICS
    if (combos.empty())
    {
        if (strict_small_caps) {
            cout << "                [!] Still no matches found. Forcing expansion into Electrolytic (μF) range..." << endl;
        } else {
            cout << "                [!] Expanding search bounds across all component arrays..." << endl;
        }
        for (int i = 0; i < number_of_inductors; i++) {
            double test_inductor = commercially_viable_inductors[i];
            for (int k = 0; k < number_of_capacitors; k++) {
                double test_capacitor = commercially_viable_capacitors[k];

                double ideal_capacitance = 1.0 / (4 * pow(pi, 2) * pow(center_freq, 2) * test_inductor);
                if (std::abs(ideal_capacitance - test_capacitor) <= test_capacitor * math_tolerance) {
                    double ideal_resistance = Bandwidth * 2 * pi * test_inductor;
                    for (int j = 0; j < number_of_resistors; j++) {
                        double test_resistor = commercially_viable_resistors[j];
                        if (std::abs(ideal_resistance - test_resistor) <= test_resistor * math_tolerance) {
                            double total_error = (std::abs(ideal_capacitance - test_capacitor)/test_capacitor) + (std::abs(ideal_resistance - test_resistor)/test_resistor);
                            add_combo(test_resistor, test_capacitor, test_inductor, total_error);
                        }
                    }
                }
            }
        }
    }

    // FINAL FALLBACK: Find the nearest available L×C×R combination.
    if (combos.empty())
    {
        cout << "                [!] No viable standard components found within your " << (math_tolerance * 100) << "% tolerance limit." << endl;
        cout << "                NEAREST MATCH: Searching all components for closest frequency..." << endl;
        
        double best_err = 1e30;
        double best_R = 0, best_C = 0, best_L = 0;
        for (int i = 0; i < number_of_inductors; i++) {
            double tl = commercially_viable_inductors[i];
            if (tl <= 0) continue;
            for (int k = 0; k < number_of_capacitors; k++) {
                double tc = commercially_viable_capacitors[k];
                if (tc <= 0) continue;
                double actual_f = 1.0 / (2 * pi * sqrt(tl * tc));
                double freq_err = std::abs(actual_f - center_freq) / center_freq;
                if (freq_err < best_err) {
                    double ideal_R = Bandwidth * 2 * pi * tl;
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

        double actual_f0 = 1.0 / (2 * pi * sqrt(best_L * best_C));
        double actual_bw = best_R / (2 * pi * best_L);
        double actual_q = actual_f0 / actual_bw;
        double err_pct = std::abs(center_freq - actual_f0) / center_freq * 100.0;
        double actual_lower = sqrt(pow(actual_f0, 2) + pow(actual_bw / 2.0, 2)) - (actual_bw / 2.0);
        double actual_upper = sqrt(pow(actual_f0, 2) + pow(actual_bw / 2.0, 2)) + (actual_bw / 2.0);

        cout << "                --- NEAREST MATCH (Best Available) ---" << endl;
        cout << "                Inductor (L):  "; prefixer(best_L); cout << "H" << endl;
        cout << "                Capacitor (C): "; prefixer(best_C); cout << "F"; print_capacitor_code(best_C); cout << endl;
        cout << "                Resistor (Rs): "; prefixer(best_R); cout << "Ohm" << endl;
        cout << "                Type: " << resistor_market_name << endl;
        cout << "                -------------------------------------------" << endl;
        cout << "                Actual Center Freq: " << fixed << setprecision(2) << actual_f0 << " Hz (" << err_pct << "% Error)" << endl;
        cout << "                Actual Bandwidth: " << actual_bw << " Hz | Actual Q-Factor: " << actual_q << endl;
        cout << "                Actual Lower: " << actual_lower << " Hz | Actual Upper: " << actual_upper << " Hz" << endl;
        return;
    }

    // Sort using inline lambda
    sort(combos.begin(), combos.end(), [](const ComboBP& a, const ComboBP& b) {
        return a.error < b.error;
    });
    
    int print_count = min(4, (int)combos.size());
    for (int i = 0; i < print_count; i++) 
    {
        if (i == 0) cout << "                --- RECOMMENDED BEST SET ---" << endl;
        else cout << "                --- ALTERNATIVE " << i << " ---" << endl;
        
        // Actual EE Math
        double actual_f0 = 1.0 / (2 * pi * sqrt(combos[i].L * combos[i].C));
        double actual_bw = combos[i].R / (2 * pi * combos[i].L);
        double actual_q = actual_f0 / actual_bw;
        double err_pct = std::abs(center_freq - actual_f0) / center_freq * 100.0;
        
        double actual_lower = sqrt(pow(actual_f0, 2) + pow(actual_bw / 2.0, 2)) - (actual_bw / 2.0);
        double actual_upper = sqrt(pow(actual_f0, 2) + pow(actual_bw / 2.0, 2)) + (actual_bw / 2.0);

        cout << "                Resistor (Rs): "; prefixer(combos[i].R); cout << "Ω" << endl;
        cout << "                Type: " << resistor_market_name << endl;
        cout << "                Capacitor (C): "; prefixer(combos[i].C); cout << "F"; print_capacitor_code(combos[i].C); cout << endl;
        cout << "                Inductor (L):  "; prefixer(combos[i].L); cout << "H" << endl;
        cout << "                -------------------------------------------" << endl;
        cout << "                Actual Center Freq: " << fixed << setprecision(2) << actual_f0 << " Hz (" << err_pct << "% Error)" << endl;
        cout << "                Actual Bandwidth: " << actual_bw << " Hz | Actual Q-Factor: " << actual_q << endl;
        cout << "                Actual Lower: " << actual_lower << " Hz | Actual Upper: " << actual_upper << " Hz" << endl << endl;
    }
}