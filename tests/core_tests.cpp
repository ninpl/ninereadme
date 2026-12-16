#include "ninereadme/core/project.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using ninereadme::core::ReadmeOptions;

void Require(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

void Write(const fs::path& path, const std::string& value) {
  fs::create_directories(path.parent_path());
  std::ofstream output(path, std::ios::binary);
  output << value;
  if (!output) throw std::runtime_error("Unable to write test fixture.");
}

int main() {
  const auto token = std::chrono::steady_clock::now().time_since_epoch().count();
  const auto root = fs::temp_directory_path() / ("ninereadme-tests-" + std::to_string(token));
  fs::create_directories(root);
  try {
    Write(root / "package.json",
          R"({"name":"fixture-app","version":"2.4.1","description":"Fixture description","license":"MIT","author":"Test Author","repository":{"type":"git","url":"https://example.test/fixture.git"},"dependencies":{"ftxui":"1.0"}})");
    Write(root / "src" / "main.cpp", "int main() { return 0; }\n");
    Write(root / "examples" / "README.md", "An example readme.\n");
    Write(root / "examples" / "SECURITY.md", "Example policy.\n");
    Write(root / "vendor" / "ignored.py", "print('not project source')\n");
    Write(root / "SECURITY.md", "Security reporting instructions.\n");
    Write(root / "LICENSE", "MIT License\n");

    auto project = ninereadme::core::InspectProject(root);
    Require(project.name == "fixture-app", "package project name was not detected");
    Require(project.description == "Fixture description", "package description was not detected");
    Require(project.version == "2.4.1", "package version was not detected");
    Require(project.license == "MIT", "package license was not detected");
    Require(project.author == "Test Author", "package author was not detected");
    Require(project.repository_url == "https://example.test/fixture.git", "repository URL was not detected");
    Require(project.languages.size() >= 2 &&
                std::find(project.languages.begin(), project.languages.end(), "C++") != project.languages.end(),
            "source language was not detected");
    Require(std::find(project.languages.begin(), project.languages.end(), "Python") == project.languages.end(),
            "ignored vendor source affected detection");
    Require(project.has_security_policy, "security policy was not detected");
    Require(!project.has_readme, "nested README was mistaken for a root README");
    Require(project.dependencies.size() == 1 && project.dependencies[0] == "ftxui",
            "package dependency was not detected");

    ReadmeOptions options;
    options.project = project;
    auto markdown = ninereadme::core::RenderReadme(options);
    Require(markdown.find("fixture-app") != std::string::npos, "generated title is missing");
    Require(markdown.find("SECURITY.md") != std::string::npos, "security link is missing");
    Require(markdown.find("## Installation") == std::string::npos,
            "empty sections must not be generated");

    options.features = {"Offline", "Cross-platform"};
    options.installation = "Install the package.";
    options.template_id = "open-source";
    markdown = ninereadme::core::RenderReadme(options);
    Require(markdown.find("- Offline") != std::string::npos, "features were not rendered");
    Require(markdown.find("Install the package.") != std::string::npos,
            "installation was not rendered");

    options.custom_template = "{% include \"outside.inja\" %}";
    options.template_id = "custom";
    bool rejected_include = false;
    try {
      (void)ninereadme::core::RenderReadme(options);
    } catch (const std::exception&) {
      rejected_include = true;
    }
    Require(rejected_include, "custom template file includes must be rejected");
    options.custom_template = "# {{ name }}\n\n{{ description }}";
    Require(ninereadme::core::RenderReadme(options).starts_with("# fixture-app"),
            "valid custom template did not render");

    const auto write_root = root / "output";
    fs::create_directories(write_root);
    std::string error;
    Require(ninereadme::core::WriteReadmeSafely(write_root, "# First\n", false, false, error),
            "initial README write failed");
    Require(!ninereadme::core::WriteReadmeSafely(write_root, "# Refused\n", false, false, error),
            "existing README was overwritten without confirmation");
    Require(ninereadme::core::WriteReadmeSafely(write_root, "# Second\n", true, true, error),
            "confirmed README replacement failed");
    Require(ninereadme::core::ReadTextFile(write_root / "README.md") == "# Second\n",
            "replacement content is incorrect");
    Require(ninereadme::core::ReadTextFile(write_root / "README.md.bak") == "# First\n",
            "backup content is incorrect");
    Write(write_root / "README.md.bak", "Preserve me.\n");
    Require(!ninereadme::core::WriteReadmeSafely(write_root, "# Third\n", true, true, error),
            "existing backup should not be overwritten");
    Require(ninereadme::core::ReadTextFile(write_root / "README.md") == "# Second\n",
            "failed backup operation changed README.md");
    Require(ninereadme::core::ReadTextFile(write_root / "README.md.bak") == "Preserve me.\n",
            "failed backup operation changed the existing backup");

    const auto link_root = root / "symlink-output";
    fs::create_directories(link_root);
    Write(root / "outside.md", "Keep this file.\n");
    std::error_code symlink_error;
    fs::create_symlink(root / "outside.md", link_root / "README.md", symlink_error);
    if (!symlink_error) {
      Require(!ninereadme::core::WriteReadmeSafely(link_root, "# Unsafe\n", true, false, error),
              "README symlink replacement was not rejected");
      Require(ninereadme::core::ReadTextFile(root / "outside.md") == "Keep this file.\n",
              "README symlink target was modified");
    }

    const auto diff = ninereadme::core::MakeUnifiedDiff("# Before\n", "# After\n");
    Require(diff.find("-# Before") != std::string::npos &&
                diff.find("+# After") != std::string::npos,
            "README diff is incorrect");
  } catch (const std::exception& exception) {
    std::cerr << "FAIL: " << exception.what() << '\n';
    std::error_code ec;
    fs::remove_all(root, ec);
    return 1;
  }
  std::error_code ec;
  fs::remove_all(root, ec);
  std::cout << "All core checks passed.\n";
  return 0;
}
