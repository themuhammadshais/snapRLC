#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <vector>
#include <string>

using namespace std;

// Constant(s)
extern const double pi;
// Unified Globals for Application Profiling
// (State now managed via DesignState in main.cpp)

// --- Legacy Globals (Used by files in legacy/ directory) ---
extern char menu;
extern int type_of_filter;
extern double cutoff_frequency;
extern double q_factor;
extern double bp_lower_freq;
extern double bp_upper_freq;
extern int app_choice;
extern bool strict_small_caps;
extern string resistor_market_name;
extern string capacitor;
extern string inductor;
extern double math_tolerance;

// Commercially Viable Capacitors (Expanded E6 Series) - MASTER ARRAY
extern const int number_of_capacitors;
extern double commercially_viable_capacitors[];

// --- CAPACITOR SUBSETS ---
extern vector<double> caps_pf;
extern vector<double> caps_nf;
extern vector<double> caps_uf;

// Commercially Viable Inductors (Expanded E6 Series) - MASTER ARRAY
extern const int number_of_inductors;
extern double commercially_viable_inductors[];

// --- INDUCTOR SUBSETS ---
extern vector<double> inds_uh;
extern vector<double> inds_mh;

// Commercially Viable Resistors (E24 Series) - MASTER ARRAY
extern const int number_of_resistors;
extern double commercially_viable_resistors[];

// --- RESISTOR SUBSETS (E24) ---
extern vector<double> res_ohm;
extern vector<double> res_kohm;
extern vector<double> res_mohm;

#endif