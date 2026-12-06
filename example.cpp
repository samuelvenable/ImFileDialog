#include <SDL.h>
#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_sdl2.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <apifilesystem/ghc/filesystem.hpp>
#include <apifilesystem/filesystem.hpp>
#include <ctime>

#if defined(_WIN32)
#include <windows.h>
#if defined(IFD_USE_SYSTEM_THEME)
#include <dwmapi.h>
#include <SDL_syswm.h>
#endif
#endif

#include <GL/glew.h>
#if defined(__APPLE__)
#include <AppKit/AppKit.h>
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif
#if (defined(_WIN32) && defined(_MSC_VER))
#if defined(IFD_USE_SYSTEM_THEME)
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "advapi32.lib")
#endif
#pragma comment(lib, "opengl32.lib")
#endif
#if defined(_WIN32)
#if defined(IFD_USE_SYSTEM_THEME)
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#endif
#endif

#include "ImFileDialog.h"

// SDL defines main
#undef main

namespace {

  #if defined(IFD_USE_SYSTEM_THEME)
  typedef struct {
    float red;
    float green;
    float blue;
  } RGBValues;
  #endif

  #if (defined(_WIN32) && defined(IFD_USE_SYSTEM_THEME))
  BOOL isLightTheme() {
    DWORD value = 1;
    DWORD dataSize = sizeof(value);
    LSTATUS status = RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &dataSize);
    BOOL result = ((status == ERROR_SUCCESS) ? (value == 1) : TRUE);
    return result;
  }

  void SwitchToDarkThemeRelativeToCurrentTheme(HWND hWnd) {
    BOOL isDarkTheme = !isLightTheme();
    DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &isDarkTheme, sizeof(isDarkTheme));
  }

  RGBValues GetWindowColor() {
    RGBValues result = { 0.0, 0.0, 0.0 };
    if (isLightTheme()) {
      result.red = (float)(243.0 / 255.0);
      result.green = (float)(243.0 / 255.0);
      result.blue = (float)(243.0 / 255.0);
      return result;
    }
    result.red = (float)(32.0 / 255.0);
    result.green = (float)(32.0 / 255.0);
    result.blue = (float)(32.0 / 255.0);
    return result;
  }

  RGBValues GetTextColor() {
    RGBValues result = { 0.0, 0.0, 0.0 };
    if (isLightTheme()) {
      result.red = (float)(0.0 / 255.0);
      result.green = (float)(0.0 / 255.0);
      result.blue = (float)(0.0 / 255.0);
      return result;
    }
    result.red = (float)(255.0 / 255.0);
    result.green = (float)(255.0 / 255.0);
    result.blue = (float)(255.0 / 255.0);
    return result;
  }

  RGBValues GetAccentColor() {
    DWORD rgbColor = 0;
    BOOL opaque = FALSE;
    RGBValues result = { 0.0, 0.0, 0.0 };
    if (SUCCEEDED(DwmGetColorizationColor(&rgbColor, &opaque))) {
      result.red = (float)(((rgbColor >> 16) & 0xFF) / 255.0);
      result.green = (float)(((rgbColor >> 8) & 0xFF) / 255.0);
      result.blue = (float)((rgbColor & 0xFF) / 255.0);
      return result;
    }
    result.red = (float)(0.0 / 255.0);
    result.green = (float)(120.0 / 255.0);
    result.blue = (float)(215.0 / 255.0);
    return result; 
  }
  #elif ((defined(__APPLE__) && defined(__MACH__)) && defined(IFD_USE_SYSTEM_THEME))
  RGBValues GetWindowColor() {
    @autoreleasepool {
      [NSApplication sharedApplication];
      __block RGBValues result = { 0.0, 0.0, 0.0 };
      __block CGFloat red = 0.0, green = 0.0, blue = 0.0, alpha = 1.0;
      [NSApp.effectiveAppearance performAsCurrentDrawingAppearance:^{
        NSColor *windowColor = [NSColor windowBackgroundColor];
        NSColor *rgbColor = [windowColor colorUsingColorSpace:[NSColorSpace sRGBColorSpace]];  
        if (rgbColor) {
          [rgbColor getRed:&red green:&green blue:&blue alpha:&alpha];
        }
      }];
      result.red = (float)red;
      result.green = (float)green;
      result.blue = (float)blue;
      return result;
    }
  }

  RGBValues GetTextColor() {
    @autoreleasepool {
      [NSApplication sharedApplication];
      __block RGBValues result = { 0.0, 0.0, 0.0 };
      __block CGFloat red = 0.0, green = 0.0, blue = 0.0, alpha = 1.0;
      [NSApp.effectiveAppearance performAsCurrentDrawingAppearance:^{
        NSColor *textColor = [NSColor labelColor];
        NSColor *rgbColor = [textColor colorUsingColorSpace:[NSColorSpace sRGBColorSpace]];
        if (rgbColor) {
          [rgbColor getRed:&red green:&green blue:&blue alpha:&alpha];
        }
      }];
      result.red = (float)red;
      result.green = (float)green;
      result.blue = (float)blue;
      return result;
    }
  }

  RGBValues GetAccentColor() {
    @autoreleasepool {
      [NSApplication sharedApplication];
      __block RGBValues result = { 0.0, 0.0, 0.0 };
      __block CGFloat red = 0.0, green = 0.0, blue = 0.0, alpha = 1.0;
      [NSApp.effectiveAppearance performAsCurrentDrawingAppearance:^{
        NSColor *accentColor = [NSColor controlAccentColor];
        NSColor *rgbColor = [accentColor colorUsingColorSpace:[NSColorSpace sRGBColorSpace]];
        if (rgbColor) {
          [rgbColor getRed:&red green:&green blue:&blue alpha:&alpha];
        }
      }];
      result.red = (float)red;
      result.green = (float)green;
      result.blue = (float)blue;
      return result;
    }
  }
  #elif (((defined(__linux__) && !defined(__ANDROID__)) || (defined(__FreeBSD__) || defined(__DragonFly__) || defined(__NetBSD__) || defined(__OpenBSD__)) || defined(__sun)) && defined(IFD_USE_SYSTEM_THEME))
  bool gtkinit = false;
  bool isDarkTheme() {
    if (!gtkinit) {
      gtk_init(nullptr, nullptr);
      setlocale(LC_NUMERIC, "C");
    }
    gtkinit = true;
    GtkSettings *settings = gtk_settings_get_default();
    if (!settings) {
      return false;
    }
    gboolean prefer_dark = FALSE;
    gchar *theme_name = nullptr;
    g_object_get(settings, "gtk-application-prefer-dark-theme", &prefer_dark, "gtk-theme-name", &theme_name, nullptr);
    bool is_dark = (prefer_dark == TRUE);
    if (!is_dark && theme_name != nullptr) {
      std::string theme(theme_name);
      if (theme.size() >= 5 && theme.compare(theme.size() - 5, 5, "-dark") == 0) {
        is_dark = true;
      }
    }
    g_free(theme_name);
    return is_dark;
  }

  RGBValues GetWindowColor() {
    bool isLightTheme = !isDarkTheme();
    RGBValues result = { 0.0, 0.0, 0.0 };
    GdkRGBA rgbColor = { 0.0, 0.0, 0.0, 1.0 };
    if (isLightTheme) gdk_rgba_parse(&rgbColor, "#fafafb");
    else gdk_rgba_parse(&rgbColor, "#222226");
    result.red = (float)rgbColor.red;
    result.green = (float)rgbColor.green;
    result.blue = (float)rgbColor.blue;
    return result;
  }

  RGBValues GetTextColor() {
    bool isLightTheme = !isDarkTheme();
    RGBValues result = { 0.0, 0.0, 0.0 };
    GdkRGBA rgbColor = { 0.0, 0.0, 0.0, 1.0 };
    if (isLightTheme) gdk_rgba_parse(&rgbColor, "#000006cc");
    else gdk_rgba_parse(&rgbColor, "#ffffff");
    result.red = (float)rgbColor.red;
    result.green = (float)rgbColor.green;
    result.blue = (float)rgbColor.blue;
    return result;
  }

  RGBValues GetAccentColor() {
    bool isLightTheme = !isDarkTheme();
    RGBValues result = { 0.0, 0.0, 0.0 };
    GdkRGBA rgbColor = { 0.0, 0.0, 0.0, 1.0 };
    if (!ngs::fs::environment_get_variable("XDG_CURRENT_DESKTOP").compare("ubuntu:GNOME"))
    gdk_rgba_parse(&rgbColor, "#e95420"); else gdk_rgba_parse(&rgbColor, "#3584e4");
    result.red = (float)rgbColor.red;
    result.green = (float)rgbColor.green;
    result.blue = (float)rgbColor.blue;
    return result;
  }
  #endif

  struct ImVec3 { float x, y, z; ImVec3(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f) { x = _x; y = _y; z = _z; } };

  void imgui_easy_theming(ImVec3 color_for_text, ImVec3 color_for_head, ImVec3 color_for_area, ImVec3 color_for_body, ImVec3 color_for_pops) {
    ImGuiStyle &style = ImGui::GetStyle();
    style.Colors[ImGuiCol_Text] = ImVec4(color_for_text.x, color_for_text.y, color_for_text.z, 1.00f);
    style.Colors[ImGuiCol_InputTextCursor] = ImVec4(color_for_text.x, color_for_text.y, color_for_text.z, 1.00f);
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(color_for_text.x, color_for_text.y, color_for_text.z, 0.58f);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 0.95f);
    style.Colors[ImGuiCol_Border] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 0.00f);
    style.Colors[ImGuiCol_BorderShadow] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 0.00f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 1.00f);
    style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 0.75f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 1.00f);
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(color_for_area.x, color_for_area.y, color_for_area.z, 0.47f);
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 1.00f);
    style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.21f);
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.78f);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 1.00f);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.80f);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.50f);
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 1.00f);
    style.Colors[ImGuiCol_TableHeaderBg] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 1.0f);
    style.Colors[ImGuiCol_Header] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 0.76f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 0.86f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 1.00f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 1.00f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 0.78f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(color_for_body.x, color_for_body.y, color_for_body.z, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.50f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.86f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 1.00f);
    style.Colors[ImGuiCol_ResizeGrip] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.15f);
    style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.78f);
    style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 1.00f);
    style.Colors[ImGuiCol_PlotLines] = ImVec4(color_for_text.x, color_for_text.y, color_for_text.z, 0.63f);
    style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 1.00f);
    style.Colors[ImGuiCol_PlotHistogram] = ImVec4(color_for_text.x, color_for_text.y, color_for_text.z, 0.63f);
    style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 1.00f);
    style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(color_for_head.x, color_for_head.y, color_for_head.z, 0.43f);
    style.Colors[ImGuiCol_PopupBg] = ImVec4(color_for_pops.x, color_for_pops.y, color_for_pops.z, 0.92f);
  }

  void SetupImGuiStyle2() {
    #if defined(IFD_USE_SYSTEM_THEME)
    RGBValues tc = GetTextColor();
    RGBValues ac = GetAccentColor();
    RGBValues wc = GetWindowColor();
    ngs::fs::environment_set_variable("IMGUI_TEXT_COLOR_0", std::to_string(tc.red));
    ngs::fs::environment_set_variable("IMGUI_TEXT_COLOR_1", std::to_string(tc.green));
    ngs::fs::environment_set_variable("IMGUI_TEXT_COLOR_2", std::to_string(tc.blue));
    ngs::fs::environment_set_variable("IMGUI_HEAD_COLOR_0", std::to_string(ac.red));
    ngs::fs::environment_set_variable("IMGUI_HEAD_COLOR_1", std::to_string(ac.green));
    ngs::fs::environment_set_variable("IMGUI_HEAD_COLOR_2", std::to_string(ac.blue));
    ngs::fs::environment_set_variable("IMGUI_AREA_COLOR_0", std::to_string(ac.red));
    ngs::fs::environment_set_variable("IMGUI_AREA_COLOR_1", std::to_string(ac.green));
    ngs::fs::environment_set_variable("IMGUI_AREA_COLOR_2", std::to_string(ac.blue));
    ngs::fs::environment_set_variable("IMGUI_BODY_COLOR_0", std::to_string(wc.red));
    ngs::fs::environment_set_variable("IMGUI_BODY_COLOR_1", std::to_string(wc.green));
    ngs::fs::environment_set_variable("IMGUI_BODY_COLOR_2", std::to_string(wc.blue));
    ngs::fs::environment_set_variable("IMGUI_POPS_COLOR_0", std::to_string(wc.red));
    ngs::fs::environment_set_variable("IMGUI_POPS_COLOR_1", std::to_string(wc.green));
    ngs::fs::environment_set_variable("IMGUI_POPS_COLOR_2", std::to_string(wc.blue));
    #endif
    float text_0 = strtof(ngs::fs::environment_get_variable("IMGUI_TEXT_COLOR_0").c_str(), nullptr);
    float text_1 = strtof(ngs::fs::environment_get_variable("IMGUI_TEXT_COLOR_1").c_str(), nullptr);
    float text_2 = strtof(ngs::fs::environment_get_variable("IMGUI_TEXT_COLOR_2").c_str(), nullptr);
    float head_0 = strtof(ngs::fs::environment_get_variable("IMGUI_HEAD_COLOR_0").c_str(), nullptr);
    float head_1 = strtof(ngs::fs::environment_get_variable("IMGUI_HEAD_COLOR_1").c_str(), nullptr);
    float head_2 = strtof(ngs::fs::environment_get_variable("IMGUI_HEAD_COLOR_2").c_str(), nullptr);
    float area_0 = strtof(ngs::fs::environment_get_variable("IMGUI_AREA_COLOR_0").c_str(), nullptr);
    float area_1 = strtof(ngs::fs::environment_get_variable("IMGUI_AREA_COLOR_1").c_str(), nullptr);
    float area_2 = strtof(ngs::fs::environment_get_variable("IMGUI_AREA_COLOR_2").c_str(), nullptr);
    float body_0 = strtof(ngs::fs::environment_get_variable("IMGUI_BODY_COLOR_0").c_str(), nullptr);
    float body_1 = strtof(ngs::fs::environment_get_variable("IMGUI_BODY_COLOR_1").c_str(), nullptr);
    float body_2 = strtof(ngs::fs::environment_get_variable("IMGUI_BODY_COLOR_2").c_str(), nullptr);
    float pops_0 = strtof(ngs::fs::environment_get_variable("IMGUI_POPS_COLOR_0").c_str(), nullptr);
    float pops_1 = strtof(ngs::fs::environment_get_variable("IMGUI_POPS_COLOR_1").c_str(), nullptr);
    float pops_2 = strtof(ngs::fs::environment_get_variable("IMGUI_POPS_COLOR_2").c_str(), nullptr);
    static ImVec3 color_for_text = ImVec3(text_0, text_1, text_2);
    static ImVec3 color_for_head = ImVec3(head_0, head_1, head_2);
    static ImVec3 color_for_area = ImVec3(area_0, area_1, area_2);
    static ImVec3 color_for_body = ImVec3(body_0, body_1, body_2);
    static ImVec3 color_for_pops = ImVec3(pops_0, pops_1, pops_2);
    imgui_easy_theming(color_for_text, color_for_head, color_for_area, color_for_body, color_for_pops);
  }

} // anonymous namespace

