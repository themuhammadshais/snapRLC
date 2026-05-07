#include "constants.h"
#include <cmath>

// Constant(s)
const double pi = acos(-1.0);

// State is now managed via DesignState in main.cpp

// --- Legacy Globals (Used by files in legacy/ directory) ---
char menu = ' ';
int type_of_filter = 1;
double cutoff_frequency = 1000.0;
double q_factor = 1.0;
double bp_lower_freq = 0;
double bp_upper_freq = 0;
int app_choice = 1;
bool strict_small_caps = true;
string resistor_market_name = "";
string capacitor = "";
string inductor = "";
double math_tolerance = 0.10;

// Commercially Viable Capacitors (Expanded E6 Series) - MASTER ARRAY
const int number_of_capacitors = 27;
double commercially_viable_capacitors[number_of_capacitors] = {
    10e-12, 100e-12,
    1e-9, 10e-9, 100e-9,
    1e-6, 1.5e-6, 2.2e-6, 3.3e-6, 4.7e-6, 6.8e-6,
    10e-6, 15e-6, 22e-6, 33e-6, 47e-6, 68e-6,
    100e-6, 150e-6, 220e-6, 330e-6, 470e-6, 680e-6,
    1000e-6, 2200e-6, 4700e-6, 10000e-6
};

// --- CAPACITOR SUBSETS ---
vector<double> caps_pf = { 10e-12, 100e-12 };
vector<double> caps_nf = { 1e-9, 10e-9, 100e-9 };
vector<double> caps_uf = { 1e-6, 1.5e-6, 2.2e-6, 3.3e-6, 4.7e-6, 6.8e-6, 10e-6, 15e-6, 22e-6, 33e-6, 47e-6, 68e-6, 100e-6, 150e-6, 220e-6, 330e-6, 470e-6, 680e-6, 1000e-6, 2200e-6, 4700e-6, 10000e-6 };

// Commercially Viable Inductors (Expanded E6 Series) - MASTER ARRAY
const int number_of_inductors = 31;
double commercially_viable_inductors[number_of_inductors] = {
    1e-6, 1.5e-6, 2.2e-6, 3.3e-6, 4.7e-6, 6.8e-6,
    10e-6, 15e-6, 22e-6, 33e-6, 47e-6, 68e-6,
    100e-6, 150e-6, 220e-6, 330e-6, 470e-6, 680e-6,
    1e-3, 1.5e-3, 2.2e-3, 3.3e-3, 4.7e-3, 6.8e-3,
    10e-3, 15e-3, 22e-3, 33e-3, 47e-3, 68e-3,
    100e-3
};

// --- INDUCTOR SUBSETS ---
vector<double> inds_uh = { 1e-6, 1.5e-6, 2.2e-6, 3.3e-6, 4.7e-6, 6.8e-6, 10e-6, 15e-6, 22e-6, 33e-6, 47e-6, 68e-6, 100e-6, 150e-6, 220e-6, 330e-6, 470e-6, 680e-6 };
vector<double> inds_mh = { 1e-3, 1.5e-3, 2.2e-3, 3.3e-3, 4.7e-3, 6.8e-3, 10e-3, 15e-3, 22e-3, 33e-3, 47e-3, 68e-3, 100e-3 };

// Commercially Viable Resistors (E24 Series) - MASTER ARRAY
const int number_of_resistors = 121;
double commercially_viable_resistors[number_of_resistors] = {
    10, 11, 12, 13, 15, 16, 18, 20, 22, 24, 27, 30, 33, 36, 39, 43, 47, 51, 56, 62, 68, 75, 82, 91,
    100, 110, 120, 130, 150, 160, 180, 200, 220, 240, 270, 300, 330, 360, 390, 430, 470, 510, 560, 620, 680, 750, 820, 910,
    1000, 1100, 1200, 1300, 1500, 1600, 1800, 2000, 2200, 2400, 2700, 3000, 3300, 3600, 3900, 4300, 4700, 5100, 5600, 6200, 6800, 7500, 8200, 9100,
    10000, 11000, 12000, 13000, 15000, 16000, 18000, 20000, 22000, 24000, 27000, 30000, 33000, 36000, 39000, 43000, 47000, 51000, 56000, 62000, 68000, 75000, 82000, 91000,
    100000, 110000, 120000, 130000, 150000, 160000, 180000, 200000, 220000, 240000, 270000, 300000, 330000, 360000, 390000, 430000, 470000, 510000, 560000, 620000, 680000, 750000, 820000, 910000,
    1000000
};

// --- RESISTOR SUBSETS (E24) ---
vector<double> res_ohm  = { 10, 11, 12, 13, 15, 16, 18, 20, 22, 24, 27, 30, 33, 36, 39, 43, 47, 51, 56, 62, 68, 75, 82, 91, 100, 110, 120, 130, 150, 160, 180, 200, 220, 240, 270, 300, 330, 360, 390, 430, 470, 510, 560, 620, 680, 750, 820, 910 };
vector<double> res_kohm = { 1000, 1100, 1200, 1300, 1500, 1600, 1800, 2000, 2200, 2400, 2700, 3000, 3300, 3600, 3900, 4300, 4700, 5100, 5600, 6200, 6800, 7500, 8200, 9100, 10000, 11000, 12000, 13000, 15000, 16000, 18000, 20000, 22000, 24000, 27000, 30000, 33000, 36000, 39000, 43000, 47000, 51000, 56000, 62000, 68000, 75000, 82000, 91000 };
vector<double> res_mohm = { 100000, 110000, 120000, 130000, 150000, 160000, 180000, 200000, 220000, 240000, 270000, 300000, 330000, 360000, 390000, 430000, 470000, 510000, 560000, 620000, 680000, 750000, 820000, 910000, 1000000 };