#include "ninereadme/core/project.hpp"

#include <inja/inja.hpp>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace ninereadme::core {
namespace {

using Json = nlohmann::json;

const char* NineplusTemplate() {
  return R"TPL({% if language == "es" %}
<h1 align="center">{{ name }}</h1>
{% if logo_url != "" %}<p align="center"><img src="{{ logo_url }}" alt="{{ name }}"></p>{% endif %}
{% if description != "" %}<p align="center">{{ description }}</p>{% endif %}
{% if length(badges) > 0 %}<p align="center">{% for badge in badges %}{{ badge }} {% endfor %}</p>{% endif %}

{% if length(requirements) > 0 %}**Requisitos**
{% for item in requirements %}- {{ item }}
{% endfor %}
{% endif %}{% if configuration != "" %}## `Configuración`

{{ configuration }}

{% endif %}{% if length(dependencies) > 0 %}## `Dependencias`

| Nombre | Versión | Licencia |
| --- | --- | --- |
{% for item in dependencies %}| {{ item }} | — | — |
{% endfor %}
{% endif %}{% if installation != "" %}## `Instalación`

{{ installation }}

{% endif %}{% if build != "" %}## `Compilación`

{{ build }}

{% endif %}{% if usage != "" %}## `Uso`

{{ usage }}

{% endif %}{% if download_url != "" %}## `Descargar`

[Descargar]({{ download_url }})

{% endif %}{% if documentation != "" %}## `Documentación`

{{ documentation }}

{% endif %}{% if contributors != "" %}## `Colaboradores`

{{ contributors }}

{% endif %}{% if length(authors) > 0 %}## `Autores`

{% for item in authors %}- {{ item }}
{% endfor %}
{% endif %}{% if length(acknowledgements) > 0 %}## `Agradecimientos`

{% for item in acknowledgements %}- {{ item }}
{% endfor %}
{% endif %}{% if has_security_policy %}## `Política de seguridad`

Consulta [SECURITY.md](SECURITY.md).

{% endif %}{% if license != "" %}## `Licencia`

{{ license }}
{% endif %}
{% else %}
<h1 align="center">{{ name }}</h1>
{% if logo_url != "" %}<p align="center"><img src="{{ logo_url }}" alt="{{ name }}"></p>{% endif %}
{% if description != "" %}<p align="center">{{ description }}</p>{% endif %}
{% if length(badges) > 0 %}<p align="center">{% for badge in badges %}{{ badge }} {% endfor %}</p>{% endif %}

{% if length(requirements) > 0 %}**Requirements**
{% for item in requirements %}- {{ item }}
{% endfor %}
{% endif %}{% if length(features) > 0 %}## Features

{% for item in features %}- {{ item }}
{% endfor %}
{% endif %}{% if configuration != "" %}## Configuration

{{ configuration }}

{% endif %}{% if length(dependencies) > 0 %}## Dependencies

| Name | Version | License |
| --- | --- | --- |
{% for item in dependencies %}| {{ item }} | — | — |
{% endfor %}
{% endif %}{% if installation != "" %}## Installation

{{ installation }}

{% endif %}{% if build != "" %}## Build

{{ build }}

{% endif %}{% if usage != "" %}## Usage

{{ usage }}

{% endif %}{% if download_url != "" %}## Download

[Download]({{ download_url }})

{% endif %}{% if contributors != "" %}## Contributors

{{ contributors }}

{% endif %}{% if documentation != "" %}## Documentation

{{ documentation }}

{% endif %}{% if length(screenshots) > 0 %}## Screenshots

{% for item in screenshots %}![{{ name }} screenshot]({{ item }})
{% endfor %}
{% endif %}{% if contributing != "" %}## Contributing

{{ contributing }}

{% endif %}{% if length(authors) > 0 %}## Authors

{% for item in authors %}- {{ item }}
{% endfor %}
{% endif %}{% if length(acknowledgements) > 0 %}## Acknowledgements

{% for item in acknowledgements %}- {{ item }}
{% endfor %}
{% endif %}{% if has_security_policy %}## Security Policy

See [SECURITY.md](SECURITY.md).

{% endif %}{% if license != "" %}## License

{{ license }}
{% endif %}
{% endif %})TPL";
}

