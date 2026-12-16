#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace ninereadme::core {

struct ProjectInfo {
  std::filesystem::path root;
  std::string name;
  std::string description;
  std::string version;
  std::string author;
  std::string license;
  std::string repository_url;
  std::string homepage;
  std::string download_url;
  std::vector<std::string> languages;
  std::vector<std::string> build_systems;
  std::vector<std::string> package_managers;
  std::vector<std::string> dependencies;
  bool has_readme = false;
  bool has_security_policy = false;
};

struct ReadmeOptions {
  ProjectInfo project;
  std::string template_id = "nineplus";
  std::string language = "en";
  std::string logo_url;
  std::vector<std::string> badges;
  std::vector<std::string> screenshots;
  std::vector<std::string> features;
  std::vector<std::string> requirements;
  std::string installation;
  std::string build;
  std::string usage;
  std::string configuration;
  std::string documentation;
  std::string contributing;
  std::vector<std::string> authors;
  std::vector<std::string> acknowledgements;
  std::string license_text;
  std::string download_url;
  std::string contributors;
  std::string custom_template;
};

ProjectInfo InspectProject(const std::filesystem::path& root);
std::string RenderReadme(const ReadmeOptions& options);
std::string ReadTextFile(const std::filesystem::path& path,
                         std::size_t maximum_bytes = 1024 * 1024);
bool WriteReadmeSafely(const std::filesystem::path& root,
                       const std::string& content,
                       bool overwrite,
                       bool backup,
                       std::string& error);
std::string MakeUnifiedDiff(const std::string& before,
                            const std::string& after);

}  // namespace ninereadme::core
