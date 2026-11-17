# UPipe

UPipe is a privacy-focused, native multi-service media streaming application for Ubuntu Touch and Linux desktop.

## Project goals

- native C++ and Qt application
- QML UI suitable for Ubuntu Touch and desktop Linux
- extraction engine independent of UI and playback logic
- modular service architecture inspired by NewPipe principles
- no Android, Java, JNI, or hard server dependency

## Current status

This repository currently contains the project foundation, architecture notes, licensing documentation, and a minimal desktop shell that builds successfully with CMake and Qt 5.

## Build

```bash
cmake -S . -B build
cmake --build build
./build/UPipe
```

## Roadmap

1. Desktop build validation
2. Networking and extraction engine abstractions
3. Fixture-based testing
4. SoundCloud implementation
5. Additional services and YouTube research
6. Ubuntu Touch packaging and OpenStore readiness

## Developer

Abraham (abraham-ny)
Website: https://abrahamonline.netlify.app
