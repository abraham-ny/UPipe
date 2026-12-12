# UPipe

UPipe is a privacy-focused, native multi-service media streaming application for Ubuntu Touch and Linux desktop.

## Documentation

- **[User guide](USER_GUIDE.md)**: how to find, watch, download and collect
  videos and music with UPipe.
- **[Developer guide](DEVELOPER_GUIDE.md)**: technologies, architecture,
  storage, Ubuntu Touch challenges and step-by-step build, test and release
  instructions (starts with a TL;DR).
- **[Ubuntu Touch reference](UBUNTU_TOUCH.md)**: building on and installing to
  a phone, media-hub pitfalls, debugging.

## Project goals

- native C++ and Qt application
- QML UI suitable for Ubuntu Touch and desktop Linux
- extraction engine independent of UI and playback logic
- modular service architecture inspired by NewPipe principles
- no Android, Java, JNI, or hard server dependency

## Current status

UPipe 0.1.21 runs on Ubuntu Touch 24.04 (tested on a Pixel 3a XL): search,
360p playback with seeking and full screen, downloads with saved-file
playback, playlists, and watch/search history. See the
[user guide](USER_GUIDE.md) for features and limitations.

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
