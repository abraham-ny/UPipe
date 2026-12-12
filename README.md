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

UPipe 0.1.22 runs on Ubuntu Touch 24.04 (tested on a Pixel 3a XL).

- **Find:** search YouTube, SoundCloud, PeerTube, Bandcamp and media.ccc.de,
  with "More results" at the end of the list.
- **Watch:** 360p playback with seeking, a full-screen mode and a card that
  always shows which video a button acts on.
- **Download:** mixed video + audio, audio only or video only; pause,
  resume, retry, cancel; play saved files offline.
- **Collect:** playlists (add from the feed card or the player, reorder,
  remove, play all with automatic next item).
- **Remember:** watch and search history; play again from the history,
  remove entries or clear it.

See the [user guide](USER_GUIDE.md) for details and limitations.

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
