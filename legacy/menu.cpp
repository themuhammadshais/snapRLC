#include "menu.h"
#include "constants.h"
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace std;

void main_menu()
{
    cout << "                ====================================================================" << endl;
    cout << "                ||                                                                ||" << endl;
    cout << "                ||                      SPICE for Filter Design                   ||" << endl;
    cout << "                ||                                                       v 0.0.0.1||" << endl;
    cout << "                ====================================================================" << endl << endl << endl;
    cout << "                             Welcome to our indigenous SPICE software!" << endl;
    cout << "                                 If you want to continue, PRESS A" << endl;
    cout << "                               If you want to exit, PRESS ANY other Key" << endl << endl;
    cout << "                                                 >> ";
    cin >> menu;
}


// Choosing The Type of Filter
void choosing_the_filter()
{
    cout << "                -------------------------------------------------------------------" << endl;
    cout << "                                           Type of Filter" << endl;
    cout << "                -------------------------------------------------------------------" << endl;
    cout << "                Choose the type of Filter you want to Design:" << endl;
    cout << "                               Enter 1, 2 or 3." << endl;
    cout << "                1. High-Pass Filter" << endl;
    cout << "                2. Low-Pass Filter" << endl;
    cout << "                3. Band-Pass Filter" << endl;
    cout << "                                                 >> ";
    cin >> type_of_filter;
}


// Function for Entering Frequencies dynamically based on Filter Type
void entering_validating_frequencies()
{
    if (type_of_filter == 1 || type_of_filter == 2)
    {
        int identifier = 1;
        while (identifier == 1)
        {
            cout << "                -------------------------------------------------------------------" << endl;
            cout << "                                           Cutoff Frequency" << endl;
            cout << "                -------------------------------------------------------------------" << endl << endl;
            cout << "                Enter the Cutoff Frequency:        Hz ";
            cout << "\r";
            cout << "                Enter the Cutoff Frequency: ";
            cin >> cutoff_frequency;

            if (cutoff_frequency > 0)
            {
                cout << "                The Frequency is Legitimate. You may proceed." << endl;
                identifier = 0;
            }
            else
            {
                cout << "                ERROR!" << endl;
                cout << "                Frequency is not valid." << endl << endl;
                identifier = 1;
            }
        }
    }
    else if (type_of_filter == 3)
    {
        int identifier = 1;
        while (identifier == 1)
        {
            cout << "                -------------------------------------------------------------------" << endl;
            cout << "                                       Band-Pass Parameters" << endl;
            cout << "                -------------------------------------------------------------------" << endl;
            cout << "                How would you like to define your Band-Pass Filter?" << endl;
            cout << "                PRESS 1 to enter Lower and Upper Frequencies" << endl;
            cout << "                PRESS 2 to enter Center Frequency and Sharpness (Q-Factor)" << endl;
            cout << "                                                 >> ";
            int bp_choice;
            cin >> bp_choice;

            if (bp_choice == 1)
            {
                cout << "                Enter Lower Frequency (Hz): ";
                cin >> bp_lower_freq;
                cout << "                Enter Upper Frequency (Hz): ";
                cin >> bp_upper_freq;

                if (bp_lower_freq > 0 && bp_upper_freq > bp_lower_freq)
                {
                    cutoff_frequency = sqrt(bp_lower_freq * bp_upper_freq); // Center Frequency
                    double Bandwidth = bp_upper_freq - bp_lower_freq;
                    q_factor = cutoff_frequency / Bandwidth;
                    
                    cout << "                Calculated Center Frequency: " << fixed << setprecision(2) << cutoff_frequency << " Hz" << endl;
                    cout << "                Calculated Q-Factor: " << fixed << setprecision(3) << q_factor << endl;
                    identifier = 0;
                }
                else
                {
                    cout << "                ERROR! Invalid frequencies. Upper must be greater than Lower." << endl << endl;
                }
            }
            else if (bp_choice == 2)
            {
                cout << "                Enter Center Frequency (Hz): ";
                cin >> cutoff_frequency;
                cout << "                Enter Sharpness (Q-Factor) (e.g., 0.707 to 10): ";
                cin >> q_factor;

                if (cutoff_frequency > 0 && q_factor > 0)
                {
                    double Bandwidth = cutoff_frequency / q_factor;
                    bp_upper_freq = sqrt(pow(cutoff_frequency, 2) + pow(Bandwidth / 2.0, 2)) + (Bandwidth / 2.0);
                    bp_lower_freq = sqrt(pow(cutoff_frequency, 2) + pow(Bandwidth / 2.0, 2)) - (Bandwidth / 2.0);

                    cout << "                Calculated Lower Frequency: " << fixed << setprecision(2) << bp_lower_freq << " Hz" << endl;
                    cout << "                Calculated Upper Frequency: " << fixed << setprecision(2) << bp_upper_freq << " Hz" << endl;
                    identifier = 0;
                }
                else
                {
                    cout << "                ERROR! Invalid inputs. Must be greater than 0." << endl << endl;
                }
            }
            else
            {
                cout << "                ERROR! Please select 1 or 2." << endl << endl;
            }
        }
    }
}


