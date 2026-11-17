# Building UPipe

## Desktop build

```bash
cmake -S . -B build
cmake --build build
./build/UPipe
```

## Prerequisites

- CMake 3.16+
- C++17 compiler
- Qt 5.15 or newer
- Qt QML / Quick / QuickControls2 modules
- Qt SQL and Network modules

## Troubleshooting

If CMake cannot find Qt, ensure that the Qt development environment is installed and available in `PATH`.
