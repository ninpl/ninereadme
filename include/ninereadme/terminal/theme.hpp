#pragma once

#include <ftxui/dom/elements.hpp>

#include <string>
#include <string_view>

namespace ninereadme::terminal {

struct Theme {
  ftxui::Color text;
  ftxui::Color secondary;
  ftxui::Color muted;
  ftxui::Color accent;
  ftxui::Color success;
  ftxui::Color warning;
  ftxui::Color error;
  ftxui::Color information;
  bool color_enabled = true;
};

Theme CatppuccinMocha();
Theme ThemeByName(std::string_view name);
std::string CurrentThemeName();
bool SaveThemeName(std::string_view name, std::string& error);
ftxui::Decorator Tone(const Theme& theme, ftxui::Color color);

}  // namespace ninereadme::terminal
