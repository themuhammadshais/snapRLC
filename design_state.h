#ifndef DESIGN_STATE_H
#define DESIGN_STATE_H

#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// FilterResult — one row of the BOM output (one R/C/L combination)
// ---------------------------------------------------------------------------
struct FilterResult {
    double R;
    double C;
    double L;           // 0 for HP/LP filters
    double error;       // cumulative component error (fraction)

    // Actual computed values
    double actual_freq;
    double actual_bw;   // band-pass only
    double actual_q;    // band-pass only
    double actual_lower;// band-pass only
    double actual_upper;// band-pass only

    bool   is_fallback; // true if from the "raw calculation" fallback path

    // Pre-formatted display strings (engineering notation)
    std::string r_display;   // e.g. "16.000 kΩ"
    std::string c_display;   // e.g. "10.000 nF"
    std::string l_display;   // e.g. "4.700 mH"
    std::string cap_code;    // e.g. "[Code: 103]"
    std::string label;       // "RECOMMENDED BEST SET" or "ALTERNATIVE 1" etc.

    // Error percentage for display
    double err_pct;
};

// ---------------------------------------------------------------------------
// ComponentImageInfo — for the clickable component-type popup system
// ---------------------------------------------------------------------------
struct ComponentImageInfo {
    const char* name;          // e.g. "Metal Film Resistor"
    const char* description;   // multi-line description
    const char* filename;      // e.g. "assets/components/metal_film_resistor.png"
    unsigned int texture_id;   // OpenGL texture (0 = not loaded)
    int  width, height;
    bool loaded;
};

// ---------------------------------------------------------------------------
// DesignState — all mutable GUI state in one place (replaces globals)
// ---------------------------------------------------------------------------
struct DesignState {
    // --- Filter type: 0=High-Pass, 1=Low-Pass, 2=Band-Pass ---
    int filter_type = 1;   // default Low-Pass

    // --- Frequencies (stored as double for math precision) ---
    double cutoff_frequency = 1000.0;   // Hz — also center freq for BP
    double q_factor         = 1.0;

    // Band-pass input mode: 0 = lower/upper freq, 1 = center freq + Q
    int bp_input_mode = 0;

    // Slider-friendly float versions (synced each frame)
    float slider_freq       = 1000.0f;
    float slider_q          = 1.0f;
    float slider_bp_lower   = 500.0f;
    float slider_bp_upper   = 2000.0f;

    // --- Application profile (0-based index) ---
    // 0 = Precision Audio, 1 = RF/Comms, 2 = Power Supply, 3 = General
    int  app_choice       = 0;
    bool strict_small_caps = true;

    // --- Tolerance ---
    float  tolerance_pct   = 10.0f;    // 1–20 %
    double math_tolerance = 0.10;    // tolerance_pct / 100

    // --- Component notes (set from profile) ---
    std::string resistor_market_name;
    std::string capacitor_note;
    std::string inductor_note;

    // --- Computed results ---
    std::vector<FilterResult> results;
    std::string topology_text;

    // --- Dirty flag: set when any input changes ---
    bool needs_recalc = true;

    // --- UI / Navigation State ---
    int   active_tab = 0;
    int   force_tab_switch = -1;
    bool  open_delete_popup = false;
    bool  profiles_dirty = true;
    char  save_name_buf[128] = "";
    char  profile_search_buf[64] = "";
    bool  show_save_popup = false;
    bool  show_overwrite_popup = false;
    float save_toast_timer = 0.0f;
    std::string toast_message;
    int   delete_confirm_idx = -1;
    bool  is_animating = false;

    // --- Window State ---
    int win_w = 1440, win_h = 900, win_x = 100, win_y = 100, win_max = 0;

    // --- Circuit diagram textures (user-provided) ---
    unsigned int circuit_tex_hp = 0;
    unsigned int circuit_tex_lp = 0;
    unsigned int circuit_tex_bp = 0;
    int circuit_w = 0, circuit_h = 0;
};

// Profile names (for ImGui::Combo)
static const char* PROFILE_NAMES[] = {
    "Precision Audio / Hi-Fi",
    "RF / Communications",
    "Power Supply / Heavy Filtering",
    "General Prototyping"
};

// Filter type names (for ImGui::RadioButton)
static const char* FILTER_NAMES[] = {
    "High-Pass",
    "Low-Pass",
    "Band-Pass"
};

#endif // DESIGN_STATE_H
