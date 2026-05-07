#define STB_IMAGE_IMPLEMENTATION
#include "lib/stb_image.h"

#include <iostream>
#include <iomanip>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include <windows.h>

#include "constants.h"
#include "design_state.h"
#include "math_engine.h"
#include "profile_store.h"

#include "imgui.h"
#include "imgui_internal.h"
#include "implot.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

using namespace std;

DesignState g_state;
std::vector<SavedProfile> g_saved_list;    // Cached list of profiles

// --- Smooth Transition Target ---
DesignState g_target_state;                // target state for smooth transitions

// Helper to load texture from file
bool LoadTextureFromFile(const char* filename, GLuint* out_texture, int* out_width, int* out_height)
{
    int image_width = 0;
    int image_height = 0;
    unsigned char* image_data = stbi_load(filename, &image_width, &image_height, NULL, 4);
    if (image_data == NULL) return false;

    GLuint image_texture;
    glGenTextures(1, &image_texture);
    glBindTexture(GL_TEXTURE_2D, image_texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Upload pixels into texture
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image_width, image_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image_data);
    stbi_image_free(image_data);

    *out_texture = image_texture;
    *out_width = image_width;
    *out_height = image_height;

    return true;
}

// Component Images Array
ComponentImageInfo g_comp_images[] = {
    {"Metal Film", "Metal Film Resistor:\nLow Noise / High Precision", "assets/components/metal_film_resistor.png", 0, 0, 0, false},
    {"Carbon Film", "Carbon Film Resistor:\nGeneral Purpose", "assets/components/carbon_film_resistor.png", 0, 0, 0, false},
    {"Wirewound", "Wirewound Resistor:\nHigh Power", "assets/components/wirewound_resistor.png", 0, 0, 0, false},
    {"Electrolytic", "Electrolytic Capacitor:\nHigh Capacitance / Polarized", "assets/components/electrolytic_capacitor.png", 0, 0, 0, false},
    {"Polypropylene", "Film Capacitor:\nLow Distortion / Audio Grade", "assets/components/film_capacitor.png", 0, 0, 0, false},
    {"Ceramic", "Ceramic Capacitor:\nRF Applications / Stable", "assets/components/ceramic_capacitor.png", 0, 0, 0, false},
    {"Ferrite Core", "Ferrite Core Inductor:\nCompact / High Inductance", "assets/components/ferrite_inductor.png", 0, 0, 0, false},
    {"Air Core", "Air Core Inductor:\nNo Saturation / RF", "assets/components/air_core_inductor.png", 0, 0, 0, false}
};

ComponentImageInfo g_circuit_images[] = {
    {"High-Pass Circuit", "CR High-Pass topology", "assets/circuits/high_pass.png", 0, 0, 0, false},
    {"Low-Pass Circuit", "RC Low-Pass topology", "assets/circuits/low_pass.png", 0, 0, 0, false},
    {"Band-Pass Circuit", "RLC Band-Pass topology", "assets/circuits/band_pass.png", 0, 0, 0, false}
};

ComponentImageInfo g_delete_icon_info = {"Delete Icon", "", "assets/delete.png", 0, 0, 0, false};

void LoadComponentImages() {
    for (int i = 0; i < 8; ++i) {
        if (!g_comp_images[i].loaded) {
            bool ret = LoadTextureFromFile(g_comp_images[i].filename, &g_comp_images[i].texture_id, &g_comp_images[i].width, &g_comp_images[i].height);
            g_comp_images[i].loaded = ret;
        }
    }
    for (int i = 0; i < 3; ++i) {
        if (!g_circuit_images[i].loaded) {
            bool ret = LoadTextureFromFile(g_circuit_images[i].filename, &g_circuit_images[i].texture_id, &g_circuit_images[i].width, &g_circuit_images[i].height);
            g_circuit_images[i].loaded = ret;
        }
    }
    if (!g_delete_icon_info.loaded) {
        bool ret = LoadTextureFromFile(g_delete_icon_info.filename, &g_delete_icon_info.texture_id, &g_delete_icon_info.width, &g_delete_icon_info.height);
        g_delete_icon_info.loaded = ret;
    }
}


void ApplyDarkTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    style.ScrollbarRounding = 0.0f;
    style.ScrollbarSize = 10.0f;
    style.GrabMinSize = 12.0f;
    style.FramePadding = ImVec2(4.0f, 4.50f);
    style.PopupRounding = 6.0f;
    style.WindowRounding = 6.0f;
    style.ChildRounding = 0.0f;
    style.FrameRounding = 0.0f;
    style.TabRounding = 0.0f;
    colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.12f, 0.85f); 
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.05f, 0.08f, 0.3f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.3f, 0.3f, 0.4f, 0.5f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.4f, 0.4f, 0.5f, 0.7f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.5f, 0.5f, 0.6f, 0.9f);

    colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.10f, 0.18f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.13f, 0.24f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.06f, 0.20f, 0.38f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.12f, 0.28f, 0.49f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.09f, 0.23f, 0.44f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.06f, 0.20f, 0.38f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.06f, 0.20f, 0.38f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.91f, 0.27f, 0.38f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.91f, 0.27f, 0.38f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.35f, 0.46f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.91f, 0.27f, 0.38f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 0.55f, 0.62f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.82f, 0.18f, 0.29f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.06f, 0.20f, 0.38f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.12f, 0.28f, 0.49f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.09f, 0.23f, 0.44f, 1.00f);
    colors[ImGuiCol_Text] = ImVec4(0.92f, 0.92f, 0.92f, 1.00f);
    colors[ImGuiCol_Border] = ImVec4(0.16f, 0.16f, 0.29f, 1.00f);
}

