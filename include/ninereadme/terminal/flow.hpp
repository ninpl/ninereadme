#pragma once

#include "ninereadme/core/project.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

namespace ninereadme::terminal {

ftxui::Component MakeGeneratorFlow(ftxui::ScreenInteractive& screen,
                                  core::ReadmeOptions options);

}  // namespace ninereadme::terminal
