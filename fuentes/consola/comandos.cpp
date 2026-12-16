#include "ninereadme/consola/comandos.hpp"

#include "ninereadme/nucleo/proyecto.hpp"
#include "ninereadme/terminal/flujo.hpp"
#include "ninereadme/terminal/tema.hpp"

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace ninereadme::consola {
namespace {

namespace fs = std::filesystem;
using ninereadme::nucleo::ReadmeOptions;

struct Overrides {
  std::string name;
  std::string description;
  std::string license;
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
  command->add_option("--raiz", root_path, "Carpeta del proyecto que se inspeccionará")
      ->default_val(fs::current_path().string());
  command->add_option("--plantilla", options.template_id,
                      "Plantilla: nineplus, minimalista o codigo-abierto")
      ->check(CLI::IsMember({"nineplus", "minimalista", "codigo-abierto"}));
  command->add_option("--archivo-plantilla", values.template_file,
                      "Ruta a una plantilla Inja externa");
  command->add_option("--nombre", values.name, "Nombre del proyecto");
  command->add_option("--descripcion", values.description, "Descripción del proyecto");
  command->add_option("--licencia", values.license, "Identificador o texto de la licencia");
  command->add_option("--texto-licencia", values.license_text, "Texto de licencia que se incluirá");
  command->add_option("--url-descarga", values.download_url, "Enlace de descarga del proyecto");
  command->add_option("--colaboradores", values.contributors, "Resumen de colaboradores");
  command->add_option("--logotipo", values.logo, "Enlace o ruta relativa de una imagen");
  command->add_option("--insignia", values.badges, "Insignia Markdown (se puede repetir)");
  command->add_option("--captura", values.screenshots, "Ruta o enlace de una captura (se puede repetir)");
  command->add_option("--caracteristica", values.features, "Característica del proyecto (se puede repetir)");
  command->add_option("--requisito", values.requirements, "Requisito del proyecto (se puede repetir)");
  command->add_option("--autor", values.authors, "Autor del proyecto (se puede repetir)");
  command->add_option("--agradecimiento", values.acknowledgements,
                      "Agradecimiento (se puede repetir)");
  command->add_option("--instalacion", values.installation, "Instrucciones de instalación");
  command->add_option("--compilacion", values.build, "Instrucciones de compilación");
  command->add_option("--uso", values.usage, "Instrucciones de uso");
  command->add_option("--configuracion", values.configuration, "Instrucciones de configuración");
  command->add_option("--documentacion", values.documentation, "Enlace o texto de documentación");
  command->add_option("--contribucion", values.contributing, "Instrucciones para contribuir");
  command->add_flag("--sobrescribir", overwrite, "Permite reemplazar un README.md existente");
  command->add_flag("--copia", backup, "Guarda README.md.bak antes de reemplazarlo");
}

void ApplyOverrides(ReadmeOptions& options, const Overrides& values,
                    const fs::path& root) {
  options.project = ninereadme::nucleo::InspectProject(root);
  if (!values.name.empty()) options.project.name = values.name;
  if (!values.description.empty()) options.project.description = values.description;
  if (!values.license.empty()) options.project.license = values.license;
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
    options.template_id = "personalizada";
    options.custom_template = ninereadme::nucleo::ReadTextFile(values.template_file);
  }
}

int Inspect(const fs::path& root) {
  const auto project = ninereadme::nucleo::InspectProject(root);
  nlohmann::json result = {
      {"raiz", project.root.string()}, {"nombre", project.name},
      {"descripcion", project.description}, {"version", project.version},
      {"autor", project.author}, {"licencia", project.license},
      {"urlRepositorio", project.repository_url}, {"paginaPrincipal", project.homepage},
      {"idiomas", project.languages}, {"sistemasCompilacion", project.build_systems},
      {"gestoresPaquetes", project.package_managers}, {"dependencias", project.dependencies},
      {"tieneReadme", project.has_readme}, {"tienePoliticaSeguridad", project.has_security_policy},
  };
  std::cout << result.dump(2) << '\n';
  return 0;
}

int Generate(ReadmeOptions& options, const Overrides& values, const fs::path& root,
             bool overwrite, bool backup, bool preview_only, bool validate_only) {
  ApplyOverrides(options, values, root);
  const auto markdown = ninereadme::nucleo::RenderReadme(options);
  if (validate_only) {
    std::cout << "La plantilla es válida.\n";
    return 0;
  }
  if (preview_only) {
    std::cout << markdown;
    return 0;
  }
  std::error_code ec;
  if (fs::exists(options.project.root / "README.md", ec) && !overwrite) {
    const auto existing = ninereadme::nucleo::ReadTextFile(options.project.root / "README.md");
    std::cerr << "README.md ya existe. Usa --sobrescribir para reemplazarlo.\n"
              << ninereadme::nucleo::MakeUnifiedDiff(existing, markdown);
    return 3;
  }
  std::string error;
  if (!ninereadme::nucleo::WriteReadmeSafely(root, markdown, overwrite, backup, error)) {
    std::cerr << error << '\n';
    return 3;
  }
  std::cout << "README.md se generó correctamente.\n";
  if (backup && fs::exists(root / "README.md.bak", ec)) {
    std::cout << "Copia de respaldo: README.md.bak\n";
  }
  return 0;
}

}  // namespace