int main(int argc, char *argv[]) {
  bool run = true;
  srand(time(nullptr));
  #if defined(_WIN32)
  SetConsoleOutputCP(CP_UTF8);
  #endif

  // init sdl2
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0) {
    printf("Failed to initialize SDL2\n");
    return 0;
  }

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  Uint32 windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;

  // create the window
  int wndWidth = 1024, wndHeight = 768;
  SDL_Window *wnd = SDL_CreateWindow("File Dialog", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, wndWidth, wndHeight, windowFlags);
  SDL_MaximizeWindow(wnd);
  
  // create the GL context
  SDL_GLContext glContext = SDL_GL_CreateContext(wnd);
  SDL_GL_MakeCurrent(wnd, glContext);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_STENCIL_TEST);

  // init glew
  glewExperimental = true;
  if (glewInit() != GLEW_OK) {
    printf("Failed to initialize GLEW\n");
    return 0;
  }

  #if (defined(_WIN32) && defined(IFD_USE_SYSTEM_THEME))
  SDL_SysWMinfo system_info;
  SDL_VERSION(&system_info.version);
  if (!SDL_GetWindowWMInfo(wnd, &system_info)) {
    printf("SDL_GetWindowWMInfo failed\n");
    return 0;
  }
  HWND hWnd = system_info.info.win.window;
  SwitchToDarkThemeRelativeToCurrentTheme(hWnd);
  #endif

  // imgui
  static std::string ini;
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO(); (void)io;
  #if defined(_WIN32)
  if (ngs::fs::environment_get_variable("IMGUI_CONFIG_HOME").empty())
    ngs::fs::environment_set_variable("IMGUI_CONFIG_HOME", ngs::fs::environment_get_variable("USERPROFILE"));
  #else
  if (ngs::fs::environment_get_variable("IMGUI_CONFIG_HOME").empty())
    ngs::fs::environment_set_variable("IMGUI_CONFIG_HOME", ngs::fs::environment_get_variable("HOME"));
  #endif
  if (ngs::fs::environment_get_variable("IMGUI_CONFIG_FOLDER").empty())
    ngs::fs::environment_set_variable("IMGUI_CONFIG_FOLDER", "filedialogs");
  if (ngs::fs::environment_get_variable("IMGUI_CONFIG_FAVS").empty())
    ngs::fs::environment_set_variable("IMGUI_CONFIG_FAVS", "filedialogs-favs.txt");
  if (ngs::fs::environment_get_variable("IMGUI_CONFIG_INI").empty())
    ngs::fs::environment_set_variable("IMGUI_CONFIG_INI", "filedialogs-conf.ini");
  #if defined(_WIN32)
  std::string config_path = ngs::fs::environment_expand_variables("${IMGUI_CONFIG_HOME}\\.config\\${IMGUI_CONFIG_FOLDER}");
  if (!config_path.empty()) {
    if (!ngs::fs::directory_exists(config_path)) ngs::fs::directory_create(config_path);
    ini = ngs::fs::environment_expand_variables(config_path + "\\${IMGUI_CONFIG_INI}");
    int attr = GetFileAttributesW(ghc::filesystem::path(config_path).wstring().c_str());
    if ((attr & FILE_ATTRIBUTE_HIDDEN) == 0) SetFileAttributesW(ghc::filesystem::path(config_path).wstring().c_str(), attr | FILE_ATTRIBUTE_HIDDEN);
  }
  #else
  std::string config_path = ngs::fs::environment_expand_variables("${IMGUI_CONFIG_HOME}/.config/${IMGUI_CONFIG_FOLDER}");
  if (!config_path.empty()) {
    if (!ngs::fs::directory_exists(config_path)) ngs::fs::directory_create(config_path);
    ini = ngs::fs::environment_expand_variables(config_path + "/${IMGUI_CONFIG_INI}");
  }
  #endif
  io.IniFilename = ((!ini.empty()) ? ini.c_str() : nullptr);
  
  ImFontConfig config;
  config.MergeMode = true; 
  ImWchar ranges[] = { 0x0020, 0xFFFF, 0 };
  std::vector<std::string> fonts;
  std::string font = ngs::fs::directory_contents_first(ngs::fs::executable_get_directory() + "fonts", "*.ttf;*.otf", false, false);
  if (!font.empty()) {
    fonts.push_back(font);
    while (!font.empty()) {
      font = ngs::fs::directory_contents_next();
      fonts.push_back(font);
    }
  }
  ngs::fs::directory_contents_close();
  for (unsigned i = 0; i < fonts.size(); i++)
    if (ngs::fs::file_exists(fonts[i]))
      io.Fonts->AddFontFromFileTTF(fonts[i].c_str(), 20, (!i) ? nullptr : &config, ranges);

  ImGui::StyleColorsDark();
  ImGuiStyle &style = ImGui::GetStyle();
  style.WindowBorderSize = 0.0;
  style.WindowPadding = ImVec2(15, 15);
  style.WindowRounding = 0.0f;
  style.FramePadding = ImVec2(5, 5);
  style.FrameRounding = 4.0f;
  style.ItemSpacing = ImVec2(12, 8);
  style.ItemInnerSpacing = ImVec2(8, 6);
  style.IndentSpacing = 25.0f;
  style.ScrollbarSize = 15.0f;
  style.ScrollbarRounding = 9.0f;
  style.GrabMinSize = 5.0f;
  style.GrabRounding = 3.0f;
  style.Colors[ImGuiCol_WindowBg].w = 1.0f;
  style.Colors[ImGuiCol_WindowBg] = ImVec4{ 0.1f, 0.105f, 0.11f, 1.0f };
  style.Colors[ImGuiCol_Header] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };
  style.Colors[ImGuiCol_HeaderHovered] = ImVec4{ 0.3f, 0.305f, 0.31f, 1.0f };
  style.Colors[ImGuiCol_HeaderActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  style.Colors[ImGuiCol_Button] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };
  style.Colors[ImGuiCol_ButtonHovered] = ImVec4{ 0.3f, 0.305f, 0.31f, 1.0f };
  style.Colors[ImGuiCol_ButtonActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  style.Colors[ImGuiCol_FrameBg] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };
  style.Colors[ImGuiCol_FrameBgHovered] = ImVec4{ 0.3f, 0.305f, 0.31f, 1.0f };
  style.Colors[ImGuiCol_FrameBgActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  style.Colors[ImGuiCol_Tab] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  style.Colors[ImGuiCol_TabHovered] = ImVec4{ 0.38f, 0.3805f, 0.381f, 1.0f };
  style.Colors[ImGuiCol_TabActive] = ImVec4{ 0.28f, 0.2805f, 0.281f, 1.0f };
  style.Colors[ImGuiCol_TabUnfocused] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  style.Colors[ImGuiCol_TabUnfocusedActive] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };
  style.Colors[ImGuiCol_TitleBg] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  style.Colors[ImGuiCol_TitleBgActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
  int theme = (int)strtoul(ngs::fs::environment_get_variable("IMGUI_DIALOG_THEME").c_str(), nullptr, 10);
  #if defined(IFD_USE_SYSTEM_THEME)
  theme = 2;
  #endif
  if (theme == -1) {
    ImGui::StyleColorsClassic();
  } else if (theme == 0) {
    ImGui::StyleColorsDark();
  } else if (theme == 1) {
    ImGui::StyleColorsLight();
  } else if (theme == 2) {
    SetupImGuiStyle2();
  }
  ImGui_ImplSDL2_InitForOpenGL(wnd, glContext);
  ImGui_ImplOpenGL3_Init();

  // ImFileDialog requires you to set the CreateTexture and DeleteTexture
  ifd::FileDialog::Instance().CreateTexture = [](uint8_t *data, int w, int h, char fmt) -> void * {
    GLuint tex;

    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, (fmt == 0) ? GL_BGRA : GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    return (void *)(uintptr_t)tex;
  };
  ifd::FileDialog::Instance().DeleteTexture = [](void *tex) {
    GLuint texID = (GLuint)(uintptr_t)tex;
    glDeleteTextures(1, &texID);
  };

  SDL_Event event;
  while (run) {
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT)
        run = false;
      else if (event.type == SDL_WINDOWEVENT) {
        if (event.window.event == SDL_WINDOWEVENT_MOVED || event.window.event == SDL_WINDOWEVENT_MAXIMIZED || event.window.event == SDL_WINDOWEVENT_RESIZED) {
          Uint32 wndFlags = SDL_GetWindowFlags(wnd);
          SDL_GetWindowSize(wnd, &wndWidth, &wndHeight);
        }
      }

      // let ImGui handle the events
      ImGui_ImplSDL2_ProcessEvent(&event);
    }

    if (!run) break;

    // Dear ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    // Simple window
    ImGui::Begin("Control Panel");
    if (ImGui::Button("Open File"))
      ifd::FileDialog::Instance().Open("FileOpenDialog", "Open File", "PNG Image Files (*.png){.png},.*", false);
    if (ImGui::Button("Open Directory"))
      ifd::FileDialog::Instance().Open("DirectoryOpenDialog", "Open Directory", "");
    if (ImGui::Button("Save File"))
      ifd::FileDialog::Instance().Save("FileSaveDialog", "Save File", "PNG Image Files (*.png){.png},.*");
    ImGui::End();

    // file dialogs
    if (ifd::FileDialog::Instance().IsDone("FileOpenDialog")) {
      if (ifd::FileDialog::Instance().HasResult()) {
        const std::vector<ghc::filesystem::path>& res = ifd::FileDialog::Instance().GetResults();
        for (const auto& r : res) // FileOpenDialog supports multiselection
          printf("OPEN[%s]\n", r.u8string().c_str());
      }
      ifd::FileDialog::Instance().Close();
    }
    if (ifd::FileDialog::Instance().IsDone("DirectoryOpenDialog")) {
      if (ifd::FileDialog::Instance().HasResult()) {
        std::string res = ifd::FileDialog::Instance().GetResult().u8string();
        printf("DIRECTORY[%s]\n", res.c_str());
      }
      ifd::FileDialog::Instance().Close();
    }
    if (ifd::FileDialog::Instance().IsDone("FileSaveDialog")) {
      if (ifd::FileDialog::Instance().HasResult()) {
        std::string res = ifd::FileDialog::Instance().GetResult().u8string();
        printf("SAVE[%s]\n", res.c_str());
      }
      ifd::FileDialog::Instance().Close();
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glViewport(0, 0, wndWidth, wndHeight);

    // render Dear ImGui
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    SDL_GL_SwapWindow(wnd);
  }

  // Dear ImGui cleanup
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL2_Shutdown();
  ImGui::DestroyContext();

  // SDL2 cleanup
  SDL_GL_DeleteContext(glContext);
  SDL_DestroyWindow(wnd);
  SDL_Quit();

  return 0;
}
