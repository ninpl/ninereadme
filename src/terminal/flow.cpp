#include "ninereadme/terminal/flow.hpp"

#include "ninereadme/terminal/theme.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ninereadme::terminal {
namespace {

using namespace ftxui;

struct Answer {
  std::string question;
  std::string value;
};

std::string SafeTerminalText(const std::string& value) {
  std::string output;
  output.reserve(value.size());
  for (const unsigned char character : value) {
    if (character == 0x1B || (character < 0x20 && character != '\t')) {
      output += "�";
    } else {
      output.push_back(static_cast<char>(character));
    }
  }
  return output;
}

std::vector<std::string> SplitList(const std::string& value) {
  std::vector<std::string> output;
  std::size_t start = 0;
  while (start <= value.size()) {
    const auto end = value.find(',', start);
    auto item = value.substr(start, end == std::string::npos ? end : end - start);
    const auto first = item.find_first_not_of(" \t");
    const auto last = item.find_last_not_of(" \t");
    if (first != std::string::npos) output.push_back(item.substr(first, last - first + 1));
    if (end == std::string::npos) break;
    start = end + 1;
  }
  return output;
}

class MultiSelect final : public ftxui::ComponentBase {
 public:
  MultiSelect(const std::vector<std::string>& labels, std::vector<bool>& selected,
              const Theme& theme)
      : labels_(labels), selected_(selected), theme_(theme) {}

  ftxui::Element OnRender() override {
    ftxui::Elements rows;
    constexpr std::size_t visible_items = 6;
    const auto first = cursor_ >= visible_items ? cursor_ - visible_items + 1 : 0;
    const auto last = std::min(first + visible_items, labels_.size());
    if (first > 0) rows.push_back(ftxui::text("↑ More sections") | Tone(theme_, theme_.muted));
    for (std::size_t index = first; index < last; ++index) {
      const std::string cursor = index == cursor_ ? "● " : "  ";
      const std::string mark = selected_[index] ? "[x] " : "[ ] ";
      auto row = ftxui::text(cursor + mark + labels_[index]);
      if (index == cursor_) row = row | ftxui::bold | Tone(theme_, theme_.accent);
      rows.push_back(std::move(row));
    }
    if (last < labels_.size()) rows.push_back(ftxui::text("↓ More sections") | Tone(theme_, theme_.muted));
    return ftxui::vbox(std::move(rows));
  }

  bool OnEvent(ftxui::Event event) override {
    if (event == ftxui::Event::ArrowDown) {
      cursor_ = (cursor_ + 1) % labels_.size();
      return true;
    }
    if (event == ftxui::Event::ArrowUp) {
      cursor_ = (cursor_ + labels_.size() - 1) % labels_.size();
      return true;
    }
    if (event == ftxui::Event::Character(" ")) {
      selected_[cursor_] = !selected_[cursor_];
      return true;
    }
    return false;
  }

 private:
  const std::vector<std::string>& labels_;
  std::vector<bool>& selected_;
  const Theme& theme_;
  std::size_t cursor_ = 0;
};

class GeneratorFlow final : public ComponentBase {
 public:
  GeneratorFlow(ScreenInteractive& screen, core::ReadmeOptions options)
      : screen_(screen), options_(std::move(options)), theme_(ThemeByName("")) {
    name_ = SafeTerminalText(options_.project.name);
    description_ = SafeTerminalText(options_.project.description);
    const auto& detected_license = options_.project.license;
    template_options_ = {"Nineplus", "Minimal", "Open Source", "Custom template file"};
    license_options_ = {"MIT", "Apache-2.0", "GPL-3.0", "Proprietary", "Skip"};
    section_options_ = {"Configuration", "Documentation", "Contributing", "Authors",
                        "Acknowledgements", "Contributor summary", "Download URL", "Logo",
                        "Requirements", "Badges", "Screenshots"};
    selected_sections_.assign(section_options_.size(), true);
    if (options_.template_id == "minimal") template_selected_ = 1;
    if (options_.template_id == "open-source") template_selected_ = 2;
    if (detected_license == "MIT") license_selected_ = 0;
    else if (detected_license == "Apache-2.0") license_selected_ = 1;
    else if (detected_license == "GPL-3.0") license_selected_ = 2;
    else license_selected_ = 4;
    Activate(0);
  }

