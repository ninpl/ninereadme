#include "ninereadme/nucleo/proyecto.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

namespace ninereadme::nucleo {
namespace {

using Json = nlohmann::json;

std::string Trim(std::string value) {
  const auto first = value.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return {};
  const auto last = value.find_last_not_of(" \t\r\n");
  return value.substr(first, last - first + 1);
}

std::string ReadSmall(const std::filesystem::path& path) {
  try {
    return ReadTextFile(path, 1024 * 1024);
  } catch (...) {
    return {};
  }
}

std::string JsonString(const Json& value, const char* key) {
  if (!value.is_object() || !value.contains(key)) return {};
  const auto& item = value.at(key);
  if (item.is_string()) return item.get<std::string>();
  if (item.is_object() && item.contains("url") && item.at("url").is_string()) {
    return item.at("url").get<std::string>();
  }
  if (item.is_object() && item.contains("name") && item.at("name").is_string()) {
    return item.at("name").get<std::string>();
  }
  return {};
}

std::string TomlValue(const std::string& source, const std::string& key) {
  const std::regex pattern("(?:^|\\n)\\s*" + key +
                           "\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)')");
  std::smatch match;
  if (!std::regex_search(source, match, pattern)) return {};
  return match[1].matched ? match[1].str() : match[2].str();
}

void AddUnique(std::vector<std::string>& values, std::string value) {
  if (!value.empty() && std::find(values.begin(), values.end(), value) == values.end()) {
    values.push_back(std::move(value));
  }
}

std::filesystem::path GitDirectory(const std::filesystem::path& root) {
  const auto dot_git = root / ".git";
  std::error_code ec;
  if (std::filesystem::is_directory(dot_git, ec)) return dot_git;
  if (!std::filesystem::is_regular_file(dot_git, ec)) return {};
  const auto text = ReadSmall(dot_git);
  constexpr std::string_view prefix = "gitdir:";
  if (!text.starts_with(prefix)) return {};
  auto target = Trim(text.substr(prefix.size()));
  auto path = std::filesystem::path(target);
  if (path.is_relative()) path = root / path;
  return path.lexically_normal();
}

std::string GitRemote(const std::filesystem::path& root) {
  auto git = GitDirectory(root);
  if (git.empty()) return {};
  const auto config = ReadSmall(git / "config");
  std::istringstream lines(config);
  std::string line;
  bool in_origin = false;
  while (std::getline(lines, line)) {
    auto trimmed = Trim(line);
    if (trimmed.starts_with("[remote ")) {
      in_origin = trimmed == "[remote \"origin\"]";
    } else if (in_origin && trimmed.starts_with("url")) {
      const auto equals = trimmed.find('=');
      if (equals != std::string::npos) return Trim(trimmed.substr(equals + 1));
    }
  }
  return {};
}

}  // namespace

std::string ReadTextFile(const std::filesystem::path& path, std::size_t maximum_bytes) {
  std::error_code ec;
  if (!std::filesystem::is_regular_file(path, ec)) {
    throw std::runtime_error("No es un archivo normal: " + path.filename().string());
  }
  const auto size = std::filesystem::file_size(path, ec);
  if (ec || size > maximum_bytes) {
    throw std::runtime_error("El archivo es demasiado grande para inspeccionarlo: " + path.filename().string());
  }
  std::ifstream input(path, std::ios::binary);
  if (!input) throw std::runtime_error("No se pudo leer el archivo: " + path.filename().string());
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

ProjectInfo InspectProject(const std::filesystem::path& root) {
  std::error_code ec;
  const auto canonical = std::filesystem::weakly_canonical(root, ec);
  if (ec || !std::filesystem::is_directory(canonical, ec)) {
    throw std::runtime_error("La ruta del proyecto no es una carpeta legible.");
  }

  ProjectInfo info;
  info.root = canonical;
  info.name = canonical.filename().string();
  info.repository_url = GitRemote(canonical);

  if (std::filesystem::exists(canonical / "CMakeLists.txt", ec)) {
    AddUnique(info.build_systems, "CMake");
  }
  if (std::filesystem::exists(canonical / "Cargo.toml", ec)) {
    AddUnique(info.languages, "Rust");
    AddUnique(info.build_systems, "Cargo");
    AddUnique(info.package_managers, "Cargo");
    const auto toml = ReadSmall(canonical / "Cargo.toml");
    if (auto name = TomlValue(toml, "name"); !name.empty()) info.name = name;
    if (auto version = TomlValue(toml, "version"); !version.empty()) info.version = version;
    if (auto description = TomlValue(toml, "description"); !description.empty()) info.description = description;
    if (auto license = TomlValue(toml, "license"); !license.empty()) info.license = license;
    info.author = TomlValue(toml, "authors");
  }
  if (std::filesystem::exists(canonical / "package.json", ec)) {
    AddUnique(info.languages, "JavaScript / TypeScript");
    AddUnique(info.package_managers,
              std::filesystem::exists(canonical / "pnpm-lock.yaml", ec) ? "pnpm" :
              std::filesystem::exists(canonical / "yarn.lock", ec) ? "Yarn" :
              std::filesystem::exists(canonical / "bun.lockb", ec) ? "Bun" : "npm");
    try {
      const auto package = Json::parse(ReadSmall(canonical / "package.json"));
      if (auto value = JsonString(package, "name"); !value.empty()) info.name = value;
      if (auto value = JsonString(package, "description"); !value.empty()) info.description = value;
      if (auto value = JsonString(package, "version"); !value.empty()) info.version = value;
      if (auto value = JsonString(package, "author"); !value.empty()) info.author = value;
      if (auto value = JsonString(package, "license"); !value.empty()) info.license = value;
      if (auto value = JsonString(package, "homepage"); !value.empty()) info.homepage = value;
      const auto repository = JsonString(package, "repository");
      if (!repository.empty() && info.repository_url.empty()) info.repository_url = repository;
      if (package.contains("dependencies") && package.at("dependencies").is_object()) {
        for (auto it = package.at("dependencies").begin(); it != package.at("dependencies").end(); ++it) {
          AddUnique(info.dependencies, it.key());
        }
      }
    } catch (const std::exception&) {
      // Se ignoran los manifiestos inválidos; la inspección nunca ejecuta código del proyecto.
    }
  }
  if (std::filesystem::exists(canonical / "pyproject.toml", ec) ||
      std::filesystem::exists(canonical / "requirements.txt", ec)) {
    AddUnique(info.languages, "Python");
    AddUnique(info.package_managers,
              std::filesystem::exists(canonical / "uv.lock", ec) ? "uv" :
              std::filesystem::exists(canonical / "poetry.lock", ec) ? "Poetry" : "pip");
    const auto pyproject = ReadSmall(canonical / "pyproject.toml");
    if (auto value = TomlValue(pyproject, "name"); !value.empty()) info.name = value;
    if (auto value = TomlValue(pyproject, "description"); !value.empty()) info.description = value;
    if (auto value = TomlValue(pyproject, "version"); !value.empty()) info.version = value;
    if (auto value = TomlValue(pyproject, "license"); !value.empty()) info.license = value;
    if (auto value = TomlValue(pyproject, "authors"); !value.empty()) info.author = value;
  }
  if (std::filesystem::exists(canonical / "go.mod", ec)) {
    AddUnique(info.languages, "Go");
    AddUnique(info.build_systems, "Módulos de Go");
    AddUnique(info.package_managers, "Módulos de Go");
    const auto go_mod = ReadSmall(canonical / "go.mod");
    std::istringstream lines(go_mod);
    std::string first;
    if (std::getline(lines, first) && first.starts_with("module ")) {
      info.repository_url = info.repository_url.empty() ? Trim(first.substr(7)) : info.repository_url;
    }
  }
  if (std::filesystem::exists(canonical / "pom.xml", ec) ||
      std::filesystem::exists(canonical / "build.gradle", ec) ||
      std::filesystem::exists(canonical / "build.gradle.kts", ec)) {
    AddUnique(info.languages, "Java");
    AddUnique(info.build_systems, std::filesystem::exists(canonical / "pom.xml", ec) ? "Maven" : "Gradle");
  }
  const std::set<std::string> ignored_dirs = {".git", ".svn", ".hg", "build", "construccion", "out", "salida", "target", "node_modules", "vendor", "dist", ".venv", "venv", "packages", "bin", "obj"};
  const std::set<std::string> source_exts = {".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".hxx", ".cs", ".py", ".java", ".js", ".jsx", ".ts", ".tsx", ".go", ".ps1", ".psm1", ".sh", ".bash"};
  std::filesystem::recursive_directory_iterator iterator(canonical, std::filesystem::directory_options::skip_permission_denied, ec), end;
  for (; iterator != end; iterator.increment(ec)) {
    if (ec) { ec.clear(); continue; }
    const auto& entry = *iterator;
    if (entry.is_symlink(ec)) { if (entry.is_directory(ec)) iterator.disable_recursion_pending(); continue; }
    if (entry.is_directory(ec)) {
      if (iterator.depth() >= 4 || ignored_dirs.contains(entry.path().filename().string())) iterator.disable_recursion_pending();
      continue;
    }
    if (!entry.is_regular_file(ec)) continue;
    const auto filename = entry.path().filename().string();
    const auto extension = entry.path().extension().string();
    if (extension == ".ps1" || extension == ".psm1") {
      AddUnique(info.languages, "PowerShell");
    } else if (extension == ".sh" || extension == ".bash") {
      AddUnique(info.languages, "Shell");
    } else if (extension == ".sln" || extension == ".csproj") {
      AddUnique(info.languages, "C#");
      AddUnique(info.build_systems, ".NET");
    } else if (extension == ".cs" && std::filesystem::exists(canonical / "Packages/manifest.json", ec)) {
      AddUnique(info.languages, "C#");
      AddUnique(info.build_systems, "Unity");
    }
    if (source_exts.contains(extension)) {
      if (extension == ".c") AddUnique(info.languages, "C");
      if (extension == ".cc" || extension == ".cpp" || extension == ".cxx" || extension == ".hpp" || extension == ".hxx") AddUnique(info.languages, "C++");
      if (extension == ".py") AddUnique(info.languages, "Python");
      if (extension == ".java") AddUnique(info.languages, "Java");
      if (extension == ".js" || extension == ".jsx" || extension == ".ts" || extension == ".tsx") AddUnique(info.languages, "JavaScript / TypeScript");
      if (extension == ".go") AddUnique(info.languages, "Go");
      if (extension == ".cs") AddUnique(info.languages, "C#");
    }
    const bool root_file = entry.path().parent_path() == canonical;
    if (root_file && (filename == "LICENCIA" || filename == "LICENSE" || filename.starts_with("LICENSE."))) {
      if (info.license.empty()) {
        const auto license = ReadSmall(entry.path());
        if (license.find("MIT License") != std::string::npos || license.find("Licencia MIT") != std::string::npos) info.license = "MIT";
        else if (license.find("Apache License") != std::string::npos || license.find("Licencia Apache") != std::string::npos) info.license = "Apache-2.0";
        else if (license.find("GNU GENERAL PUBLIC LICENSE") != std::string::npos || license.find("LICENCIA PÚBLICA GENERAL DE GNU") != std::string::npos) info.license = "GPL";
        else info.license = "Consulta " + filename;
      }
    }
    if (root_file && (filename == "README.md" || filename == "README.MD" || filename == "LEEME.md" || filename == "LEEME.MD")) info.has_readme = true;
    if (root_file && (filename == "SEGURIDAD.md" || filename == "SECURITY.md")) info.has_security_policy = true;
  }
  return info;
}

}  // namespace ninereadme::nucleo
