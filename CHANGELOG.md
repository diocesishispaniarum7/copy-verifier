# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [2.0.0] - 2026-12-27

### Changed
- Renamed application and repository to **Copy Verifier** (`copy-verifier`) with reverse-DNS ID `io.github.diocesishispaniarum7.CopyVerifier`.
- Reorganized project structure following the Qt 6 C++ guide (`src/core`, `src/ui`, `src/qml/components`, `platform`, `assets/icons`, `tests/core`).
- Migrated build to modern Qt 6 CMake (`qt_standard_project_setup`, `qt_add_qml_module`, `qt_add_resources`, `qt_add_translations`, `qt_generate_deploy_qml_app_script`, `CPack`, `CMakePresets.json`).
- Default interface language is now English, with runtime switching in Settings between English, Spanish, and Catalan.
- Unified single-panel verification workflow supporting folder, USB/external drive, and synced cloud folder targets.
- Fixed progress bar updates during verification via queued signal delivery.
- Rebuilt Linux (AppImage) and Windows (portable ZIP and NSIS setup) artifacts under `dist/` with the `copy-verifier-2.0.0-*` naming scheme.

### Added
- Catalan (`ca`) translation (`translations/copy-verifier_ca.ts`) alongside updated Spanish (`translations/copy-verifier_es.ts`).
- Unit test suite (`tests/core/comparator_test.cpp`) integrated with CTest.
- AppStream metadata (`io.github.diocesishispaniarum7.CopyVerifier.metainfo.xml`) and updated desktop entry.
- `.clang-format`, `.clang-tidy`, GitHub Actions CI/release workflows, issue/PR templates, Dependabot config, `CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, and `SECURITY.md`.

## [1.0.0] - 2026-12-21

### Added
- Initial release of Verificador de Copias with folder comparison, optional SHA-256 verification, CLI mode (`--verificar`), report export, Linux AppImage, and Windows NSIS installer.
