#include "ninereadme/terminal/tema.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace ninereadme::terminal {
namespace {

ftxui::Color Hex(unsigned int value) {
  return ftxui::Color::RGB((value >> 16) & 0xFF, (value >> 8) & 0xFF,
                           value & 0xFF);
}

std::filesystem::path ConfigFile() {
  namespace fs = std::filesystem;
#if defined(_WIN32)
  char* app_data = nullptr;
  std::size_t length = 0;
  if (_dupenv_s(&app_data, &length, "APPDATA") == 0 && app_data != nullptr) {
    fs::path result = fs::path(app_data) / "NineReadme" / "configuracion.json";
    std::free(app_data);
    return result;
  }
  std::free(app_data);
  return {};
#elif defined(__APPLE__)
  const char* home = std::getenv("HOME");
  return home == nullptr ? fs::path{} : fs::path(home) / "Library" / "Application Support" / "NineReadme" / "configuracion.json";
#else
  const char* xdg = std::getenv("XDG_CONFIG_HOME");
  if (xdg != nullptr && xdg[0] != '\0') return fs::path(xdg) / "ninereadme" / "configuracion.json";
  const char* home = std::getenv("HOME");
  return home == nullptr ? fs::path{} : fs::path(home) / ".config" / "ninereadme" / "configuracion.json";
#endif
}

std::string ConfiguredName() {
  const auto file = ConfigFile();
  if (file.empty()) return "catppuccin-mocha";
  std::error_code ec;
  if (!std::filesystem::is_regular_file(file, ec) || std::filesystem::file_size(file, ec) > 64 * 1024) {
    return "catppuccin-mocha";
  }
  try {
    std::ifstream input(file);
    const auto json = nlohmann::json::parse(input);
    return json.value("tema", std::string("catppuccin-mocha"));
  } catch (...) {
    return "catppuccin-mocha";
  }
}

}  // namespace

Theme ThemeByName(std::string_view name) {
  const std::string selected = name.empty() ? ConfiguredName() : std::string(name);
  Theme theme{};
  if (selected == "catppuccin-latte") {
    theme = {.text = Hex(0x4C4F69), .secondary = Hex(0x6C6F85), .muted = Hex(0x8C8FA1),
             .accent = Hex(0x8839EF), .success = Hex(0x40A02B), .warning = Hex(0xDF8E1D),
             .error = Hex(0xD20F39), .information = Hex(0x1E66F5)};
  } else if (selected == "catppuccin-macchiato") {
    theme = {.text = Hex(0xCAD3F5), .secondary = Hex(0xA5ADCB), .muted = Hex(0x6E738D),
             .accent = Hex(0xC6A0F6), .success = Hex(0xA6DA95), .warning = Hex(0xEED49F),
             .error = Hex(0xED8796), .information = Hex(0x8AADF4)};
  } else if (selected == "catppuccin-frappe") {
    theme = {.text = Hex(0xC6D0F5), .secondary = Hex(0xA5ADCE), .muted = Hex(0x737994),
             .accent = Hex(0xCA9EE6), .success = Hex(0xA6D189), .warning = Hex(0xE5C890),
             .error = Hex(0xE78284), .information = Hex(0x8CAAEE)};
  } else if (selected == "nord") {
    theme = {.text = Hex(0xECEFF4), .secondary = Hex(0xD8DEE9), .muted = Hex(0x7B88A1),
             .accent = Hex(0xB48EAD), .success = Hex(0xA3BE8C), .warning = Hex(0xEBCB8B),
             .error = Hex(0xBF616A), .information = Hex(0x88C0D0)};
  } else if (selected == "dracula") {
    theme = {.text = Hex(0xF8F8F2), .secondary = Hex(0xD6D6D0), .muted = Hex(0x6272A4),
             .accent = Hex(0xBD93F9), .success = Hex(0x50FA7B), .warning = Hex(0xF1FA8C),
             .error = Hex(0xFF5555), .information = Hex(0x8BE9FD)};
  } else if (selected == "tokyo-night") {
    theme = {.text = Hex(0xC0CAF5), .secondary = Hex(0xA9B1D6), .muted = Hex(0x565F89),
             .accent = Hex(0xBB9AF7), .success = Hex(0x9ECE6A), .warning = Hex(0xE0AF68),
             .error = Hex(0xF7768E), .information = Hex(0x7AA2F7)};
  } else if (selected == "sin-color") {
    theme = {.text = ftxui::Color::Default, .secondary = ftxui::Color::Default,
             .muted = ftxui::Color::Default, .accent = ftxui::Color::Default,
             .success = ftxui::Color::Default, .warning = ftxui::Color::Default,
             .error = ftxui::Color::Default, .information = ftxui::Color::Default,
             .color_enabled = false};
  } else {
    theme = {.text = Hex(0xCDD6F4), .secondary = Hex(0xA6ADC8), .muted = Hex(0x6C7086),
             .accent = Hex(0xCBA6F7), .success = Hex(0xA6E3A1), .warning = Hex(0xF9E2AF),
             .error = Hex(0xF38BA8), .information = Hex(0x89B4FA)};
  }

  char* no_color = nullptr;
  std::size_t length = 0;
#if defined(_WIN32)
  const bool no_color_set = _dupenv_s(&no_color, &length, "NO_COLOR") == 0 &&
                            no_color != nullptr && no_color[0] != '\0';
  std::free(no_color);
#else
  no_color = const_cast<char*>(std::getenv("NO_COLOR"));
  const bool no_color_set = no_color != nullptr && no_color[0] != '\0';
#endif
  theme.color_enabled = theme.color_enabled && !no_color_set;
  return theme;
}

