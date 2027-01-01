# Copy Verifier

Read-only desktop application to check that a backup is complete and valid. It compares a source folder against a target folder and presents a clear report of any issues.

- **Project / executable:** `copy-verifier`
- **Application ID (reverse-DNS):** `io.github.diocesishispaniarum7.CopyVerifier`
- **Version:** `2.0.0`
- **Target platforms:** Linux, Windows
- **UI stack:** Qt Quick (QML) + C++17
- **License:** MIT (SPDX: `MIT`)
- **Languages:** English (default), Spanish (`es`), Catalan (`ca`) — switchable in Settings

## What it detects

- Missing files in the target.
- Extra files present only in the target.
- Size mismatches.
- Empty (0-byte) files.
- Content mismatches using SHA-256 (optional).
- Read errors.

## Usage (2.0)

1. **Source:** pick the local folder you want to verify.
2. **Destination:** choose `Folder`, `USB / external drive`, or `Google Drive / OneDrive` (synced local folder) and select the folder to compare.
3. Press **Verify copy** and optionally export the report as a `.txt` file.

Change the interface language (**English**, **Español**, **Català**) anytime from **Settings**.

## Project structure

```text
copy-verifier/
├── CMakeLists.txt
├── CMakePresets.json
├── .clang-format
├── .clang-tidy
├── .github/                 # CI, release workflows, templates, dependabot
├── src/
│   ├── main.cpp
│   ├── core/                # Business logic (no GUI, static library)
│   ├── ui/                  # UI controllers (translation manager)
│   └── qml/                 # QML module (CopyVerifier) and components/
├── platform/                # OS-specific code (Linux/Windows)
├── translations/            # copy-verifier_es.ts, copy-verifier_ca.ts
├── assets/icons/            # Source icons (svg, png, ico)
├── packaging/               # Desktop entry, AppStream XML, build/deploy scripts
├── installer/               # Windows NSIS installer script
├── tests/core/              # Qt Test unit tests
└── scripts/                 # Helper CLI verification script
```

## Requirements

- Qt 6.7 or newer (Core, Gui, Qml, Quick, QuickControls2, QuickDialogs2, Concurrent, LinguistTools)
- CMake 3.21 or newer and Ninja
- C++17 compiler

## Build and test

```bash
cmake --preset release
cmake --build --preset release
./build/release/copy-verifier
```

Development build with tests:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
clang-format --style=file --dry-run -Werror $(git ls-files '*.cpp' '*.h')
```

## CLI mode

```bash
./build/release/copy-verifier --verificar ORIGIN DESTINATION [--hash] [--excluir-ocultos]
```

Exit codes: `0` = no issues, `1` = issues found, `2` = error.

## Packaging

Artifacts are written to `dist/`:

- Linux AppImage: `./packaging/build-appimage.sh`
- Windows portable ZIP and NSIS installer (cross-compiled from Linux): `./packaging/build-windows.sh`
- Windows installer (on Windows with NSIS): `packaging/build-windows-installer.ps1`

## License

Distributed under the MIT License. See [LICENSE](LICENSE).

## Author & contact

- Juan Miguel Martin
- diocesis.hispaniarum7@gmail.com
