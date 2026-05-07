#ifndef PROFILE_STORE_H
#define PROFILE_STORE_H

#include "design_state.h"
#include <string>
#include <vector>
#include <ctime>

// ---------------------------------------------------------------------------
// SavedProfile — serializable snapshot of user filter settings
// ---------------------------------------------------------------------------
struct SavedProfile {
    std::string name;           // user-given name
    std::string filename;       // actual filename on disk (sanitized)

    // Serialized DesignState fields
    int    filter_type;
    double cutoff_frequency;
    double q_factor;
    int    bp_input_mode;
    float  slider_freq;
    float  slider_q;
    float  slider_bp_lower;
    float  slider_bp_upper;
    int    app_choice;
    float  tolerance_pct;

    // Metadata
    time_t save_time;
};

// Save current DesignState as a named profile (.srlc file in profiles/)
bool save_profile(const DesignState& state, const std::string& name);

// Load all saved profiles from the profiles/ directory (sorted newest-first)
std::vector<SavedProfile> load_all_profiles();

// Restore a saved profile into a live DesignState (sets needs_recalc = true)
void load_profile_into(const SavedProfile& profile, DesignState& state);

// Delete a saved profile by its filename
bool delete_profile(const std::string& filename);

// Check if a profile with the given name already exists on disk
bool profile_exists(const std::string& name);

#endif // PROFILE_STORE_H