int FreqFormatter(double value, char* buff, int size, void* user_data) {
    if (std::abs(value - 0.01) < 0.0001) { buff[0] = '\0'; return 0; }
    if (value >= 1e9) return snprintf(buff, size, "%g G", value / 1e9);
    if (value >= 1e6) return snprintf(buff, size, "%g M", value / 1e6);
    if (value >= 1e3) return snprintf(buff, size, "%g k", value / 1e3);
    return snprintf(buff, size, "%g", value);
}

// --- Minimalist Window Persistence ---
static void* Win_Read(ImGuiContext*, ImGuiSettingsHandler*, const char* n) { return (void*)(strcmp(n, "State") == 0); }
static void  Win_Line(ImGuiContext*, ImGuiSettingsHandler*, void*, const char* l) {
    if (sscanf(l, "Pos=%d,%d", &g_state.win_x, &g_state.win_y) == 2);
    if (sscanf(l, "Size=%d,%d", &g_state.win_w, &g_state.win_h) == 2);
    if (sscanf(l, "Max=%d", &g_state.win_max) == 1);
}
static void  Win_Write(ImGuiContext*, ImGuiSettingsHandler* h, ImGuiTextBuffer* b) {
    b->appendf("[%s][State]\nPos=%d,%d\nSize=%d,%d\nMax=%d\n\n", h->TypeName, g_state.win_x, g_state.win_y, g_state.win_w, g_state.win_h, g_state.win_max);
}