  Element OnRender() override {
    Elements content;
    content.push_back(text("N I N E R E A D M E") | Tone(theme_, theme_.accent) | bold);
    content.push_back(text("README generator · v" NINEREADME_VERSION) | Tone(theme_, theme_.secondary));
    content.push_back(text(""));

    const auto& project = options_.project;
    content.push_back(text("◆  Repository detected") | Tone(theme_, theme_.success));
    const auto remote = project.repository_url.empty() ? project.root.filename().string()
                                                        : project.repository_url;
    content.push_back(text("│  " + SafeTerminalText(remote)) | Tone(theme_, theme_.text));
    std::string tech;
    for (const auto& language : project.languages) {
      if (!tech.empty()) tech += " · ";
      tech += language;
    }
    for (const auto& build : project.build_systems) {
      if (!tech.empty()) tech += " · ";
      tech += build;
    }
    if (!project.license.empty()) {
      if (!tech.empty()) tech += " · ";
      tech += project.license;
    }
    if (!tech.empty()) content.push_back(text("│  " + SafeTerminalText(tech)) | Tone(theme_, theme_.secondary));
    content.push_back(text("│"));

    constexpr std::size_t visible_answers = 5;
    if (answers_.size() > visible_answers) {
      content.push_back(text("✓  " + std::to_string(answers_.size() - visible_answers) +
                             " earlier answers collapsed") | Tone(theme_, theme_.muted));
    }
    const auto first_visible = answers_.size() > visible_answers
                                   ? answers_.size() - visible_answers : 0;
    for (std::size_t index = first_visible; index < answers_.size(); ++index) {
      const auto& answer = answers_[index];
      content.push_back(text("✓  " + answer.question + " · " + SafeTerminalText(answer.value)) |
                         Tone(theme_, theme_.success));
    }

    if (stage_ == 24) {
      content.push_back(text(SafeTerminalText(status_)) | Tone(theme_, status_is_error_ ? theme_.error : theme_.success));
      content.push_back(text("Press Enter to return to the terminal.") | Tone(theme_, theme_.muted));
    } else {
      if (stage_ >= 21) AppendPreview(content);
      content.push_back(text("◇  " + QuestionFor(stage_)) | Tone(theme_, theme_.accent));
      content.push_back(text("│"));
      if (active_) content.push_back(active_->Render());
      content.push_back(text("╰─  " + HintsFor(stage_)) | Tone(theme_, theme_.muted));
    }
    return vbox(std::move(content)) | xflex;
  }

  bool OnEvent(Event event) override {
    if (stage_ == 24) {
      if (event == Event::Return || event == Event::Escape) screen_.Exit();
      return true;
    }
    if (event == Event::Escape) {
      if (stage_ == 0) {
        screen_.Exit();
      } else {
        if (stage_ == 5 && template_selected_ != 3) stage_ = 3;
        else --stage_;
        if (!answers_.empty()) answers_.pop_back();
        Activate(stage_);
        screen_.RequestAnimationFrame();
      }
      return true;
    }
    if (event == Event::Return) {
      HandleSubmit();
      return true;
    }
    return active_ && active_->OnEvent(event);
  }

 private:
  static std::string QuestionFor(int stage) {
    switch (stage) {
      case 0: return "Project name";
      case 1: return "Description";
      case 2: return "Select a template";
      case 3: return "License";
      case 4: return "Path to custom Inja template";
      case 5: return "Installation instructions (optional)";
      case 6: return "Build instructions (optional)";
      case 7: return "Usage instructions (optional)";
      case 8: return "Features (comma separated, optional)";
      case 9: return "Select optional sections to configure";
      case 10: return "Configuration notes (optional)";
      case 11: return "Documentation URL or notes (optional)";
      case 12: return "Contribution guide or link (optional)";
      case 13: return "Authors (comma separated, optional)";
      case 14: return "Acknowledgements (comma separated, optional)";
      case 15: return "Contributor summary (optional)";
      case 16: return "Download URL (optional)";
      case 17: return "Logo URL or relative image path (optional)";
      case 18: return "Requirements (comma separated, optional)";
      case 19: return "Badge Markdown (comma separated, optional)";
      case 20: return "Screenshot paths or URLs (comma separated, optional)";
      case 21: return "Generate README.md?";
      case 22: return "README.md already exists. Replace it?";
      case 23: return "Create a README.md.bak backup?";
      default: return "";
    }
  }

