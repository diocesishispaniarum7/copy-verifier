# Contributing

Contributions are welcome!

## Development setup

Requirements:
- CMake 3.21+
- Ninja
- C++17 compiler
- Qt 6.5+ (`Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`, `QuickDialogs2`, `Concurrent`, `LinguistTools`, `Test`)

## Build and test

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

## Guidelines

- Keep business logic inside `src/core/` without GUI dependencies.
- Isolate OS-specific code inside `platform/`.
- Write source UI strings in English using `tr()` / `qsTr()`, and keep `translations/copy-verifier_*.ts` updated.
- Follow the formatting rules in `.clang-format`.
- Add unit tests under `tests/` for new logic or bug fixes.
- Update `CHANGELOG.md` for user-visible changes.