Theme CatppuccinMocha() { return ThemeByName("catppuccin-mocha"); }

std::string CurrentThemeName() { return ConfiguredName(); }

bool SaveThemeName(std::string_view name, std::string& error) {
  const auto theme = std::string(name);
  if (theme != "catppuccin-mocha" && theme != "catppuccin-latte" &&
      theme != "catppuccin-macchiato" && theme != "catppuccin-frappe" &&
      theme != "nord" && theme != "dracula" && theme != "tokyo-night" && theme != "sin-color") {
    error = "El tema indicado no existe.";
    return false;
  }
  const auto file = ConfigFile();
  if (file.empty()) {
    error = "No se encontró la carpeta de configuración del usuario.";
    return false;
  }
  std::error_code ec;
  std::filesystem::create_directories(file.parent_path(), ec);
  if (ec) {
    error = "No se pudo crear la carpeta de configuración del usuario.";
    return false;
  }
  const auto temporary = file.string() + ".tmp";
  {
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
      error = "No se pudo escribir el archivo de configuración.";
      return false;
    }
    output << nlohmann::json{{"tema", theme}}.dump(2) << '\n';
    output.flush();
    if (!output) {
      error = "No se pudo terminar de escribir el archivo de configuración.";
      return false;
    }
  }
  const auto previous = file.string() + ".previous";
  const bool existed = std::filesystem::exists(file, ec);
  if (ec) { error = "No se pudo consultar el archivo de configuración."; return false; }
  if (existed) {
    std::filesystem::rename(file, previous, ec);
    if (ec) { std::filesystem::remove(temporary); error = "No se pudo conservar la configuración anterior."; return false; }
  }
  std::filesystem::rename(temporary, file, ec);
  if (ec) {
    if (existed) { std::error_code restore_error; std::filesystem::rename(previous, file, restore_error); }
    std::filesystem::remove(temporary);
    error = "No se pudo reemplazar el archivo de configuración.";
    return false;
  }
  if (existed) std::filesystem::remove(previous, ec);
  return true;
}

ftxui::Decorator Tone(const Theme& theme, ftxui::Color color) {
  return theme.color_enabled ? ftxui::color(color) : ftxui::nothing;
}

}  // namespace ninereadme::terminal