  static std::string HintsFor(int stage) {
    if (stage == 9) return "↑ ↓ Navigate   Space Toggle   Enter Continue   Esc Back";
    if (stage == 2 || stage == 3 || stage >= 21) {
      return "↑ ↓ Navigate   Enter Select   Esc Back";
    }
    return "Enter Continue   Esc Back";
  }

  void Activate(int stage) {
    stage_ = stage;
    if (stage_ == 0) {
      active_ = Input(&name_, InputOption{.placeholder = "Project name"});
    } else if (stage_ == 1) {
      active_ = Input(&description_, InputOption{.placeholder = "A short project description"});
    } else if (stage_ == 2) {
      active_ = Menu(&template_options_, &template_selected_);
    } else if (stage_ == 3) {
      active_ = Menu(&license_options_, &license_selected_);
    } else if (stage_ == 4) {
      active_ = Input(&custom_path_, InputOption{.placeholder = "Path to .inja/.j2/.md template"});
    } else if (stage_ == 5) {
      active_ = Input(&options_.installation, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 6) {
      active_ = Input(&options_.build, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 7) {
      active_ = Input(&options_.usage, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 8) {
      active_ = Input(&features_, InputOption{.placeholder = "Example: Fast, Offline, Cross-platform"});
    } else if (stage_ == 9) {
      active_ = Make<MultiSelect>(section_options_, selected_sections_, theme_);
    } else if (stage_ == 10) {
      active_ = Input(&options_.configuration, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 11) {
      active_ = Input(&options_.documentation, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 12) {
      active_ = Input(&options_.contributing, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 13) {
      active_ = Input(&authors_, InputOption{.placeholder = "Example: Ada Lovelace, Grace Hopper"});
    } else if (stage_ == 14) {
      active_ = Input(&acknowledgements_, InputOption{.placeholder = "Example: Community, Contributors"});
    } else if (stage_ == 15) {
      active_ = Input(&options_.contributors, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 16) {
      active_ = Input(&options_.download_url, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 17) {
      active_ = Input(&options_.logo_url, InputOption{.placeholder = "Leave blank to omit"});
    } else if (stage_ == 18) {
      active_ = Input(&requirements_, InputOption{.placeholder = "Example: CMake 3.25+, C++23"});
    } else if (stage_ == 19) {
      active_ = Input(&badges_, InputOption{.placeholder = "Separate badge Markdown with commas"});
    } else if (stage_ == 20) {
      active_ = Input(&screenshots_, InputOption{.placeholder = "Separate paths or URLs with commas"});
    } else {
      if (stage_ == 21) confirm_options_ = {"Yes, generate README.md", "No, exit"};
      if (stage_ == 22) confirm_options_ = {"Yes, replace README.md", "No, exit"};
      if (stage_ == 23) confirm_options_ = {"Yes, create backup", "No backup"};
      const auto selected = stage_ == 22 ? &overwrite_selected_ :
                            stage_ == 23 ? &backup_selected_ : &confirm_selected_;
      active_ = Menu(&confirm_options_, selected);
    }
    DetachAllChildren();
    if (active_) Add(active_);
    screen_.RequestAnimationFrame();
  }

  void SetAnswer(std::string question, std::string value) {
    answers_.push_back({std::move(question), value.empty() ? "(not set)" : std::move(value)});
  }

  void HandleSubmit() {
    switch (stage_) {
      case 0:
        if (name_.empty()) return;
        options_.project.name = name_;
        SetAnswer("Project name", name_);
        Advance(1);
        break;
      case 1:
        options_.project.description = description_;
        SetAnswer("Description", description_);
        Advance(2);
        break;
      case 2:
        options_.template_id = template_selected_ == 0 ? "nineplus" :
                               template_selected_ == 1 ? "minimal" :
                               template_selected_ == 2 ? "open-source" : "custom";
        SetAnswer("Template", template_options_.at(static_cast<std::size_t>(template_selected_)));
        Advance(3);
        break;
      case 3:
        options_.project.license = license_selected_ == 4 ? "" :
                                   license_options_.at(static_cast<std::size_t>(license_selected_));
        SetAnswer("License", license_selected_ == 4 ? "(not set)" : options_.project.license);
        Advance(template_selected_ == 3 ? 4 : 5);
        break;
      case 4:
        if (custom_path_.empty()) {
          status_ = "Enter a template path to continue.";
          status_is_error_ = true;
          screen_.RequestAnimationFrame();
          return;
        }
        try {
          options_.custom_template = core::ReadTextFile(custom_path_);
          SetAnswer("Custom template", std::filesystem::path(custom_path_).filename().string());
          Advance(5);
        } catch (const std::exception& exception) {
          status_ = exception.what();
          status_is_error_ = true;
          screen_.RequestAnimationFrame();
        }
        break;
      case 5:
        options_.installation = SafeTerminalText(options_.installation);
        SetAnswer("Installation", options_.installation);
        Advance(6);
        break;
      case 6:
        options_.build = SafeTerminalText(options_.build);
        SetAnswer("Build", options_.build);
        Advance(7);
        break;
      case 7:
        options_.usage = SafeTerminalText(options_.usage);
        SetAnswer("Usage", options_.usage);
        Advance(8);
        break;
      case 8:
        options_.features = SplitList(features_);
        SetAnswer("Features", features_);
        Advance(9);
        break;
      case 9:
        {
          std::string chosen;
          for (std::size_t index = 0; index < selected_sections_.size(); ++index) {
            if (!selected_sections_[index]) continue;
            if (!chosen.empty()) chosen += ", ";
            chosen += section_options_[index];
          }
          SetAnswer("Optional sections", chosen.empty() ? "(none)" : chosen);
        }
        AdvanceOptional(10);
        break;
      case 10:
        options_.configuration = SafeTerminalText(options_.configuration);
        SetAnswer("Configuration", options_.configuration);
        AdvanceOptional(11);
        break;
      case 11:
        options_.documentation = SafeTerminalText(options_.documentation);
        SetAnswer("Documentation", options_.documentation);
        AdvanceOptional(12);
        break;
      case 12:
        options_.contributing = SafeTerminalText(options_.contributing);
        SetAnswer("Contributing", options_.contributing);
        AdvanceOptional(13);
        break;
      case 13:
        options_.authors = SplitList(authors_);
        SetAnswer("Authors", authors_);
        AdvanceOptional(14);
        break;
      case 14:
        options_.acknowledgements = SplitList(acknowledgements_);
        SetAnswer("Acknowledgements", acknowledgements_);
        AdvanceOptional(15);
        break;
      case 15:
        options_.contributors = SafeTerminalText(options_.contributors);
        SetAnswer("Contributors", options_.contributors);
        AdvanceOptional(16);
        break;
      case 16:
        options_.download_url = SafeTerminalText(options_.download_url);
        SetAnswer("Download URL", options_.download_url);
        AdvanceOptional(17);
        break;
      case 17:
        options_.logo_url = SafeTerminalText(options_.logo_url);
        SetAnswer("Logo", options_.logo_url);
        AdvanceOptional(18);
        break;
      case 18:
        options_.requirements = SplitList(requirements_);
        SetAnswer("Requirements", requirements_);
        AdvanceOptional(19);
        break;
      case 19:
        options_.badges = SplitList(badges_);
        SetAnswer("Badges", badges_);
        AdvanceOptional(20);
        break;
      case 20:
        options_.screenshots = SplitList(screenshots_);
        SetAnswer("Screenshots", screenshots_);
        AdvanceOptional(21);
        break;
      case 21:
        if (confirm_selected_ != 0) {
          screen_.Exit();
          return;
        }
        try {
          markdown_ = core::RenderReadme(options_);
          SetAnswer("Generate README.md?", "Yes");
          if (options_.project.has_readme) Advance(22);
          else Write(false, false);
        } catch (const std::exception& exception) {
          status_ = exception.what();
          status_is_error_ = true;
          stage_ = 24;
          DetachAllChildren();
        }
        break;
      case 22:
        if (overwrite_selected_ != 0) {
          screen_.Exit();
          return;
        }
        SetAnswer("Replace existing README.md?", "Yes");
        Advance(23);
        break;
      case 23:
        backup_ = backup_selected_ == 0;
        SetAnswer("Create README.md.bak?", backup_ ? "Yes" : "No");
        Write(true, backup_);
        break;
      default:
        break;
    }
    screen_.RequestAnimationFrame();
  }

  void Advance(int stage) {
    Activate(stage);
    screen_.RequestAnimationFrame();
  }

  void AdvanceOptional(int stage) {
    while (stage <= 20 && !selected_sections_[static_cast<std::size_t>(stage - 10)]) ++stage;
    Advance(stage);
  }

  void Write(bool overwrite, bool backup) {
    std::string error;
    if (!core::WriteReadmeSafely(options_.project.root, markdown_, overwrite, backup, error)) {
      status_ = error;
      status_is_error_ = true;
    } else {
      status_ = backup ? "README.md generated successfully. Backup saved as README.md.bak."
                       : "README.md generated successfully.";
      status_is_error_ = false;
    }
    stage_ = 24;
    DetachAllChildren();
    active_.reset();
    screen_.RequestAnimationFrame();
  }

  void AppendPreview(Elements& content) {
    if (markdown_.empty()) {
      try {
        markdown_ = core::RenderReadme(options_);
      } catch (...) {
        return;
      }
    }
    content.push_back(text("Preview · README.md") | Tone(theme_, theme_.muted));
    std::size_t line_count = 0;
    std::size_t start = 0;
    while (start < markdown_.size() && line_count < 7) {
      const auto end = markdown_.find('\n', start);
      auto line = markdown_.substr(start, end == std::string::npos ? end : end - start);
      content.push_back(text(SafeTerminalText(line)) | Tone(theme_, theme_.secondary));
      ++line_count;
      if (end == std::string::npos) break;
      start = end + 1;
    }
    if (start < markdown_.size()) content.push_back(text("…") | Tone(theme_, theme_.muted));
    content.push_back(text(""));
    if (options_.project.has_readme) {
      content.push_back(text("Diff · existing README.md") | Tone(theme_, theme_.warning));
      std::error_code ec;
      const auto target = options_.project.root / "README.md";
      if (std::filesystem::is_regular_file(std::filesystem::symlink_status(target, ec)) && !ec) {
        try {
          const auto diff = core::MakeUnifiedDiff(core::ReadTextFile(target), markdown_);
          std::size_t diff_start = 0;
          std::size_t shown = 0;
          while (diff_start < diff.size() && shown < 5) {
            const auto end = diff.find('\n', diff_start);
            const auto line = diff.substr(diff_start, end == std::string::npos ? end : end - diff_start);
            const auto color = line.starts_with('+') ? theme_.success :
                               line.starts_with('-') ? theme_.error : theme_.muted;
            content.push_back(text(SafeTerminalText(line)) | Tone(theme_, color));
            ++shown;
            if (end == std::string::npos) break;
            diff_start = end + 1;
          }
          if (diff_start < diff.size()) content.push_back(text("…") | Tone(theme_, theme_.muted));
        } catch (...) {
          content.push_back(text("Unable to read a preview of the existing README.") |
                             Tone(theme_, theme_.muted));
        }
      }
      content.push_back(text("Overwrite requires an explicit confirmation.") |
                         Tone(theme_, theme_.warning));
    }
  }

  ScreenInteractive& screen_;
  core::ReadmeOptions options_;
  Theme theme_;
  Component active_;
  std::vector<Answer> answers_;
  std::vector<std::string> template_options_;
  std::vector<std::string> license_options_;
  std::vector<std::string> confirm_options_;
  std::vector<std::string> section_options_;
  std::vector<bool> selected_sections_;
  std::string name_;
  std::string description_;
  std::string custom_path_;
  std::string features_;
  std::string authors_;
  std::string acknowledgements_;
  std::string requirements_;
  std::string badges_;
  std::string screenshots_;
  std::string markdown_;
  std::string status_;
  bool status_is_error_ = false;
  bool backup_ = false;
  int template_selected_ = 0;
  int license_selected_ = 4;
  int confirm_selected_ = 0;
  int overwrite_selected_ = 1;
  int backup_selected_ = 0;
  int stage_ = 0;
};

}  // namespace

Component MakeGeneratorFlow(ScreenInteractive& screen, core::ReadmeOptions options) {
  return Make<GeneratorFlow>(screen, std::move(options));
}

}  // namespace ninereadme::terminal
