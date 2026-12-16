#include "ninereadme/nucleo/proyecto.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using ninereadme::nucleo::ReadmeOptions;

void Require(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

void Write(const fs::path& path, const std::string& value) {
  fs::create_directories(path.parent_path());
  std::ofstream salida(path, std::ios::binary);
  salida << value;
  if (!salida) throw std::runtime_error("No se pudo escribir el archivo de prueba.");
}

int main() {
  const auto token = std::chrono::steady_clock::now().time_since_epoch().count();
  const auto root = fs::temp_directory_path() / ("ninereadme-pruebas-" + std::to_string(token));
  fs::create_directories(root);
  try {
    Write(root / "package.json",
          R"({"name":"aplicacion-prueba","version":"2.4.1","description":"Descripción de prueba","license":"MIT","author":"Autora de prueba","repository":{"type":"git","url":"https://example.test/fixture.git"},"dependencies":{"ftxui":"1.0"}})");
    Write(root / "fuentes" / "main.cpp", "int main() { return 0; }\n");
    Write(root / "examples" / "README.md", "Un README de ejemplo.\n");
    Write(root / "examples" / "SEGURIDAD.md", "Política de ejemplo.\n");
    Write(root / "vendor" / "ignored.py", "print('not project source')\n");
    Write(root / "construccion" / "ignorado.py", "print('código generado')\n");
    Write(root / "SEGURIDAD.md", "Instrucciones para informar de problemas de seguridad.\n");
    Write(root / "LICENCIA", "Licencia MIT\n");

    auto project = ninereadme::nucleo::InspectProject(root);
    Require(project.name == "aplicacion-prueba", "no se detectó el nombre del proyecto");
    Require(project.description == "Descripción de prueba", "no se detectó la descripción");
    Require(project.version == "2.4.1", "no se detectó la versión");
    Require(project.license == "MIT", "no se detectó la licencia");
    Require(project.author == "Autora de prueba", "no se detectó la autora");
    Require(project.repository_url == "https://example.test/fixture.git", "no se detectó el enlace del repositorio");
    Require(project.languages.size() >= 2 &&
                std::find(project.languages.begin(), project.languages.end(), "C++") != project.languages.end(),
            "no se detectó el lenguaje del código fuente");
    Require(std::find(project.languages.begin(), project.languages.end(), "Python") == project.languages.end(),
            "el código externo ignorado alteró la detección");
    Require(project.has_security_policy, "no se detectó la política de seguridad");
    Require(!project.has_readme, "se confundió un README anidado con el principal");
    Require(project.dependencies.size() == 1 && project.dependencies[0] == "ftxui",
            "no se detectó la dependencia del paquete");

    ReadmeOptions options;
    options.project = project;
    auto markdown = ninereadme::nucleo::RenderReadme(options);
    Require(markdown.find("aplicacion-prueba") != std::string::npos, "falta el título generado");
    Require(markdown.find("SEGURIDAD.md") != std::string::npos, "falta el enlace de seguridad");
    Require(markdown.find("## Instalación") == std::string::npos,
            "no deben generarse secciones vacías");

    options.features = {"Sin conexión", "Multiplataforma"};
    options.installation = "Instala el paquete.";
    options.template_id = "codigo-abierto";
    markdown = ninereadme::nucleo::RenderReadme(options);
    Require(markdown.find("- Sin conexión") != std::string::npos, "no se generaron las características");
    Require(markdown.find("Instala el paquete.") != std::string::npos,
            "no se generaron las instrucciones de instalación");

    options.custom_template = "{% include \"externa.inja\" %}";
    options.template_id = "personalizada";
    bool rejected_include = false;
    try {
      (void)ninereadme::nucleo::RenderReadme(options);
    } catch (const std::exception&) {
      rejected_include = true;
    }
    Require(rejected_include, "se deben rechazar las inclusiones de plantillas");
    options.custom_template = "# {{ nombre }}\n\n{{ descripcion }}";
    Require(ninereadme::nucleo::RenderReadme(options).starts_with("# aplicacion-prueba"),
            "no se procesó la plantilla personalizada");

    const auto write_root = root / "salida";
    fs::create_directories(write_root);
    std::string error;
    Require(ninereadme::nucleo::WriteReadmeSafely(write_root, "# Primero\n", false, false, error),
            "falló la escritura inicial del README");
    Require(!ninereadme::nucleo::WriteReadmeSafely(write_root, "# Rechazado\n", false, false, error),
            "se reemplazó el README sin confirmación");
    Require(ninereadme::nucleo::WriteReadmeSafely(write_root, "# Segundo\n", true, true, error),
            "falló el reemplazo confirmado del README");
    Require(ninereadme::nucleo::ReadTextFile(write_root / "README.md") == "# Segundo\n",
            "el contenido reemplazado no coincide");
    Require(ninereadme::nucleo::ReadTextFile(write_root / "README.md.bak") == "# Primero\n",
            "el contenido de la copia no coincide");
    Write(write_root / "README.md.bak", "Conservar este archivo.\n");
    Require(!ninereadme::nucleo::WriteReadmeSafely(write_root, "# Tercero\n", true, true, error),
            "se sobrescribió una copia de respaldo existente");
    Require(ninereadme::nucleo::ReadTextFile(write_root / "README.md") == "# Segundo\n",
            "un error en la copia modificó README.md");
    Require(ninereadme::nucleo::ReadTextFile(write_root / "README.md.bak") == "Conservar este archivo.\n",
            "un error en la copia modificó la copia existente");

    const auto link_root = root / "symlink-salida";
    fs::create_directories(link_root);
    Write(root / "externo.md", "Conservar este archivo.\n");
    std::error_code symlink_error;
    fs::create_symlink(root / "externo.md", link_root / "README.md", symlink_error);
    if (!symlink_error) {
      Require(!ninereadme::nucleo::WriteReadmeSafely(link_root, "# Inseguro\n", true, false, error),
              "no se rechazó el reemplazo del enlace simbólico");
      Require(ninereadme::nucleo::ReadTextFile(root / "externo.md") == "Conservar este archivo.\n",
              "se modificó el destino del enlace simbólico");
    }

    const auto diff = ninereadme::nucleo::MakeUnifiedDiff("# Antes\n", "# Después\n");
    Require(diff.find("-# Antes") != std::string::npos &&
                diff.find("+# Después") != std::string::npos,
            "las diferencias del README no son correctas");
  } catch (const std::exception& exception) {
    std::cerr << "ERROR: " << exception.what() << '\n';
    std::error_code ec;
    fs::remove_all(root, ec);
    return 1;
  }
  std::error_code ec;
  fs::remove_all(root, ec);
  std::cout << "Todas las pruebas del núcleo han pasado.\n";
  return 0;
}
