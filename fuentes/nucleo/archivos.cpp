#include "ninereadme/nucleo/proyecto.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace ninereadme::nucleo {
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
    error = "La carpeta del proyecto no está disponible.";
    return false;
  }

  const auto target = canonical_root / "README.md";
  const auto status = fs::symlink_status(target, ec);
  if (!ec && fs::is_symlink(status)) {
    error = "README.md es un enlace simbólico; se cancela el reemplazo.";
    return false;
  }
  ec.clear();
  const bool exists = fs::exists(status);
  if (exists && !overwrite) {
    error = "README.md ya existe y no se confirmó su reemplazo.";
    return false;
  }
  if (exists && !fs::is_regular_file(status)) {
    error = "README.md no es un archivo normal.";
    return false;
  }

  const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
  const auto temporary = canonical_root / (".ninereadme-" + std::to_string(nonce) + ".tmp");
  const auto displaced = canonical_root / (".ninereadme-" + std::to_string(nonce) + ".old");
  {
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
      error = "No se pudo crear un archivo temporal para el README.";
      return false;
    }
    output.write(content.data(), static_cast<std::streamsize>(content.size()));
    output.flush();
    if (!output) {
      fs::remove(temporary, ec);
      error = "No se pudo escribir el README generado.";
      return false;
    }
  }

  if (exists && backup) {
    const auto backup_path = canonical_root / "README.md.bak";
    if (fs::exists(backup_path, ec)) {
      fs::remove(temporary, ec);
      error = "README.md.bak ya existe; se cancela el reemplazo de la copia.";
      return false;
    }
    fs::copy_file(target, backup_path, fs::copy_options::none, ec);
    if (ec) {
      fs::remove(temporary, ec);
      error = "No se pudo crear README.md.bak.";
      return false;
    }
  }

  if (exists) {
    fs::rename(target, displaced, ec);
    if (ec) {
      fs::remove(temporary, ec);
      error = "No se pudo conservar el README existente antes de reemplazarlo.";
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
    error = "No se pudo guardar el README generado.";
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
  if (n * m > 2'000'000) return "La vista de diferencias está limitada a 2.000.000 de comparaciones de líneas.\n";

  std::vector<std::vector<unsigned int>> lcs(n + 1, std::vector<unsigned int>(m + 1));
  for (std::size_t i = n; i-- > 0;) {
    for (std::size_t j = m; j-- > 0;) {
      lcs[i][j] = left[i] == right[j] ? 1 + lcs[i + 1][j + 1]
                                      : std::max(lcs[i + 1][j], lcs[i][j + 1]);
    }
  }

  std::ostringstream diff;
  diff << "--- README.md\n+++ README.md generado\n";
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

}  // namespace ninereadme::nucleo
