# Contributor notes

- Keep the application in standard C++23 and preserve Windows, Linux, and macOS support.
- Keep project inspection read-only: never execute project scripts, package hooks, or build tools.
- All README writes must go through `WriteReadmeSafely`; refuse unconfirmed replacement and never follow a README symlink.
- Keep third-party source out of the repository. CMake FetchContent downloads pinned dependency versions into `build/`.
- Add focused core coverage for new detection, rendering, and filesystem behavior.
- Build with `cmake --preset windows-ninja`, `cmake --build --preset windows-ninja`, and `ctest --preset windows-ninja` on Windows with MSVC and Ninja.
