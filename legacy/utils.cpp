#include "utils.h"
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace std;

// Introducing Prefixes
void prefixer(double number)
{
    if (number == 0.0)
    {
        cout << fixed << setprecision(3) << 0.0 << " ";
        return;
    }

    struct Prefix { double scale; const char* symbol; };
    static const Prefix table[] = {
        {1e-24, "y"}, {1e-21, "z"}, {1e-18, "a"}, {1e-15, "f"},
        {1e-12, "p"}, {1e-9,  "n"}, {1e-6,  "u"}, {1e-3,  "m"},
        {1e0,   "" }, {1e3,   "k"}, {1e6,   "M"}, {1e9,   "G"},
        {1e12,  "T"}
    };

    double absval = abs(number);
    for (auto& p : table) {
        double scaled = absval / p.scale;
        if (scaled >= 0.9999 && scaled < 999.9999) {
            double result = number / p.scale;
            cout << fixed << setprecision(3) << result << " " << p.symbol;
            return;
        }
    }

    // Fallback: scientific notation
    cout << scientific << setprecision(3) << number << " ";
}

// Dynamically Generates the 3-Digit EIA Code for Capacitors <= 10uF
void print_capacitor_code(double test_capacitor)
{
    // Skip codes for capacitors smaller than 10pF
    if (test_capacitor < 10e-12) return;

    if (test_capacitor <= 10.01e-6 && test_capacitor > 0)
    {
        double pf = test_capacitor * 1e12;
        int multiplier = 0;
        
        while (pf >= 99.5) 
        {
            pf /= 10.0;
            multiplier++;
        }
        
        int sig_figs = round(pf);
        cout << " [Code: " << sig_figs << multiplier << "]";
    }
}