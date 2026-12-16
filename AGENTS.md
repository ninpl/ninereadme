# Instrucciones para contribuir

- Mantén la aplicación en C++23 y conserva la compatibilidad con Windows, Linux y macOS.
- La inspección del proyecto debe ser de solo lectura: no ejecutes scripts, procesos de instalación ni herramientas de compilación del repositorio inspeccionado.
- Todas las escrituras del README deben pasar por `WriteReadmeSafely`; exige confirmación para reemplazarlo y nunca sigas un enlace simbólico.
- No añadas el código fuente de dependencias externas al repositorio. CMake descarga versiones fijadas dentro de `construccion/`.
- Añade pruebas centradas en la detección, la generación y las operaciones con archivos.
- En Windows, compila y ejecuta las pruebas con `cmake --preset ventanas-ninja`, `cmake --build --preset ventanas-ninja` y `ctest --preset ventanas-ninja`, usando MSVC y Ninja.
