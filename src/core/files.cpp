#include "ninereadme/core/project.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace ninereadme::core {
namespace {

std::vector<std::string> Lines(const std::string& value) {
  std::vector<std::string> lines;
  std::istringstream input(value);
  std::string line;
  while (std::getline(input, line)) lines.push_back(std::move(line));
  return lines;
}

}  // namespace

bool WriteReadmeSafely(const std::filesystem::path& root,
                       const std::string& content,
                       bool overwrite,
                       bool backup,
                       std::string& error) {
  namespace fs = std::filesystem;
  std::error_code ec;
  const auto canonical_root = fs::canonical(root, ec);
  if (ec || !fs::is_directory(canonical_root, ec)) {
    error = "The project directory is not available.";
    return false;
  }

  const auto target = canonical_root / "README.md";
  const auto status = fs::symlink_status(target, ec);
  if (!ec && fs::is_symlink(status)) {
    error = "README.md is a symbolic link; refusing to replace it.";
    return false;
  }
  ec.clear();
  const bool exists = fs::exists(status);
  if (exists && !overwrite) {
    error = "README.md already exists and overwrite was not confirmed.";
    return false;
  }
  if (exists && !fs::is_regular_file(status)) {
    error = "README.md is not a regular file.";
    return false;
  }

  const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
  const auto temporary = canonical_root / (".ninereadme-" + std::to_string(nonce) + ".tmp");
  const auto displaced = canonical_root / (".ninereadme-" + std::to_string(nonce) + ".old");
  {
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
      error = "Unable to create a temporary README file.";
      return false;
    }
    output.write(content.data(), static_cast<std::streamsize>(content.size()));
    output.flush();
    if (!output) {
      fs::remove(temporary, ec);
      error = "Unable to write the generated README.";
      return false;
    }
  }

  if (exists && backup) {
    const auto backup_path = canonical_root / "README.md.bak";
    if (fs::exists(backup_path, ec)) {
      fs::remove(temporary, ec);
      error = "README.md.bak already exists; refusing to overwrite the backup.";
      return false;
    }
    fs::copy_file(target, backup_path, fs::copy_options::none, ec);
    if (ec) {
      fs::remove(temporary, ec);
      error = "Unable to create README.md.bak.";
      return false;
    }
  }

  if (exists) {
    fs::rename(target, displaced, ec);
    if (ec) {
      fs::remove(temporary, ec);
      error = "Unable to preserve the existing README before replacement.";
      return false;
    }
  }
  fs::rename(temporary, target, ec);
  if (ec) {
    if (exists) {
      std::error_code restore_error;
      fs::rename(displaced, target, restore_error);
    }
    fs::remove(temporary, ec);
    error = "Unable to install the generated README.";
    return false;
  }
  if (exists) fs::remove(displaced, ec);
  return true;
}

std::string MakeUnifiedDiff(const std::string& before, const std::string& after) {
  const auto left = Lines(before);
  const auto right = Lines(after);
  const auto n = left.size();
  const auto m = right.size();
  if (n * m > 2'000'000) return "Diff preview is limited to 2,000,000 line comparisons.\n";

  std::vector<std::vector<unsigned int>> lcs(n + 1, std::vector<unsigned int>(m + 1));
  for (std::size_t i = n; i-- > 0;) {
    for (std::size_t j = m; j-- > 0;) {
      lcs[i][j] = left[i] == right[j] ? 1 + lcs[i + 1][j + 1]
                                      : std::max(lcs[i + 1][j], lcs[i][j + 1]);
    }
  }

  std::ostringstream diff;
  diff << "--- README.md\n+++ generated README.md\n";
  std::size_t i = 0;
  std::size_t j = 0;
  while (i < n || j < m) {
    if (i < n && j < m && left[i] == right[j]) {
      diff << ' ' << left[i++] << '\n';
      ++j;
    } else if (j < m && (i == n || lcs[i][j + 1] >= lcs[i + 1][j])) {
      diff << '+' << right[j++] << '\n';
    } else {
      diff << '-' << left[i++] << '\n';
    }
  }
  return diff.str();
}

}  // namespace ninereadme::core
