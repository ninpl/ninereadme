#include "ninereadme/nucleo/proyecto.hpp"

#include <inja/inja.hpp>
#include <nlohmann/json.hpp>

#include <stdexcept>
#include <string>

namespace ninereadme::nucleo {
namespace {

using Json = nlohmann::json;

const char* PlantillaNineplus() {
  return R"TPL(<h1 align="center">{{ nombre }}</h1>
{% if url_logotipo != "" %}<p align="center"><img src="{{ url_logotipo }}" alt="{{ nombre }}"></p>{% endif %}
{% if descripcion != "" %}<p align="center">{{ descripcion }}</p>{% endif %}
{% if length(insignias) > 0 %}<p align="center">{% for insignia in insignias %}{{ insignia }} {% endfor %}</p>{% endif %}

{% if length(requisitos) > 0 %}**Requisitos**
{% for requisito in requisitos %}- {{ requisito }}
{% endfor %}
{% endif %}{% if length(caracteristicas) > 0 %}## Características

{% for caracteristica in caracteristicas %}- {{ caracteristica }}
{% endfor %}
{% endif %}{% if configuracion != "" %}## Configuración

{{ configuracion }}

{% endif %}{% if length(dependencias) > 0 %}## Dependencias

| Nombre | Versión | Licencia |
| --- | --- | --- |
{% for dependencia in dependencias %}| {{ dependencia }} | — | — |
{% endfor %}
{% endif %}{% if instalacion != "" %}## Instalación

{{ instalacion }}

{% endif %}{% if compilacion != "" %}## Compilación

{{ compilacion }}

{% endif %}{% if uso != "" %}## Uso

{{ uso }}

{% endif %}{% if url_descarga != "" %}## Descarga

[Descargar]({{ url_descarga }})

{% endif %}{% if length(capturas) > 0 %}## Capturas de pantalla

{% for captura in capturas %}![Captura de {{ nombre }}]({{ captura }})
{% endfor %}
{% endif %}{% if documentacion != "" %}## Documentación

{{ documentacion }}

{% endif %}{% if contribucion != "" %}## Contribuir

{{ contribucion }}

{% endif %}{% if colaboradores != "" %}## Colaboradores

{{ colaboradores }}

{% endif %}{% if length(autores) > 0 %}## Autores

{% for autor in autores %}- {{ autor }}
{% endfor %}
{% endif %}{% if length(agradecimientos) > 0 %}## Agradecimientos

{% for agradecimiento in agradecimientos %}- {{ agradecimiento }}
{% endfor %}
{% endif %}{% if tiene_politica_seguridad %}## Seguridad

Consulta [SEGURIDAD.md](SEGURIDAD.md).

{% endif %}{% if licencia != "" %}## Licencia

{{ licencia }}
{% endif %})TPL";
}

const char* PlantillaMinimalista() {
  return R"TPL(# {{ nombre }}

{% if descripcion != "" %}{{ descripcion }}

{% endif %}{% if length(insignias) > 0 %}{% for insignia in insignias %}{{ insignia }} {% endfor %}

{% endif %}{% if instalacion != "" %}## Instalación

{{ instalacion }}

{% endif %}{% if uso != "" %}## Uso

{{ uso }}

{% endif %}{% if documentacion != "" %}## Documentación

{{ documentacion }}

{% endif %}{% if licencia != "" %}## Licencia

{{ licencia }}
{% endif %})TPL";
}

