# Contributing

Contributions are welcome, provided they remain aligned with the architecture and licensing rules in this repository.

## Requirements

- keep the extraction engine independent from QML
- do not add Android or Java dependencies
- validate builds before claiming completion
- document new dependencies in DEPENDENCIES.md and THIRD_PARTY_NOTICES.md

## Workflow

1. Follow the documented architecture and maintain modularity.
2. Add relevant tests for new extraction or networking logic.
3. Run the relevant build and test commands.
4. Update documentation when the structure changes.

## Releasing

1. Bump the version in `manifest.json`, `upipe.desktop` (`Name=`),
   `CMakeLists.txt`, `app/main.cpp` and `app/Application.cpp`, and add a
   `CHANGELOG.md` entry.
2. Tag the commit: `git tag -a vX.Y.Z -m "UPipe X.Y.Z"` and push the tag.
   CI then builds the click packages and publishes the GitHub release.
3. Test clicks of any branch: run the *Build and publish release* workflow
   manually; the clicks are workflow artifacts, nothing is published.

## Developer tools

- `scripts/setup-dev-env.sh` installs CMake, the compiler and Qt 5 on an
  Ubuntu/Debian PC (`--clickable` adds Clickable).
- `docs/DEVICE_TESTING.md` and `scripts/devices/`: drive the reference phones and the tablet remotely over adb (tap, swipe, screenshots, media-hub log).
- `scripts/install-on-phone.sh [version]` installs a released click on a phone
  connected over USB with developer mode on.
