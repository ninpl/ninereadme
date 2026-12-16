#include "ninereadme/cli/commands.hpp"

#include "ninereadme/core/project.hpp"
#include "ninereadme/terminal/flow.hpp"
#include "ninereadme/terminal/theme.hpp"

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace ninereadme::cli {
namespace {

namespace fs = std::filesystem;
using ninereadme::core::ReadmeOptions;

struct Overrides {
  std::string name;
  std::string description;
  std::string license;
  std::string language = "en";
  std::string template_file;
  std::string installation;
  std::string build;
  std::string usage;
  std::string configuration;
  std::string documentation;
  std::string contributing;
  std::string contributors;
  std::string download_url;
  std::string license_text;
  std::string logo;
  std::vector<std::string> features;
  std::vector<std::string> requirements;
  std::vector<std::string> badges;
  std::vector<std::string> screenshots;
  std::vector<std::string> authors;
  std::vector<std::string> acknowledgements;
};

void AddGenerationOptions(CLI::App* command,
                         ReadmeOptions& options,
                         Overrides& values,
                         std::string& root_path,
                         bool& overwrite,
                         bool& backup) {
  command->add_option("--root", root_path, "Project directory to inspect")
      ->default_val(fs::current_path().string());
  command->add_option("--template", options.template_id,
                      "Template: nineplus, minimal, or open-source")
      ->check(CLI::IsMember({"nineplus", "minimal", "open-source"}));
  command->add_option("--template-file", values.template_file,
                      "Path to an external Inja template");
  command->add_option("--language", values.language, "Template language: en or es")
      ->check(CLI::IsMember({"en", "es"}));
  command->add_option("--name", values.name, "Project name");
  command->add_option("--description", values.description, "Project description");
  command->add_option("--license", values.license, "License identifier or license text");
  command->add_option("--license-text", values.license_text, "License statement to include");
  command->add_option("--download-url", values.download_url, "Project download URL");
  command->add_option("--contributors", values.contributors, "Contributor summary");
  command->add_option("--logo", values.logo, "Logo URL or relative image path");
  command->add_option("--badge", values.badges, "Badge Markdown (repeatable)");
  command->add_option("--screenshot", values.screenshots, "Screenshot path or URL (repeatable)");
  command->add_option("--feature", values.features, "Project feature (repeatable)");
  command->add_option("--requirement", values.requirements, "Project requirement (repeatable)");
  command->add_option("--author", values.authors, "Project author (repeatable)");
  command->add_option("--acknowledgement", values.acknowledgements,
                      "Acknowledgement (repeatable)");
  command->add_option("--installation", values.installation, "Installation instructions");
  command->add_option("--build", values.build, "Build instructions");
  command->add_option("--usage", values.usage, "Usage instructions");
  command->add_option("--configuration", values.configuration, "Configuration instructions");
  command->add_option("--documentation", values.documentation, "Documentation URL or text");
  command->add_option("--contributing", values.contributing, "Contribution instructions");
  command->add_flag("--overwrite", overwrite, "Allow replacing an existing README.md");
  command->add_flag("--backup", backup, "Create README.md.bak before replacing an existing file");
}

void ApplyOverrides(ReadmeOptions& options, const Overrides& values,
                    const fs::path& root) {
  options.project = ninereadme::core::InspectProject(root);
  if (!values.name.empty()) options.project.name = values.name;
  if (!values.description.empty()) options.project.description = values.description;
  if (!values.license.empty()) options.project.license = values.license;
  options.language = values.language;
  options.logo_url = values.logo;
  options.badges = values.badges;
  options.screenshots = values.screenshots;
  options.features = values.features;
  options.requirements = values.requirements;
  options.installation = values.installation;
  options.build = values.build;
  options.usage = values.usage;
  options.configuration = values.configuration;
  options.documentation = values.documentation;
  options.contributing = values.contributing;
  options.contributors = values.contributors;
  options.download_url = values.download_url;
  options.license_text = values.license_text;
  options.authors = values.authors;
  options.acknowledgements = values.acknowledgements;
  if (!values.template_file.empty()) {
    options.template_id = "custom";
    options.custom_template = ninereadme::core::ReadTextFile(values.template_file);
  }
}

int Inspect(const fs::path& root) {
  const auto project = ninereadme::core::InspectProject(root);
  nlohmann::json result = {
      {"root", project.root.string()}, {"name", project.name},
      {"description", project.description}, {"version", project.version},
      {"author", project.author}, {"license", project.license},
      {"repositoryUrl", project.repository_url}, {"homepage", project.homepage},
      {"languages", project.languages}, {"buildSystems", project.build_systems},
      {"packageManagers", project.package_managers}, {"dependencies", project.dependencies},
      {"hasReadme", project.has_readme}, {"hasSecurityPolicy", project.has_security_policy},
  };
  std::cout << result.dump(2) << '\n';
  return 0;
}

int Generate(ReadmeOptions& options, const Overrides& values, const fs::path& root,
             bool overwrite, bool backup, bool preview_only, bool validate_only) {
  ApplyOverrides(options, values, root);
  const auto markdown = ninereadme::core::RenderReadme(options);
  if (validate_only) {
    std::cout << "Template is valid.\n";
    return 0;
  }
  if (preview_only) {
    std::cout << markdown;
    return 0;
  }
  std::error_code ec;
  if (fs::exists(options.project.root / "README.md", ec) && !overwrite) {
    const auto existing = ninereadme::core::ReadTextFile(options.project.root / "README.md");
    std::cerr << "README.md exists. Use --overwrite to replace it.\n"
              << ninereadme::core::MakeUnifiedDiff(existing, markdown);
    return 3;
  }
  std::string error;
  if (!ninereadme::core::WriteReadmeSafely(root, markdown, overwrite, backup, error)) {
    std::cerr << error << '\n';
    return 3;
  }
  std::cout << "README.md generated successfully.\n";
  if (backup && fs::exists(root / "README.md.bak", ec)) {
    std::cout << "Backup: README.md.bak\n";
  }
  return 0;
}

}  // namespace

int Run(int argc, char** argv) {
  CLI::App app{"Interactive README generator", "ninereadme"};
  app.set_version_flag("--version", "NineReadme " NINEREADME_VERSION);
  app.require_subcommand(0, 1);

  ReadmeOptions preview_options;
  Overrides preview_values;
  std::string preview_root;
  bool preview_overwrite = false;
  bool preview_backup = false;
  auto* preview = app.add_subcommand("preview", "Render a README to standard output");
  AddGenerationOptions(preview, preview_options, preview_values, preview_root,
                       preview_overwrite, preview_backup);

  ReadmeOptions generate_options;
  Overrides generate_values;
  std::string generate_root;
  bool overwrite = false;
  bool backup = false;
  auto* generate = app.add_subcommand("generate", "Generate README.md without prompting");
  AddGenerationOptions(generate, generate_options, generate_values, generate_root,
                       overwrite, backup);

  std::string inspect_root;
  auto* inspect = app.add_subcommand("inspect", "Inspect project metadata without running project code");
  inspect->add_option("--root", inspect_root, "Project directory")
      ->default_val(fs::current_path().string());

  ReadmeOptions validate_options;
  Overrides validate_values;
  std::string validate_root;
  bool ignored_overwrite = false;
  bool ignored_backup = false;
  auto* validate = app.add_subcommand("validate", "Validate the selected template and data");
  AddGenerationOptions(validate, validate_options, validate_values, validate_root,
                       ignored_overwrite, ignored_backup);

  auto* templates = app.add_subcommand("templates", "List or inspect templates");
  templates->require_subcommand(1);
  auto* list = templates->add_subcommand("list", "List built-in templates");
  std::string template_name;
  auto* info = templates->add_subcommand("info", "Show details for a built-in template");
  info->add_option("template", template_name, "Template identifier")->required();

  std::string theme_name;
  auto* config = app.add_subcommand("config", "Read or update configuration");
  auto* theme = config->add_subcommand("theme", "Select a semantic color theme");
  theme->add_option("theme", theme_name, "Theme name")->required()
      ->check(CLI::IsMember({"catppuccin-mocha", "catppuccin-latte", "catppuccin-macchiato",
                             "catppuccin-frappe", "nord", "dracula", "tokyo-night", "none"}));

  CLI11_PARSE(app, argc, argv);
  try {
    if (*inspect) return Inspect(inspect_root);
    if (*preview) return Generate(preview_options, preview_values, preview_root,
                                  false, false, true, false);
    if (*generate) return Generate(generate_options, generate_values, generate_root,
                                   overwrite, backup, false, false);
    if (*validate) {
      if (validate_values.template_file.empty()) {
        for (const auto* id : {"nineplus", "minimal", "open-source"}) {
          validate_options.template_id = id;
          ApplyOverrides(validate_options, validate_values, validate_root);
          ninereadme::core::RenderReadme(validate_options);
        }
        std::cout << "All built-in templates are valid.\n";
        return 0;
      }
      return Generate(validate_options, validate_values, validate_root,
                      false, false, false, true);
    }
    if (*list) {
      std::cout << "nineplus\nminimal\nopen-source\ncustom (use --template-file)\n";
      return 0;
    }
    if (*info) {
      if (template_name == "nineplus") {
        std::cout << "Nineplus — centered title and logo, badges, requirements, dependencies, "
                     "download, contributors, acknowledgements, security, and license.\n";
      } else if (template_name == "minimal") {
        std::cout << "Minimal — title, description, installation, usage, documentation, and license.\n";
      } else if (template_name == "open-source") {
        std::cout << "Open Source — overview, prerequisites, setup, contribution, authors, "
                     "acknowledgements, security, and license.\n";
      } else {
        throw std::runtime_error("Unknown built-in template.");
      }
      return 0;
    }
    if (*theme) {
      std::string error;
      if (!ninereadme::terminal::SaveThemeName(theme_name, error)) {
        std::cerr << error << '\n';
        return 4;
      }
      std::cout << "Terminal theme set to " << theme_name << ".\n";
      return 0;
    }

    auto options = ReadmeOptions{};
    options.project = ninereadme::core::InspectProject(fs::current_path());
    auto screen = ftxui::ScreenInteractive::FitComponent();
    screen.TrackMouse(false);
    screen.Loop(ninereadme::terminal::MakeGeneratorFlow(screen, std::move(options)));
    return 0;
  } catch (const std::exception& exception) {
    std::cerr << "ninereadme: " << exception.what() << '\n';
    return 2;
  }
}

}  // namespace ninereadme::cli