void select_application_profile()
{
    int continuity = 1;
    do {
        cout << "                -------------------------------------------------------------------" << endl;
        cout << "                                 Application & Component Profile" << endl;
        cout << "                -------------------------------------------------------------------" << endl;
        cout << "                Select the primary physical application for this filter:" << endl << endl;
        cout << "                PRESS 1 for Precision Audio / Hi-Fi Signal Processing" << endl;
        cout << "                PRESS 2 for RF (Radio Frequency) / Communications" << endl;
        cout << "                PRESS 3 for Power Supply Ripple / Subwoofer Baffle / Heavy Filtering" << endl;
        cout << "                PRESS 4 for General Prototyping / Arduino Logic Signals" << endl;
        cout << "                                                 >> ";
        cin >> app_choice;

        if (app_choice == 1)
        {
            strict_small_caps = true; 
            resistor_market_name = "Metal Film (Usually a blue body, 1/4 Watt, low noise)";
            capacitor = "                >> CAPACITOR: Polypropylene (PP) Film, Mica, or COG/NP0 Ceramic.\n                NOTE: Electrolytics degrade audio signals and are avoided in this tier.";
            continuity = 0;
        }
        else if (app_choice == 2)
        {
            strict_small_caps = true; 
            resistor_market_name = "Metal Film or Carbon Film (Low parasitic inductance)";
            capacitor = "                >> CAPACITOR: COG/NP0 Ceramic or Silver Mica.\n                NOTE: High thermal stability is required for RF.";
            continuity = 0;
        }
        else if (app_choice == 3)
        {
            strict_small_caps = false; 
            resistor_market_name = "Wirewound or Cement (High wattage: 5W-10W+ depending on load)";
            capacitor = "                >> CAPACITOR: Electrolytic, Tantalum, or large Polyester Film.\n                NOTE: Polarized capacitors are okay for DC-biased ripple filtering.";
            continuity = 0;
        }
        else if (app_choice == 4)
        {
            strict_small_caps = false; 
            resistor_market_name = "Carbon Film (Usually a beige/tan body, 1/4 Watt)";
            capacitor = "                >> CAPACITOR: X7R Ceramic or standard Electrolytic.\n                Good for general signal processing and prototyping.";
            continuity = 0;
        }
        else
        {
            cout << "               >> Invalid Option, TRY AGAIN!" << endl;
        }
    } while (continuity == 1);
}


void select_tolerance_headroom()
{
    int continuity = 1;
    do {
        cout << "                -------------------------------------------------------------------" << endl;
        cout << "                                      Tolerance Headroom" << endl;
        cout << "                -------------------------------------------------------------------" << endl;
        cout << "                Enter your acceptable Math Tolerance as a percentage." << endl;
        cout << "                (e.g., enter '1' for tight precision, '5' for standard, '20' for sloppy): ";
        double user_tol;
        cin >> user_tol;

        if (user_tol > 0 && user_tol <= 100) {
            math_tolerance = user_tol / 100.0;
            continuity = 0;
        } else {
            cout << "                >> Invalid percentage. Enter a positive number." << endl;
        }
    } while(continuity == 1);
}


void select_inductor_environment()
{
    char ind_options;
    int continuity = 1;
    do {
        cout << "                -------------------------------------------------------------------" << endl;
        cout << "                                  Inductor Environment Profile" << endl;
        cout << "                -------------------------------------------------------------------" << endl;
        cout << "                What kind of current/environment will the inductor face?" << endl << endl;
        cout << "                PRESS A for Low-Level Signals (mA)" << endl;
        cout << "                PRESS B for High Current / Power Output" << endl;
        cout << "                PRESS C for Sensitive Radio / RF Environment" << endl;
        cout << "                                                 >> ";
        cin >> ind_options;

        if (ind_options == 'A' || ind_options == 'a')
        {
            inductor = "                >> INDUCTOR: Ferrite Core Inductor. Provides high inductance in a tiny package.";
            continuity = 0;
        }
        else if (ind_options == 'B' || ind_options == 'b')
        {
            inductor = "                >> INDUCTOR: Air Core or Iron Powder Core. Won't saturate under heavy load.";
            continuity = 0;
        }
        else if (ind_options == 'C' || ind_options == 'c')
        {
            inductor = "                >> INDUCTOR: Air Core or Shielded Inductor. Air core prevents saturation and core losses at RF frequencies.";
            continuity = 0;
        }
        else
        {
            cout << "                >> Invalid Option, TRY AGAIN!" << endl;
        }
    } while (continuity == 1);
}