const char* MinimalTemplate() {
  return R"TPL(# {{ name }}

{% if description != "" %}{{ description }}

{% endif %}{% if length(badges) > 0 %}{% for badge in badges %}{{ badge }} {% endfor %}

{% endif %}{% if installation != "" %}## Installation

{{ installation }}

{% endif %}{% if usage != "" %}## Usage

{{ usage }}

{% endif %}{% if documentation != "" %}## Documentation

{{ documentation }}

{% endif %}{% if license != "" %}## License

{{ license }}
{% endif %})TPL";
}

const char* OpenSourceTemplate() {
  return R"TPL(# {{ name }}

{% if description != "" %}> {{ description }}

{% endif %}{% if length(badges) > 0 %}{% for badge in badges %}{{ badge }} {% endfor %}

{% endif %}{% if length(features) > 0 %}## Overview

{% for item in features %}- {{ item }}
{% endfor %}
{% endif %}{% if length(requirements) > 0 %}## Prerequisites

{% for item in requirements %}- {{ item }}
{% endfor %}
{% endif %}{% if installation != "" %}## Installation

{{ installation }}

{% endif %}{% if build != "" %}## Build

{{ build }}

{% endif %}{% if usage != "" %}## Usage

{{ usage }}

{% endif %}{% if documentation != "" %}## Documentation

{{ documentation }}

{% endif %}{% if contributing != "" %}## Contributing

{{ contributing }}

{% endif %}{% if length(authors) > 0 %}## Authors

{% for item in authors %}- {{ item }}
{% endfor %}
{% endif %}{% if length(acknowledgements) > 0 %}## Acknowledgements

{% for item in acknowledgements %}- {{ item }}
{% endfor %}
{% endif %}{% if has_security_policy %}## Security Policy

See [SECURITY.md](SECURITY.md).

{% endif %}{% if license != "" %}## License

{{ license }}
{% endif %})TPL";
}

Json Model(const ReadmeOptions& options) {
  const auto& project = options.project;
  return Json{
      {"name", project.name}, {"description", project.description},
      {"version", project.version}, {"author", project.author},
      {"license", options.license_text.empty() ? project.license : options.license_text},
      {"repository_url", project.repository_url},
      {"homepage", project.homepage}, {"languages", project.languages},
      {"download_url", options.download_url.empty() ? project.download_url : options.download_url},
      {"build_systems", project.build_systems}, {"package_managers", project.package_managers},
      {"dependencies", project.dependencies}, {"has_readme", project.has_readme},
      {"has_security_policy", project.has_security_policy},
      {"logo_url", options.logo_url}, {"badges", options.badges},
      {"screenshots", options.screenshots}, {"features", options.features},
      {"requirements", options.requirements}, {"installation", options.installation},
      {"build", options.build}, {"usage", options.usage},
      {"configuration", options.configuration}, {"documentation", options.documentation},
      {"contributing", options.contributing}, {"authors", options.authors},
      {"acknowledgements", options.acknowledgements}, {"language", options.language},
      {"contributors", options.contributors},
  };
}

}  // namespace

std::string RenderReadme(const ReadmeOptions& options) {
  if (options.project.name.empty()) throw std::runtime_error("A project name is required.");
  if (options.language != "en" && options.language != "es") {
    throw std::runtime_error("Language must be 'en' or 'es'.");
  }

  std::string source;
  if (!options.custom_template.empty()) {
    source = options.custom_template;
    if (source.find("{% include") != std::string::npos ||
        source.find("{% extends") != std::string::npos ||
        source.find("{% do ") != std::string::npos) {
      throw std::runtime_error("Custom template includes and executable statements are not allowed.");
    }
  } else if (options.template_id == "nineplus") {
    source = NineplusTemplate();
  } else if (options.template_id == "minimal") {
    source = MinimalTemplate();
  } else if (options.template_id == "open-source") {
    source = OpenSourceTemplate();
  } else {
    throw std::runtime_error("Unknown template. Use nineplus, minimal, open-source, or a custom template file.");
  }

  inja::Environment environment;
  const auto parsed = environment.parse(source);
  auto output = environment.render(parsed, Model(options));
  while (!output.empty() && output.back() == '\n') output.pop_back();
  output.push_back('\n');
  return output;
}

}  // namespace ninereadme::core
