# NineReadme

NineReadme es un generador de archivos README multiplataforma, escrito en C++23. Su asistente ofrece una experiencia de terminal compacta y manejable con teclado. Detecta los datos del proyecto, muestra una vista previa del Markdown y pide confirmación antes de reemplazar un README existente.

## Funciones

- Generación interactiva con navegación por teclado y vista previa del Markdown.
- Plantillas integradas `nineplus`, `minimalista` y `codigo-abierto`, además de plantillas Inja personalizadas.
- Inspección de proyectos CMake/C++, Rust, JavaScript/TypeScript, Python, Go, Java, .NET, PowerShell y Shell.
- Comandos para previsualizar, generar, inspeccionar y validar sin interacción.
- Paletas Catppuccin Mocha, Latte, Frappé y Macchiato; también Nord, Dracula, Tokyo Night y modo sin color. Respeta `NO_COLOR`.
- Reemplazo seguro con copia de respaldo opcional y diferencias antes de sobrescribir.
- Selector múltiple de secciones opcionales y respuestas anteriores contraídas para conservar espacio en terminales pequeñas.

La inspección solo lee manifiestos y nombres de archivos. Nunca ejecuta código del proyecto inspeccionado.

## Requisitos

- CMake 3.25 o posterior.
- Compilador compatible con C++23.
- Ninja y MSVC en Windows, u otro compilador y generador compatibles con CMake.
- Acceso a Internet durante la primera configuración de CMake para descargar las dependencias fijadas.

Dependencias: [FTXUI](https://github.com/ArthurSonzogni/FTXUI), [CLI11](https://github.com/CLIUtils/CLI11), [Inja](https://github.com/pantor/inja) y [nlohmann/json](https://github.com/nlohmann/json).

## Compilación

### Windows con MSVC y Ninja

```powershell
cmake --preset ventanas-ninja
cmake --build --preset ventanas-ninja
ctest --preset ventanas-ninja
```

Abre una consola para desarrolladores de Visual Studio antes de ejecutar estos comandos.

### Linux y macOS

```sh
cmake -S . -B construccion -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build construccion
ctest --test-dir construccion --output-on-failure
```

El ejecutable queda en `construccion/ninereadme` o `construccion/Release/ninereadme.exe`, según el generador.

## Uso

Ejecuta `ninereadme` dentro de un proyecto para abrir el asistente interactivo.

```sh
ninereadme --ayuda
ninereadme inspeccionar --raiz .
ninereadme plantillas listar
ninereadme vista-previa --raiz . --plantilla nineplus
ninereadme validar --raiz .
ninereadme generar --raiz . --plantilla codigo-abierto --caracteristica "Multiplataforma" --instalacion "Consulta las instrucciones de compilación."
ninereadme generar --raiz . --sobrescribir --copia
ninereadme configurar tema catppuccin-latte
```

`generar` no reemplaza `README.md` sin `--sobrescribir`. Añade `--copia` para guardar el contenido anterior en `README.md.bak`. La vista previa y la validación escriben en la salida estándar y no modifican el proyecto.

Usa `--archivo-plantilla ruta/plantilla.inja` con `vista-previa`, `validar` o `generar` para emplear una plantilla personalizada. Las plantillas reciben los datos del proyecto y las secciones como variables en español. Las inclusiones y las instrucciones ejecutables están deshabilitadas.

Consulta `ninereadme <comando> --ayuda` para ver las opciones de metadatos y secciones.

## Configuración

El tema elegido se guarda en la carpeta de configuración del usuario: `%APPDATA%/NineReadme/configuracion.json` en Windows, `~/Library/Application Support/NineReadme/configuracion.json` en macOS, y `$XDG_CONFIG_HOME/ninereadme/configuracion.json` o `~/.config/ninereadme/configuracion.json` en Linux. `NO_COLOR` desactiva los colores en el proceso actual.

## Licencia

NineReadme se distribuye bajo la licencia MIT. Consulta [LICENCIA](LICENCIA).
