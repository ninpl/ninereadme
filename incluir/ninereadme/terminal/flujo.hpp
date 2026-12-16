#pragma once

#include "ninereadme/nucleo/proyecto.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

namespace ninereadme::terminal {

ftxui::Component MakeGeneratorFlow(ftxui::ScreenInteractive& screen,
                                  nucleo::ReadmeOptions options);

}  // namespace ninereadme::terminal