int Run(int argc, char** argv) {
  CLI::App app{"Generador interactivo de README", "ninereadme"};
  app.set_help_flag("--ayuda", "Muestra esta ayuda y termina");
  app.set_version_flag("--version", "NineReadme " NINEREADME_VERSION,
                       "Muestra la versión y termina");
  app.require_subcommand(0, 1);

  ReadmeOptions preview_options;
  Overrides preview_values;
  std::string preview_root;
  bool preview_overwrite = false;
  bool preview_backup = false;
  auto* preview = app.add_subcommand("vista-previa", "Muestra el README por la salida estándar");
  AddGenerationOptions(preview, preview_options, preview_values, preview_root,
                       preview_overwrite, preview_backup);

  ReadmeOptions generate_options;
  Overrides generate_values;
  std::string generate_root;
  bool overwrite = false;
  bool backup = false;
  auto* generate = app.add_subcommand("generar", "Genera README.md sin preguntas");
  AddGenerationOptions(generate, generate_options, generate_values, generate_root,
                       overwrite, backup);

  std::string inspect_root;
  auto* inspect = app.add_subcommand("inspeccionar", "Inspecciona el proyecto sin ejecutar su código");
  inspect->add_option("--raiz", inspect_root, "Carpeta del proyecto")
      ->default_val(fs::current_path().string());

  ReadmeOptions validate_options;
  Overrides validate_values;
  std::string validate_root;
  bool ignored_overwrite = false;
  bool ignored_backup = false;
  auto* validate = app.add_subcommand("validar", "Valida la plantilla y sus datos");
  AddGenerationOptions(validate, validate_options, validate_values, validate_root,
                       ignored_overwrite, ignored_backup);

  auto* templates = app.add_subcommand("plantillas", "Enumera o consulta las plantillas");
  templates->require_subcommand(1);
  auto* list = templates->add_subcommand("listar", "Enumera las plantillas integradas");
  std::string template_name;
  auto* info = templates->add_subcommand("informacion", "Muestra detalles de una plantilla integrada");
  info->add_option("plantilla", template_name, "Identificador de la plantilla")->required();

  std::string theme_name;
  auto* config = app.add_subcommand("configurar", "Consulta o cambia la configuración");
  auto* theme = config->add_subcommand("tema", "Elige una paleta de colores");
  theme->add_option("tema", theme_name, "Nombre del tema")->required()
      ->check(CLI::IsMember({"catppuccin-mocha", "catppuccin-latte", "catppuccin-macchiato",
                             "catppuccin-frappe", "nord", "dracula", "tokyo-night", "sin-color"}));

  CLI11_PARSE(app, argc, argv);
  try {
    if (*inspect) return Inspect(inspect_root);
    if (*preview) return Generate(preview_options, preview_values, preview_root,
                                  false, false, true, false);
    if (*generate) return Generate(generate_options, generate_values, generate_root,
                                   overwrite, backup, false, false);
    if (*validate) {
      if (validate_values.template_file.empty()) {
        for (const auto* id : {"nineplus", "minimalista", "codigo-abierto"}) {
          validate_options.template_id = id;
          ApplyOverrides(validate_options, validate_values, validate_root);
          ninereadme::nucleo::RenderReadme(validate_options);
        }
        std::cout << "Todas las plantillas integradas son válidas.\n";
        return 0;
      }
      return Generate(validate_options, validate_values, validate_root,
                      false, false, false, true);
    }
    if (*list) {
      std::cout << "nineplus\nminimalista\ncodigo-abierto\npersonalizada (usa --archivo-plantilla)\n";
      return 0;
    }
    if (*info) {
      if (template_name == "nineplus") {
        std::cout << "Nineplus: título y logotipo centrados, insignias, requisitos, dependencias, "
                     "descargas, colaboradores, seguridad y licencia.\n";
      } else if (template_name == "minimalista") {
        std::cout << "Minimalista: título, descripción, instalación, uso, documentación y licencia.\n";
      } else if (template_name == "codigo-abierto") {
        std::cout << "Código abierto: descripción, requisitos, instalación, contribuciones, autores, "
                     "seguridad y licencia.\n";
      } else {
        throw std::runtime_error("La plantilla integrada no existe.");
      }
      return 0;
    }
    if (*theme) {
      std::string error;
      if (!ninereadme::terminal::SaveThemeName(theme_name, error)) {
        std::cerr << error << '\n';
        return 4;
      }
      std::cout << "Tema de terminal seleccionado: " << theme_name << ".\n";
      return 0;
    }

    auto options = ReadmeOptions{};
    options.project = ninereadme::nucleo::InspectProject(fs::current_path());
    auto screen = ftxui::ScreenInteractive::FitComponent();
    screen.TrackMouse(false);
    screen.Loop(ninereadme::terminal::MakeGeneratorFlow(screen, std::move(options)));
    return 0;
  } catch (const std::exception& exception) {
    std::cerr << "ninereadme: " << exception.what() << '\n';
    return 2;
  }
}

}  // namespace ninereadme::consola