int main()
{
    if (!glfwInit()) return 1;

    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(1440, 900, "Snap RLC", NULL, NULL);
    if (!window) return 1;
    
    // Set window icon from resource (with high-quality size selection)
    HWND hwnd = glfwGetWin32Window(window);
    HICON hIconSmall = (HICON)LoadImage(GetModuleHandle(NULL), MAKEINTRESOURCE(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    HICON hIconBig = (HICON)LoadImage(GetModuleHandle(NULL), MAKEINTRESOURCE(101), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    
    if (hIconSmall) SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIconSmall);
    if (hIconBig) SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIconBig);

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    
    ImGuiIO& io = ImGui::GetIO();
    io.FontGlobalScale = 1.3f; // Increase font size globally

    // Register minimalist settings handler
    ImGuiSettingsHandler h;
    h.TypeName = "MainWindow"; h.TypeHash = ImHashStr("MainWindow");
    h.ReadOpenFn = Win_Read; h.ReadLineFn = Win_Line; h.WriteAllFn = Win_Write;
    ImGui::GetCurrentContext()->SettingsHandlers.push_back(h);

    ImGui::LoadIniSettingsFromDisk(io.IniFilename);
    glfwSetWindowPos(window, g_state.win_x, g_state.win_y);
    glfwSetWindowSize(window, g_state.win_w, g_state.win_h);
    if (g_state.win_max) glfwMaximizeWindow(window);
    glfwShowWindow(window);
    
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    ApplyDarkTheme();
    LoadComponentImages();

    // Default init
    apply_profile(g_state);
    g_state.needs_recalc = true;

    // Arrays for graph
    const int NUM_POINTS = 1000;
    double graph_freqs[NUM_POINTS];
    double graph_mags[NUM_POINTS];

    int current_img_idx_to_show = -1;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        
        // === SMOOTH TRANSITION ANIMATION ===
        if (g_state.is_animating) {
            float dt = io.DeltaTime;
            float speed = 10.0f; 
            float lerp_factor = 1.0f - std::exp(-speed * dt);
            
            auto lerp_f = [&](float& curr, float target) {
                if (std::abs(curr - target) < 0.0001f * (target + 1.0f)) {
                    curr = target; return true;
                }
                curr += (target - curr) * lerp_factor;
                return false;
            };

            bool done = true;
            done &= lerp_f(g_state.slider_freq, g_target_state.slider_freq);
            done &= lerp_f(g_state.slider_q, g_target_state.slider_q);
            done &= lerp_f(g_state.tolerance_pct, g_target_state.tolerance_pct);
            done &= lerp_f(g_state.slider_bp_lower, g_target_state.slider_bp_lower);
            done &= lerp_f(g_state.slider_bp_upper, g_target_state.slider_bp_upper);
            
            g_state.math_tolerance = (double)g_state.tolerance_pct / 100.0;
            g_state.needs_recalc = true;
            if (done) g_state.is_animating = false;
        }

        // Recalculate
        static int last_app_choice = -1;
        if (g_state.needs_recalc) {
            if (g_state.app_choice != last_app_choice) {
                apply_profile(g_state);
                last_app_choice = g_state.app_choice;
            }
            if (g_state.filter_type == 0 || g_state.filter_type == 1) {
                g_state.cutoff_frequency = g_state.slider_freq;
                g_state.results = compute_hi_low_pass(g_state);
            } else {
                if (g_state.bp_input_mode == 0) {
                    // Lower/Upper
                    double bw = g_state.slider_bp_upper - g_state.slider_bp_lower;
                    if (bw <= 0) bw = 1;
                    g_state.cutoff_frequency = sqrt(g_state.slider_bp_lower * (double)g_state.slider_bp_upper);
                    g_state.q_factor = g_state.cutoff_frequency / bw;
                } else {
                    g_state.cutoff_frequency = g_state.slider_freq;
                    g_state.q_factor = g_state.slider_q;
                }
                g_state.results = compute_band_pass(g_state);
            }
            g_state.topology_text = get_topology_text(g_state.filter_type);
            
            generate_frequency_response(g_state.filter_type, g_state.cutoff_frequency, g_state.q_factor, graph_freqs, graph_mags, NUM_POINTS, 0.01, 100e6);
            g_state.needs_recalc = false;
        }

        // Sync window state for ImGui's auto-save
        if (!glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
            g_state.win_max = glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
            if (!g_state.win_max) {
                glfwGetWindowSize(window, &g_state.win_w, &g_state.win_h);
                glfwGetWindowPos(window, &g_state.win_x, &g_state.win_y);
            }
        }
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        int w, h;
        glfwGetWindowSize(window, &w, &h);
        ImGui::SetNextWindowSize(ImVec2((float)w, (float)h));
        
        ImGui::Begin("Dashboard", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);

        // === TAB BAR ===
        if (ImGui::BeginTabBar("MainTabs", ImGuiTabBarFlags_None)) {
            ImGuiTabItemFlags d_flags = (g_state.force_tab_switch == 0) ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem("Filter Calculator", nullptr, d_flags)) {
                g_state.active_tab = 0;
                ImGui::EndTabItem();
            }
            ImGuiTabItemFlags p_flags = (g_state.force_tab_switch == 1) ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem("Saved Profiles", nullptr, p_flags)) {
                if (g_state.active_tab != 1) g_state.profiles_dirty = true;
                g_state.active_tab = 1;
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
            g_state.force_tab_switch = -1;
        }

        if (g_state.active_tab == 0) {
        // === DESIGNER TAB ===

        float total_w = ImGui::GetContentRegionAvail().x;
        float total_h = ImGui::GetContentRegionAvail().y;

        float left_w = total_w * 0.67f - 8.0f;
        float right_w = total_w * 0.33f - 8.0f;

        float controls_h = 333.0f;
        float graph_h = total_h - controls_h - 8.0f;

        float circuit_h = total_h * 0.35f;
        float bom_h = total_h - circuit_h - 8.0f;

        ImGui::BeginChild("LeftColumn", ImVec2(left_w, total_h), false);

        // --- Quadrant 1: Plot ---
        ImGui::BeginChild("Q1", ImVec2(left_w, graph_h), true);
        ImGui::Text("AC Analysis (Frequency Response)");
        if (ImPlot::BeginPlot("##AC_Plot", ImVec2(-1, -1))) {
            ImPlot::SetupAxes("Frequency (Hz)", "Magnitude (dB)");
            ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Log10);
            ImPlot::SetupAxisFormat(ImAxis_X1, FreqFormatter);
            ImPlot::SetupAxesLimits(0.01, 100e6, -60, 5, ImPlotCond_Always);
            ImPlot::PlotLine("Transfer Function", graph_freqs, graph_mags, NUM_POINTS, ImPlotSpec(ImPlotProp_LineColor, ImVec4(0.0f, 1.0f, 1.0f, 1.0f), ImPlotProp_LineWeight, 2.0f));
            
            double line_x = g_state.cutoff_frequency;
            if (ImPlot::DragLineX(0, &line_x, ImVec4(1, 0, 0, 1), 1.0f, ImPlotDragToolFlags_None)) {
                if (g_state.filter_type == 2 && g_state.bp_input_mode == 0) {
                    // Update lower/upper proportionally to maintain Q factor
                    double scale = line_x / g_state.cutoff_frequency;
                    g_state.slider_bp_lower *= (float)scale;
                    g_state.slider_bp_upper *= (float)scale;
                }
                g_state.slider_freq = (float)line_x;
                g_state.cutoff_frequency = line_x;
                g_state.needs_recalc = true;
            }
            
            ImPlot::EndPlot();
        }
        ImGui::EndChild();

        // --- Quadrant 3: Controls ---
        ImGui::BeginChild("Q3", ImVec2(left_w, controls_h), true);
        ImGui::Spacing(); 
        
        float q3_start_y = ImGui::GetCursorPosY();
        
        ImGui::SetWindowFontScale(1.1f);
        ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "Filter Configuration");
        ImGui::SetWindowFontScale(1.0f);
        
        // Position Save button on far right, lifted to avoid touching the line
        ImGui::SameLine();
        float q3_width = ImGui::GetContentRegionAvail().x + ImGui::GetCursorPosX();
        ImGui::SetCursorPosX(q3_width - 185.0f); 
        
        // Lifted and slightly rounded
        ImGui::SetCursorPosY(q3_start_y - 7.0f); 
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
        ImGui::SetWindowFontScale(1.0f); 
        if (ImGui::Button("Save Configuration", ImVec2(175, 26))) { 
            g_state.save_name_buf[0] = '\0';
            g_state.show_save_popup = true;
        }
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleVar();
        
        // Move separator closer to text for the "resting" look
        ImGui::SetCursorPosY(q3_start_y + 25.0f);
        ImGui::Separator();
        
        if (ImGui::RadioButton("High-Pass", &g_state.filter_type, 0)) g_state.needs_recalc = true; ImGui::SameLine();
        if (ImGui::RadioButton("Low-Pass", &g_state.filter_type, 1)) g_state.needs_recalc = true; ImGui::SameLine();
        if (ImGui::RadioButton("Band-Pass", &g_state.filter_type, 2)) g_state.needs_recalc = true;

        ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

        ImGui::SetWindowFontScale(1.1f);
        ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "Filter Application");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Separator();
        ImGui::SetNextItemWidth(470); // Match slider + input width
        if (ImGui::Combo("##Profile", &g_state.app_choice, PROFILE_NAMES, 4)) g_state.needs_recalc = true;

        ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

        ImGui::SetWindowFontScale(1.1f);
        ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "Filter Specs");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Separator();
        
        float sl_w = left_w * 0.5f;
        float inp_w = left_w * 0.1f;
        
        if (g_state.filter_type == 2) {
            if (ImGui::RadioButton("Use Lower/Upper Frequencies", &g_state.bp_input_mode, 0)) g_state.needs_recalc = true;
            ImGui::SameLine();
            if (ImGui::RadioButton("Use Center & Q-Factor", &g_state.bp_input_mode, 1)) g_state.needs_recalc = true;
            
            if (g_state.bp_input_mode == 0) {
                ImGui::SetNextItemWidth(sl_w);
                bool ch_l = ImGui::SliderFloat("##l_sl", &g_state.slider_bp_lower, 0.001f, 100e6f, "%.1f", ImGuiSliderFlags_Logarithmic);
                ImGui::SameLine(); ImGui::SetNextItemWidth(inp_w);
                ch_l |= ImGui::InputFloat("Lower Freq. (Hz)", &g_state.slider_bp_lower, 0, 0, "%.1f");
                if (ch_l) { if (g_state.slider_bp_lower < 0.001) g_state.slider_bp_lower = 0.001; g_state.needs_recalc = true; }
                
                ImGui::SetNextItemWidth(sl_w);
                bool ch_u = ImGui::SliderFloat("##u_sl", &g_state.slider_bp_upper, 0.002f, 100e6f, "%.1f", ImGuiSliderFlags_Logarithmic);
                ImGui::SameLine(); ImGui::SetNextItemWidth(inp_w);
                ch_u |= ImGui::InputFloat("Upper Freq. (Hz)", &g_state.slider_bp_upper, 0, 0, "%.1f");
                if (ch_u) { if (g_state.slider_bp_upper < 0.001) g_state.slider_bp_upper = 0.001; g_state.needs_recalc = true; }
            } else {
                ImGui::SetNextItemWidth(sl_w);
                bool ch_c = ImGui::SliderFloat("##c_sl", &g_state.slider_freq, 0.001f, 100e6f, "%.1f", ImGuiSliderFlags_Logarithmic);
                ImGui::SameLine(); ImGui::SetNextItemWidth(inp_w);
                ch_c |= ImGui::InputFloat("Center Freq. (Hz)", &g_state.slider_freq, 0, 0, "%.1f");
                if (ch_c) { if (g_state.slider_freq < 0.001) g_state.slider_freq = 0.001; g_state.needs_recalc = true; }
                
                ImGui::SetNextItemWidth(sl_w);
                bool ch_q = ImGui::SliderFloat("##q_sl", &g_state.slider_q, 0.1f, 10.0f);
                ImGui::SameLine(); ImGui::SetNextItemWidth(inp_w);
                ch_q |= ImGui::InputFloat("Q-Factor", &g_state.slider_q, 0, 0, "%.2f");
                if (ch_q) { 
                    if (g_state.slider_q < 0.1f) g_state.slider_q = 0.1f; 
                    if (g_state.slider_q > 10.0f) g_state.slider_q = 10.0f;
                    g_state.needs_recalc = true; 
                }
            }
        } else {
            ImGui::SetNextItemWidth(sl_w);
            bool ch_f = ImGui::SliderFloat("##f_sl", &g_state.slider_freq, 0.001f, 100e6f, "%.1f", ImGuiSliderFlags_Logarithmic);
            ImGui::SameLine(); ImGui::SetNextItemWidth(inp_w);
            ch_f |= ImGui::InputFloat("Cutoff Freq. (Hz)", &g_state.slider_freq, 0, 0, "%.1f");
            if (ch_f) { 
                if (g_state.slider_freq < 0.001) g_state.slider_freq = 0.001;
                g_state.cutoff_frequency = g_state.slider_freq;
                g_state.needs_recalc = true;
            }
        }
        
        ImGui::SetNextItemWidth(sl_w);
        bool ch_t = ImGui::SliderFloat("##tol_sl", &g_state.tolerance_pct, 1.0f, 20.0f, "%.3f");
        ImGui::SameLine(); ImGui::SetNextItemWidth(inp_w);
        ch_t |= ImGui::InputFloat("Tolerance (%)", &g_state.tolerance_pct, 1.0f, 5.0f, "%.3f");
        if (ch_t) {
            if (g_state.tolerance_pct < 1.0f) g_state.tolerance_pct = 1.0f;
            if (g_state.tolerance_pct > 20.0f) g_state.tolerance_pct = 20.0f;
            g_state.math_tolerance = g_state.tolerance_pct / 100.0;
            g_state.needs_recalc = true;
        }

        ImGui::EndChild(); // End Q3
        
        ImGui::EndChild(); // End LeftColumn
        ImGui::SameLine();

        ImGui::BeginChild("RightColumn", ImVec2(right_w, total_h), false);

        // --- Quadrant 2: Circuit ---
        ImGui::BeginChild("Q2", ImVec2(right_w, circuit_h), true);
        ImGui::Text("Circuit Diagram");
        ImGui::Separator();
        if (g_state.filter_type >= 0 && g_state.filter_type <= 2) {
            if (g_circuit_images[g_state.filter_type].loaded) {
                float avail_w = ImGui::GetContentRegionAvail().x;
                float avail_h = ImGui::GetContentRegionAvail().y;
                float img_w = g_circuit_images[g_state.filter_type].width;
                float img_h = g_circuit_images[g_state.filter_type].height;
                float scale = std::min(avail_w / img_w, avail_h / img_h);
                ImVec2 img_size = ImVec2(img_w * scale, img_h * scale);
                // Center the image
                ImGui::SetCursorPos(ImVec2((avail_w - img_size.x) * 0.5f, ImGui::GetCursorPosY() + (avail_h - img_size.y) * 0.5f));
                ImGui::Image((void*)(intptr_t)g_circuit_images[g_state.filter_type].texture_id, img_size);
            } else {
                ImGui::Text("Image not loaded: %s", g_circuit_images[g_state.filter_type].filename);
            }
        }
        ImGui::EndChild();

        // --- Quadrant 4: BOM & Results ---
        ImGui::BeginChild("Q4", ImVec2(right_w, bom_h), true);
        
        ImGui::SetWindowFontScale(1.1f);
        ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "Component Values");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Separator();
        
        ImGui::BeginChild("BOM_Scroll", ImVec2(0, -180), false, ImGuiWindowFlags_AlwaysVerticalScrollbar);
        for (const auto& res : g_state.results) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "%s", res.label.c_str());
            ImGui::Text("Resistor: %s", res.r_display.c_str());
            ImGui::Text("Capacitor: %s %s", res.c_display.c_str(), res.cap_code.c_str());
            if (g_state.filter_type == 2) {
                ImGui::Text("Inductor: %s", res.l_display.c_str());
                ImGui::Text("Actual Center Freq: %.2f Hz (%.2f%% Error)", res.actual_freq, res.err_pct);
                ImGui::Text("Actual Bandwidth: %.2f Hz | Q: %.3f", res.actual_bw, res.actual_q);
            } else {
                ImGui::Text("Actual Cutoff: %.2f Hz (%.2f%% Error)", res.actual_freq, res.err_pct);
            }
            ImGui::Separator();
        }
        ImGui::EndChild();

        ImGui::Spacing();
        ImGui::SetWindowFontScale(1.1f);
        ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "Recommended Component Types");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Separator();
        
        auto ShowComponentLink = [&](const std::string& text, const char* match, int img_idx, bool& first) {
            if (text.find(match) != std::string::npos) {
                if (!first) ImGui::SameLine();
                if (ImGui::Button(match)) {
                    current_img_idx_to_show = img_idx;
                    ImGui::OpenPopup("ComponentPopup");
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Click to learn more about this component type");
                first = false;
            }
        };

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 2.00f));
        // Resistor Note
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Resistor Type:");
        {
            bool first = true;
            ShowComponentLink(g_state.resistor_market_name, "Metal Film", 0, first);
            ShowComponentLink(g_state.resistor_market_name, "Carbon Film", 1, first);
            ShowComponentLink(g_state.resistor_market_name, "Wirewound", 2, first);
        }

        // Capacitor Note
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Capacitor Type:");
        {
            bool first = true;
            ShowComponentLink(g_state.capacitor_note, "Electrolytic", 3, first);
            ShowComponentLink(g_state.capacitor_note, "Film", 4, first);
            ShowComponentLink(g_state.capacitor_note, "Ceramic", 5, first);
        }

        // Inductor Note (if BP)
        if (g_state.filter_type == 2) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Inductor Type:");
            {
                bool first = true;
                ShowComponentLink(g_state.inductor_note, "Ferrite Core", 6, first);
                ShowComponentLink(g_state.inductor_note, "Air Core", 7, first);
            }
        }
        ImGui::PopStyleVar();

        // Popup logic
        ImGui::SetNextWindowSize(ImVec2(350, 400), ImGuiCond_Appearing);
        if (ImGui::BeginPopup("ComponentPopup")) {
            if (current_img_idx_to_show >= 0 && current_img_idx_to_show < 8) {
                ComponentImageInfo& info = g_comp_images[current_img_idx_to_show];
                ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "%s", info.name);
                ImGui::Separator();
                if (info.loaded) {
                    ImGui::Image((void*)(intptr_t)info.texture_id, ImVec2(300, 300));
                } else {
                    ImGui::Text("Image not loaded.");
                }
                ImGui::TextWrapped("%s", info.description);
            }
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 2.00f));
            if (ImGui::Button("Close")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::PopStyleVar();
            ImGui::EndPopup();
        }

        ImGui::EndChild(); // End Q4
        ImGui::EndChild(); // End RightColumn

        } else {
        // === SAVED PROFILES TAB ===
        if (g_state.profiles_dirty) {
            g_saved_list = load_all_profiles();
            g_state.profiles_dirty = false;
        }

        float prof_total_w = ImGui::GetContentRegionAvail().x;
        float prof_total_h = ImGui::GetContentRegionAvail().y;

        ImGui::BeginChild("ProfileBrowser", ImVec2(prof_total_w, prof_total_h), false);

        // --- Centered Search Bar ---
        ImGui::Spacing(); ImGui::Spacing();
        float search_w = prof_total_w * 0.6f;
        ImGui::SetCursorPosX((prof_total_w - search_w) * 0.5f);
        ImGui::SetNextItemWidth(search_w);
        ImGui::InputTextWithHint("##Search", "Search saved profiles...", g_state.profile_search_buf, 64);
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (g_saved_list.empty()) {
            ImVec2 avail = ImGui::GetContentRegionAvail();
            float cx = avail.x * 0.5f;
            float cy = avail.y * 0.35f;

            ImGui::SetCursorPos(ImVec2(0, cy + 40.0f));
            
            // Title
            const char* t1 = "Your library is empty";
            ImGui::SetCursorPosX(cx - ImGui::CalcTextSize(t1).x * 0.5f);
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.7f, 1.0f), "%s", t1);
            
            // Hint 1
            ImGui::Spacing();
            const char* t2 = "Saved filter configurations will appear here.";
            ImGui::SetCursorPosX(cx - ImGui::CalcTextSize(t2).x * 0.5f);
            ImGui::TextColored(ImVec4(0.4f, 0.4f, 0.5f, 0.8f), "%s", t2);

            // Hint 2 (Subtle)
            ImGui::Spacing();
            const char* t3 = "Use the Designer tab to create your first one.";
            ImGui::SetCursorPosX(cx - ImGui::CalcTextSize(t3).x * 0.5f);
            ImGui::TextColored(ImVec4(0.3f, 0.5f, 0.4f, 0.7f), "%s", t3);
        } else {
            std::string search_query = g_state.profile_search_buf;
            std::transform(search_query.begin(), search_query.end(), search_query.begin(), ::tolower);

            for (int i = 0; i < (int)g_saved_list.size(); i++) {
                const SavedProfile& prof = g_saved_list[i];

                if (!search_query.empty()) {
                    std::string name_lower = prof.name;
                    std::transform(name_lower.begin(), name_lower.end(), name_lower.begin(), ::tolower);
                    if (name_lower.find(search_query) == std::string::npos) continue;
                }

                ImGui::PushID(i);

                float card_w = prof_total_w - 16.0f;
                float card_h = 85.0f;
                float icon_sz = 30.0f;
                float v_pad = (card_h - icon_sz) * 0.5f;

                ImGui::BeginChild("Card", ImVec2(card_w, card_h), true, ImGuiWindowFlags_NoScrollbar);

                bool del_hovered = false;
                bool del_clicked = false;

                // Position Delete button FIRST to check for clicks
                ImGui::SetCursorPos(ImVec2(card_w - icon_sz - 40.0f, v_pad));
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0)); 
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.1f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.2f));
                
                if (g_delete_icon_info.loaded) {
                    if (ImGui::ImageButton("##del_btn", (ImTextureID)g_delete_icon_info.texture_id, ImVec2(icon_sz, icon_sz))) {
                        del_clicked = true;
                    }
                    del_hovered = ImGui::IsItemHovered();
                    if (del_hovered) ImGui::SetTooltip("Delete the saved profile.");
                } else {
                    if (ImGui::Button("X", ImVec2(icon_sz + 6, icon_sz + 6))) {
                        del_clicked = true;
                    }
                    del_hovered = ImGui::IsItemHovered();
                    if (del_hovered) ImGui::SetTooltip("Delete the saved profile.");
                }
                ImGui::PopStyleColor(3);

                if (del_clicked) {
                    g_state.delete_confirm_idx = i;
                    g_state.open_delete_popup = true;
                }

                // Click to Load logic (restricted to left-most area, excluding delete button)
                bool left_half_hovered = ImGui::IsWindowHovered() && (ImGui::GetMousePos().x < ImGui::GetWindowPos().x + card_w * 0.35f);
                if (left_half_hovered && ImGui::IsMouseClicked(0) && !del_hovered) {
                    g_target_state = g_state; 
                    load_profile_into(prof, g_target_state);

                    // --- CROSS-TYPE & MODE SYNC (Ensures transition starts from visual current) ---
                    bool type_changed = (g_state.filter_type != g_target_state.filter_type);
                    bool mode_changed = (g_state.bp_input_mode != g_target_state.bp_input_mode);

                    if (type_changed || (g_state.filter_type == 2 && mode_changed)) {
                        float current_fc = (float)g_state.cutoff_frequency;
                        float current_q = (g_state.filter_type == 2) ? (float)g_state.q_factor : g_state.slider_q;

                        if (g_target_state.filter_type == 2 && g_target_state.bp_input_mode == 0) {
                            // Target is BP Lower/Upper: initialize from current center/q
                            float bw = current_fc / current_q;
                            g_state.slider_bp_lower = current_fc - bw * 0.5f;
                            g_state.slider_bp_upper = current_fc + bw * 0.5f;
                            if (g_state.slider_bp_lower < 1.0f) g_state.slider_bp_lower = 1.0f;
                        } else {
                            // Target uses slider_freq (HP, LP, or BP Center/Q): initialize from current visual center
                            g_state.slider_freq = current_fc;
                            g_state.slider_q = current_q;
                        }
                    }
                    
                    // Immediate non-float changes
                    g_state.filter_type = g_target_state.filter_type;
                    g_state.app_choice = g_target_state.app_choice;
                    g_state.bp_input_mode = g_target_state.bp_input_mode;
                    
                    apply_profile(g_state); // Set names/descriptions immediately
                    g_state.force_tab_switch = 0; 
                    g_state.toast_message = "Loaded: " + prof.name;
                    g_state.save_toast_timer = 2.0f;
                    g_state.is_animating = true;
                }

                // Reset cursor to draw text
                ImGui::SetCursorPos(ImVec2(ImGui::GetStyle().WindowPadding.x, ImGui::GetStyle().WindowPadding.y));

                // Profile name
                ImGui::SetWindowFontScale(1.21f); // Increased from 1.1f (exactly 10%)
                ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "%s", prof.name.c_str());
                ImGui::SetWindowFontScale(1.0f);

                // Summary line
                const char* ft_names[] = {"High-Pass", "Low-Pass", "Band-Pass"};
                const char* ft = (prof.filter_type >= 0 && prof.filter_type <= 2) ? ft_names[prof.filter_type] : "Unknown";
                std::string freq_disp = prefixer_str(prof.cutoff_frequency) + "Hz";
                const char* app_name = (prof.app_choice >= 0 && prof.app_choice <= 3) ? PROFILE_NAMES[prof.app_choice] : "Unknown";
                ImGui::TextColored(ImVec4(0.0f, 0.85f, 0.85f, 1.0f), "%s  |  %s  |  %s  |  Tol: %.0f%%", ft, freq_disp.c_str(), app_name, prof.tolerance_pct);

                // Timestamp
                if (prof.save_time > 0) {
                    char time_buf[64];
                    struct tm* tm_info = localtime(&prof.save_time);
                    if (tm_info) {
                        strftime(time_buf, sizeof(time_buf), "Saved: %b %d, %Y  %I:%M %p", tm_info);
                        ImGui::TextColored(ImVec4(0.45f, 0.45f, 0.55f, 1.0f), "%s", time_buf);
                    }
                }

                ImGui::EndChild(); // Card

                // Hover tooltip (only on the left half of the tile)
                if (left_half_hovered && !del_hovered) {
                    ImGui::SetTooltip("Click to load the saved profile.");
                }

                ImGui::PopID();
                ImGui::Spacing();
            }
        }

        ImGui::EndChild(); // ProfileBrowser
        } // end else (Saved Profiles tab)

        // === POPUPS (Main Scope) ===

        if (g_state.open_delete_popup) {
            ImGui::OpenPopup("Caution");
            g_state.open_delete_popup = false;
        }

        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal("Caution", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Delete this profile?");
            ImGui::Separator();
            if (g_state.delete_confirm_idx >= 0 && g_state.delete_confirm_idx < (int)g_saved_list.size()) {
                ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "%s", g_saved_list[g_state.delete_confirm_idx].name.c_str());
            }
            ImGui::Spacing();
            
            float button_width = 120.0f * 2 + ImGui::GetStyle().ItemSpacing.x;
            ImGui::SetCursorPosX((ImGui::GetWindowSize().x - button_width) * 0.5f);

            if (ImGui::Button("Delete", ImVec2(120, 0))) {
                if (g_state.delete_confirm_idx >= 0 && g_state.delete_confirm_idx < (int)g_saved_list.size()) {
                    delete_profile(g_saved_list[g_state.delete_confirm_idx].filename);
                    g_state.profiles_dirty = true;
                    g_state.toast_message = "Profile deleted";
                    g_state.save_toast_timer = 2.0f;
                }
                g_state.delete_confirm_idx = -1;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                g_state.delete_confirm_idx = -1;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // === SAVE PROFILE POPUP MODAL (always available) ===
        if (g_state.show_save_popup) {
            ImGui::OpenPopup("Save Profile");
            g_state.show_save_popup = false;
        }
        if (g_state.show_overwrite_popup) {
            ImGui::OpenPopup("Overwrite Profile");
            g_state.show_overwrite_popup = false;
        }

        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(350, 0), ImGuiCond_Always);
        if (ImGui::BeginPopupModal("Save Profile", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Enter a name for this configuration:");
            ImGui::Spacing();
            ImGui::SetNextItemWidth(-1);

            // Auto-focus when popup opens
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();

            bool enter_pressed = ImGui::InputText("##ProfileName", g_state.save_name_buf, 128, ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::Spacing();

            float button_width = 120.0f * 2 + ImGui::GetStyle().ItemSpacing.x;
            ImGui::SetCursorPosX((ImGui::GetWindowSize().x - button_width) * 0.5f);

            bool name_valid = strlen(g_state.save_name_buf) > 0;
            if ((ImGui::Button("Save", ImVec2(120, 0)) || enter_pressed) && name_valid) {
                if (profile_exists(g_state.save_name_buf)) {
                    g_state.show_overwrite_popup = true;
                    ImGui::CloseCurrentPopup();
                } else {
                    save_profile(g_state, g_state.save_name_buf);
                    g_state.toast_message = "Profile saved: " + std::string(g_state.save_name_buf);
                    g_state.save_toast_timer = 2.0f;
                    g_state.profiles_dirty = true;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // Overwrite confirmation
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal("Overwrite Profile", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "A profile with this name already exists.");
            ImGui::Text("Overwrite \"%s\"?", g_state.save_name_buf);
            ImGui::Spacing();

            float button_width = 120.0f * 2 + ImGui::GetStyle().ItemSpacing.x;
            ImGui::SetCursorPosX((ImGui::GetWindowSize().x - button_width) * 0.5f);

            if (ImGui::Button("Overwrite", ImVec2(120, 0))) {
                save_profile(g_state, g_state.save_name_buf);
                g_state.toast_message = "Profile overwritten: " + std::string(g_state.save_name_buf);
                g_state.save_toast_timer = 2.0f;
                g_state.profiles_dirty = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::End(); // Dashboard
 
         // === TOAST NOTIFICATION (Render on Foreground Draw List) ===
         if (g_state.save_toast_timer > 0.0f) {
             g_state.save_toast_timer -= io.DeltaTime;
             float alpha = (g_state.save_toast_timer < 0.5f) ? g_state.save_toast_timer * 2.0f : 1.0f;
             if (alpha < 0.0f) alpha = 0.0f;

             ImDrawList* draw_list = ImGui::GetForegroundDrawList();
             ImVec2 text_size = ImGui::CalcTextSize(g_state.toast_message.c_str());
             ImVec2 padding = ImVec2(20.0f, 10.0f);
             ImVec2 box_size = ImVec2(text_size.x + padding.x * 2, text_size.y + padding.y * 2);
             ImVec2 pos = ImVec2((float)w * 0.5f - box_size.x * 0.5f, (float)h - 60.0f - box_size.y);

             // Draw background
             draw_list->AddRectFilled(pos, ImVec2(pos.x + box_size.x, pos.y + box_size.y), 
                 ImGui::ColorConvertFloat4ToU32(ImVec4(0.1f, 0.1f, 0.15f, 0.95f * alpha)), 0.0f);
             // Draw border
             draw_list->AddRect(pos, ImVec2(pos.x + box_size.x, pos.y + box_size.y), 
                 ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 1.0f, 0.5f, 0.5f * alpha)), 0.0f);
             // Draw text
             draw_list->AddText(ImVec2(pos.x + padding.x, pos.y + padding.y), 
                 ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 1.0f, 0.5f, alpha)), g_state.toast_message.c_str());
         }

        ImGui::Render();
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // Cleanup
    for (int i = 0; i < 8; ++i) {
        if (g_comp_images[i].loaded) glDeleteTextures(1, &g_comp_images[i].texture_id);
    }
    for (int i = 0; i < 3; ++i) {
        if (g_circuit_images[i].loaded) glDeleteTextures(1, &g_circuit_images[i].texture_id);
    }
    if (g_delete_icon_info.loaded) glDeleteTextures(1, &g_delete_icon_info.texture_id);

    // Cleanup
    ImPlot::DestroyContext();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    
    return 0;
}