const char* PlantillaCodigoAbierto() {
  return R"TPL(# {{ nombre }}

{% if descripcion != "" %}> {{ descripcion }}

{% endif %}{% if length(insignias) > 0 %}{% for insignia in insignias %}{{ insignia }} {% endfor %}

{% endif %}{% if length(caracteristicas) > 0 %}## Descripción general

{% for caracteristica in caracteristicas %}- {{ caracteristica }}
{% endfor %}
{% endif %}{% if length(requisitos) > 0 %}## Requisitos

{% for requisito in requisitos %}- {{ requisito }}
{% endfor %}
{% endif %}{% if instalacion != "" %}## Instalación

{{ instalacion }}

{% endif %}{% if compilacion != "" %}## Compilación

{{ compilacion }}

{% endif %}{% if uso != "" %}## Uso

{{ uso }}

{% endif %}{% if documentacion != "" %}## Documentación

{{ documentacion }}

{% endif %}{% if contribucion != "" %}## Contribuir

{{ contribucion }}

{% endif %}{% if length(autores) > 0 %}## Autores

{% for autor in autores %}- {{ autor }}
{% endfor %}
{% endif %}{% if length(agradecimientos) > 0 %}## Agradecimientos

{% for agradecimiento in agradecimientos %}- {{ agradecimiento }}
{% endfor %}
{% endif %}{% if tiene_politica_seguridad %}## Seguridad

Consulta [SEGURIDAD.md](SEGURIDAD.md).

{% endif %}{% if licencia != "" %}## Licencia

{{ licencia }}
{% endif %})TPL";
}

Json Modelo(const ReadmeOptions& opciones) {
  const auto& proyecto = opciones.project;
  return Json{
      {"nombre", proyecto.name}, {"descripcion", proyecto.description},
      {"version", proyecto.version}, {"autor", proyecto.author},
      {"licencia", opciones.license_text.empty() ? proyecto.license : opciones.license_text},
      {"url_repositorio", proyecto.repository_url}, {"pagina_principal", proyecto.homepage},
      {"idiomas", proyecto.languages},
      {"url_descarga", opciones.download_url.empty() ? proyecto.download_url : opciones.download_url},
      {"sistemas_compilacion", proyecto.build_systems}, {"gestores_paquetes", proyecto.package_managers},
      {"dependencias", proyecto.dependencies}, {"tiene_readme", proyecto.has_readme},
      {"tiene_politica_seguridad", proyecto.has_security_policy},
      {"url_logotipo", opciones.logo_url}, {"insignias", opciones.badges},
      {"capturas", opciones.screenshots}, {"caracteristicas", opciones.features},
      {"requisitos", opciones.requirements}, {"instalacion", opciones.installation},
      {"compilacion", opciones.build}, {"uso", opciones.usage},
      {"configuracion", opciones.configuration}, {"documentacion", opciones.documentation},
      {"contribucion", opciones.contributing}, {"autores", opciones.authors},
      {"agradecimientos", opciones.acknowledgements}, {"colaboradores", opciones.contributors},
  };
}

}  // namespace

std::string RenderReadme(const ReadmeOptions& opciones) {
  if (opciones.project.name.empty()) throw std::runtime_error("El nombre del proyecto es obligatorio.");

  std::string source;
  if (!opciones.custom_template.empty()) {
    source = opciones.custom_template;
    if (source.find("{% include") != std::string::npos ||
        source.find("{% extends") != std::string::npos ||
        source.find("{% do ") != std::string::npos) {
      throw std::runtime_error("Las plantillas personalizadas no pueden incluir archivos ni ejecutar instrucciones.");
    }
  } else if (opciones.template_id == "nineplus") {
    source = PlantillaNineplus();
  } else if (opciones.template_id == "minimalista") {
    source = PlantillaMinimalista();
  } else if (opciones.template_id == "codigo-abierto") {
    source = PlantillaCodigoAbierto();
  } else {
    throw std::runtime_error("Plantilla desconocida. Usa nineplus, minimalista, codigo-abierto o un archivo personalizado.");
  }

  inja::Environment entorno;
  const auto plantilla = entorno.parse(source);
  auto salida = entorno.render(plantilla, Modelo(opciones));
  while (!salida.empty() && salida.back() == '\n') salida.pop_back();
  salida.push_back('\n');
  return salida;
}

}  // namespace ninereadme::nucleo
