cmake_minimum_required(VERSION 3.25)

project(NineReadme VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)

set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FTXUI_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(CLI11_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE INTERNAL "" FORCE)
set(INJA_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(INJA_INSTALL OFF CACHE BOOL "" FORCE)
set(INJA_EXPORT OFF CACHE BOOL "" FORCE)
set(INJA_USE_EMBEDDED_JSON OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v7.0.3
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(ftxui)

FetchContent_Declare(
  cli11
  GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
  GIT_TAG v2.7.2
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(cli11)

FetchContent_Declare(
  json
  URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
  URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
)
FetchContent_MakeAvailable(json)

FetchContent_Declare(
  inja
  GIT_REPOSITORY https://github.com/pantor/inja.git
  GIT_TAG v3.5.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(inja)

add_executable(ninereadme
  fuentes/main.cpp
  fuentes/nucleo/detector.cpp
  fuentes/nucleo/generador.cpp
  fuentes/nucleo/archivos.cpp
  fuentes/consola/comandos.cpp
  fuentes/terminal/tema.cpp
  fuentes/terminal/flujo.cpp
)

target_compile_features(ninereadme PRIVATE cxx_std_23)
target_compile_definitions(ninereadme PRIVATE NINEREADME_VERSION="${PROJECT_VERSION}")
target_link_libraries(ninereadme PRIVATE ftxui::screen ftxui::dom ftxui::component)
target_link_libraries(ninereadme PRIVATE CLI11::CLI11 nlohmann_json::nlohmann_json pantor::inja)
target_include_directories(ninereadme PRIVATE incluir)

if(MSVC)
  target_compile_options(ninereadme PRIVATE /W4 /permissive- /utf-8)
else()
  target_compile_options(ninereadme PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS ninereadme RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
  add_executable(pruebas_ninereadme
    pruebas/pruebas_nucleo.cpp
    fuentes/nucleo/detector.cpp
    fuentes/nucleo/generador.cpp
    fuentes/nucleo/archivos.cpp
  )
  target_compile_features(pruebas_ninereadme PRIVATE cxx_std_23)
  target_include_directories(pruebas_ninereadme PRIVATE incluir)
  target_link_libraries(pruebas_ninereadme PRIVATE nlohmann_json::nlohmann_json pantor::inja)
  if(MSVC)
    target_compile_options(pruebas_ninereadme PRIVATE /W4 /permissive- /utf-8)
  else()
    target_compile_options(pruebas_ninereadme PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  add_test(NAME pruebas-nucleo COMMAND pruebas_ninereadme)
endif()
