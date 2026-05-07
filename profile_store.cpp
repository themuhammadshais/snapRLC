#include "profile_store.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <windows.h>

static const char* PROFILES_DIR = "profiles";

// ---------------------------------------------------------------------------
// Sanitize a user-given name into a safe filename (no extension)
// ---------------------------------------------------------------------------
static std::string sanitize_filename(const std::string& name)
{
    std::string result;
    for (char c : name) {
        if (std::isalnum((unsigned char)c) || c == '_' || c == '-')
            result += c;
        else if (c == ' ')
            result += '_';
        // skip everything else
    }
    if (result.empty()) result = "unnamed";
    if (result.length() > 60) result = result.substr(0, 60);
    return result;
}

// ---------------------------------------------------------------------------
// Save
// ---------------------------------------------------------------------------
bool save_profile(const DesignState& state, const std::string& name)
{
    CreateDirectoryA(PROFILES_DIR, NULL);

    std::string filepath = std::string(PROFILES_DIR) + "\\" + sanitize_filename(name) + ".srlc";

    std::ofstream ofs(filepath);
    if (!ofs.is_open()) return false;

    ofs << "name=" << name << "\n";
    ofs << "filter_type=" << state.filter_type << "\n";
    ofs << "cutoff_frequency=" << std::fixed << state.cutoff_frequency << "\n";
    ofs << "q_factor=" << std::fixed << state.q_factor << "\n";
    ofs << "bp_input_mode=" << state.bp_input_mode << "\n";
    ofs << "slider_freq=" << std::fixed << state.slider_freq << "\n";
    ofs << "slider_q=" << std::fixed << state.slider_q << "\n";
    ofs << "slider_bp_lower=" << std::fixed << state.slider_bp_lower << "\n";
    ofs << "slider_bp_upper=" << std::fixed << state.slider_bp_upper << "\n";
    ofs << "app_choice=" << state.app_choice << "\n";
    ofs << "tolerance_pct=" << std::fixed << state.tolerance_pct << "\n";
    ofs << "save_time=" << time(nullptr) << "\n";

    ofs.close();
    return true;
}

// ---------------------------------------------------------------------------
// Load all profiles
// ---------------------------------------------------------------------------
std::vector<SavedProfile> load_all_profiles()
{
    std::vector<SavedProfile> profiles;

    std::string search_path = std::string(PROFILES_DIR) + "\\*.srlc";
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(search_path.c_str(), &fd);

    if (hFind == INVALID_HANDLE_VALUE) return profiles;

    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

        std::string filepath = std::string(PROFILES_DIR) + "\\" + fd.cFileName;
        std::ifstream ifs(filepath);
        if (!ifs.is_open()) continue;

        SavedProfile prof;
        prof.filename        = fd.cFileName;
        prof.save_time       = 0;
        prof.filter_type     = 1;
        prof.cutoff_frequency = 1000.0;
        prof.q_factor        = 1.0;
        prof.bp_input_mode   = 0;
        prof.slider_freq     = 1000.0f;
        prof.slider_q        = 1.0f;
        prof.slider_bp_lower = 500.0f;
        prof.slider_bp_upper = 2000.0f;
        prof.app_choice      = 0;
        prof.tolerance_pct   = 10.0f;

        std::string line;
        while (std::getline(ifs, line)) {
            // Strip trailing \r if present
            if (!line.empty() && line.back() == '\r') line.pop_back();

            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);

            try {
                if      (key == "name")              prof.name = val;
                else if (key == "filter_type")       prof.filter_type = std::stoi(val);
                else if (key == "cutoff_frequency")  prof.cutoff_frequency = std::stod(val);
                else if (key == "q_factor")          prof.q_factor = std::stod(val);
                else if (key == "bp_input_mode")     prof.bp_input_mode = std::stoi(val);
                else if (key == "slider_freq")       prof.slider_freq = std::stof(val);
                else if (key == "slider_q")          prof.slider_q = std::stof(val);
                else if (key == "slider_bp_lower")   prof.slider_bp_lower = std::stof(val);
                else if (key == "slider_bp_upper")   prof.slider_bp_upper = std::stof(val);
                else if (key == "app_choice")        prof.app_choice = std::stoi(val);
                else if (key == "tolerance_pct")     prof.tolerance_pct = std::stof(val);
                else if (key == "save_time")         prof.save_time = (time_t)std::stoll(val);
            } catch (...) {
                // Skip malformed values, keep defaults
            }
        }

        if (prof.name.empty()) prof.name = fd.cFileName;
        profiles.push_back(prof);

    } while (FindNextFileA(hFind, &fd));

    FindClose(hFind);

    // Sort newest-first
    std::sort(profiles.begin(), profiles.end(), [](const SavedProfile& a, const SavedProfile& b) {
        return a.save_time > b.save_time;
    });

    return profiles;
}

// ---------------------------------------------------------------------------
// Load into state
// ---------------------------------------------------------------------------
void load_profile_into(const SavedProfile& profile, DesignState& state)
{
    state.filter_type      = profile.filter_type;
    state.cutoff_frequency = profile.cutoff_frequency;
    state.q_factor         = profile.q_factor;
    state.bp_input_mode    = profile.bp_input_mode;
    state.slider_freq      = profile.slider_freq;
    state.slider_q         = profile.slider_q;
    state.slider_bp_lower  = profile.slider_bp_lower;
    state.slider_bp_upper  = profile.slider_bp_upper;
    state.app_choice       = profile.app_choice;
    state.tolerance_pct    = profile.tolerance_pct;
    state.math_tolerance   = profile.tolerance_pct / 100.0;
    state.needs_recalc     = true;
}

// ---------------------------------------------------------------------------
// Delete
// ---------------------------------------------------------------------------
bool delete_profile(const std::string& filename)
{
    std::string filepath = std::string(PROFILES_DIR) + "\\" + filename;
    return DeleteFileA(filepath.c_str()) != 0;
}

// ---------------------------------------------------------------------------
// Existence check
// ---------------------------------------------------------------------------
bool profile_exists(const std::string& name)
{
    std::string filepath = std::string(PROFILES_DIR) + "\\" + sanitize_filename(name) + ".srlc";
    DWORD attrs = GetFileAttributesA(filepath.c_str());
    return (attrs != INVALID_FILE_ATTRIBUTES);
}
