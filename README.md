# NineReadme

NineReadme is a cross-platform C++23 command-line README generator. Its interactive flow uses a compact, keyboard-driven terminal interface inspired by modern developer CLIs. It detects project metadata, previews Markdown, and requires explicit confirmation before replacing an existing README.

## Features

- Interactive README generation with keyboard navigation and a live Markdown preview.
- Built-in `nineplus`, `minimal`, and `open-source` templates, plus custom Inja templates.
- Read-only project inspection for CMake/C++, Rust, JavaScript/TypeScript, Python, Go, Java, .NET, PowerShell, and shell projects.
- Non-interactive `preview`, `generate`, `inspect`, and `validate` commands.
- Semantic terminal palettes: Catppuccin Mocha, Latte, Frappé, Macchiato, Nord, Dracula, Tokyo Night, or no color. `NO_COLOR` is respected.
- Safe replacement with optional backup and a unified diff before overwrite.

Project inspection reads manifests and source filenames only. It does not run code from the inspected repository.

## Requirements

- CMake 3.25 or newer
- C++23 compiler
- Ninja and MSVC on Windows (or another CMake-supported compiler and generator)
- Network access on the first CMake configure to fetch pinned dependencies

Dependencies: [FTXUI](https://github.com/ArthurSonzogni/FTXUI), [CLI11](https://github.com/CLIUtils/CLI11), [Inja](https://github.com/pantor/inja), and [nlohmann/json](https://github.com/nlohmann/json).

## Build

### Windows (MSVC + Ninja)

```powershell
cmake --preset windows-ninja
cmake --build --preset windows-ninja
ctest --preset windows-ninja
```

Open a Visual Studio Developer PowerShell first so MSVC is on `PATH`.

### Linux and macOS

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the executable at `build/ninereadme` (or `build/Release/ninereadme.exe` with a multi-configuration generator).

## Usage

Run `ninereadme` inside a project for the interactive flow.

```sh
ninereadme --help
ninereadme inspect --root .
ninereadme templates list
ninereadme preview --root . --template nineplus --language en
ninereadme validate --root .
ninereadme generate --root . --template open-source --feature "Cross-platform" --installation "See the build instructions."
ninereadme generate --root . --overwrite --backup
ninereadme config theme catppuccin-latte
```

`generate` refuses to replace `README.md` unless `--overwrite` is supplied. Add `--backup` to preserve the previous contents as `README.md.bak`. Preview and validation write to standard output and never modify the project.

Use `--template-file path/to/template.inja` with `preview`, `validate`, or `generate` to render a custom template. Custom templates receive the project and content fields as Inja variables. Template includes and executable statements are disabled.

See `ninereadme <command> --help` for the complete list of metadata and section options.

## Configuration

The selected theme is stored in the user's configuration directory (`%APPDATA%/NineReadme/config.json` on Windows, `~/Library/Application Support/NineReadme/config.json` on macOS, and `$XDG_CONFIG_HOME/ninereadme/config.json` or `~/.config/ninereadme/config.json` on Linux). `NO_COLOR` disables color for the current process.

## License

NineReadme is distributed under the MIT License. See [LICENSE](LICENSE).
