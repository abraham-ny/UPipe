# TODO

## Phase 1: environment and research
- [x] Inspect the current environment
- [x] Document build and packaging constraints
- [x] Prepare initial architecture and dependency notes

## Phase 2: service research
- [x] Capture service research themes and complexity order

## Phase 3: architecture and data models
- [x] Define core layering and service interfaces

## Phase 4: project skeleton and build system
- [x] Create the full CMake project skeleton
- [x] Add a minimal working application shell
- [x] Validate desktop build

## Phase 5: networking and extraction foundation
- [x] Implement networking and extraction abstractions
- [x] Add fixture-based tests

## Phase 6: service implementations
- [x] Implement SoundCloud service
- [x] Implement PeerTube service skeleton
- [x] Implement Bandcamp service skeleton

## Phase 7: playback and downloads
- [x] Implement playback abstraction and download manager

## Phase 8 onward
- [x] Add additional service skeletons (YouTube Music, etc.)
- [x] Add Ubuntu Touch packaging configuration
- [x] Add full QML UI and persistence layer
- [x] Move to advanced YouTube extraction strategy

## Phase 9: real service search and first-run experience
- [x] Fix fixture-only search behavior so supported services return live results or an explicit error
- [x] Add YouTube to the service dropdown and expose it as the default active service
- [x] Start with YouTube's live feed/trending activity on first launch, matching NewPipe's content-oriented opening state
- [x] Add service-specific empty, loading, network-error, and unsupported-operation states
- [x] Preserve the active service and recent searches in SQLite

### Acceptance criteria
- Selecting SoundCloud, PeerTube, Bandcamp, media.ccc.de, or YouTube never shows a fake/test result by default
- Live failures clearly report the service and network/extractor error
- The first launch opens the YouTube feed without requiring an extra service-selection step
- Recent searches and active service survive app restarts

## Phase 10: responsive Lomiri/QML application shell
- [x] Replace the desktop-only shell with a phone-first responsive Lomiri/QML layout
- [x] Remove the overly wide minimum window constraint and support narrow/reduced-size windows
- [x] Build a modern three-part top app bar:
  - [x] Round floating service selector at top-left
  - [x] Rounded search field in the center with local SQLite-backed suggestions
  - [x] Round settings button at top-right
- [x] Use a service popup menu for all registered services
- [x] Add a persistent service-color gradient that remains while the active service is in use and fades downward:
  - [x] YouTube: red
  - [x] YouTube Music: coral/red
  - [x] SoundCloud: orange
  - [x] PeerTube: green/teal
  - [x] Bandcamp: ocean blue
  - [x] media.ccc.de: neutral blue/gray
- [x] Keep the selected service color visually active rather than changing to a solid appbar block
- [x] Add bottom navigation matching NewPipe-style workflows:
  - [x] Add clear icons to each navigation item
  - [x] Downloads
  - [x] Subscriptions
  - [x] Playlists
  - [x] Library/history
- [x] Keep cards and controls within phone-width layouts with no overlapping or clipped text

### Acceptance criteria
- The app remains usable from a narrow phone-like viewport through 1100px desktop
- The active service changes via a popup menu and updates the app bar color immediately
- Search suggestions appear while typing and use local history/live service suggestions where available
- Bottom navigation changes the primary view without losing current search state
- There are no fixed wide margins or fixed minimum widths that prevent phone use

## Phase 11: settings and NewPipe-inspired media workflows
- [x] Add a dedicated Settings view from the round top-right settings button
- [ ] Add appearance settings:
  - [x] Default Light theme
  - [x] Dark theme
  - [x] True Black theme with near-black surfaces like YouTube's true-black client mode
  - [x] Persist the selected theme in SQLite
  - [x] Apply the selected theme to app bars, surfaces, cards, text, and bottom navigation
- [ ] Add NewPipe-style settings categories:
  - [x] Appearance
  - [x] Content
  - [x] Download
  - [x] Player
  - [x] History and privacy
  - [ ] Backup and restore
  - [ ] System and update behavior
- [ ] Add initial NewPipe-style preferences:
  - [x] Default service
  - [ ] Preferred feed content and region
  - [x] Autoplay and background playback
  - [ ] Download location and preferred format/quality
  - [x] Watch-history and search-history switches
  - [x] Mobile data usage and confirmation prompts

- [ ] Add a feed/details screen for selected YouTube videos
- [ ] Add subscription-feed persistence and live subscription feed loading
  - [x] Subscription persistence and UI list
- [ ] Add playlist creation, editing, ordering, and deletion
  - [x] Playlist creation and persistent list
- [ ] Expand download queue progress and background-state handling
  - [x] Queue count and queue list
  - [ ] Real transfer progress and cancellation
- [ ] Add watch history and resume position
  - [x] Watch-history persistence and Library display
  - [x] Record played items in watch history
  - [x] Resume position updates while playback runs
- [ ] Implement NewPipe-compatible local subscription, playlist, and history preferences
- [ ] Adapt the UI language and workflow patterns to Lomiri where they differ from Android

## Phase 12: media feed and NewPipe-style playback UI
- [x] Replace first-letter placeholders with real thumbnails where providers supply one
- [x] Add a stable thumbnail-loading and provider-fallback layout for search/feed results
- [x] Add a dedicated media player page instead of freezing on play
- [x] Add player controls, buffering/loading state, title, uploader, duration, and basic video/audio statistics
- [ ] Add queue management and comments/replies when providers expose comments
- [ ] Add picture-in-picture/background playback intent for Lomiri-compatible sessions
- [x] Move long-running extraction to asynchronous app state instead of blocking the QML thread

## Phase 13: NewPipe-style download dialog
- [x] Add a format-selection download dialog
- [x] Show available audio-only, video, muxed, bitrate, resolution, codec, size, and extension choices
- [x] Add file-name editing; platform destination selection remains pending
- [x] Add thread-count selection supported by the Ubuntu platform
- [ ] Add queue/status/progress controls and cancellation
  - [x] Pause, resume, cancel, and queue status controls
  - [x] Real byte progress transfer state
  - [ ] Completed-task persistence and destination management
- [x] Add download-format extraction via yt-dlp and provider URLs

## Phase 14: complete theme and navigation polish
- [x] Apply Light, Dark, and True Black consistently to app bars, menus, popups, dialogs, cards, text fields, and tabs
  - [x] Core surfaces, dialogs, popups, and Settings cards
  - [x] Legacy hidden shell cleanup and remaining hardcoded active-shell colors
- [x] Add a search button inside the rounded search field
- [x] Elevate and clearly emphasize the active bottom-navigation item
- [x] Add service-specific appbar accents that remain visible in every theme
- [ ] Add transitions and stable dimensions for narrow and phone-sized windows

## Phase 15: feeds and background status
- [ ] Load default available feeds when YouTube, SoundCloud, PeerTube, Bandcamp, or media.ccc.de is selected
  - [x] Add default feed queries per service
  - [x] Fix PeerTube and media.ccc.de live feed endpoints and response parsing
  - [x] Replace SoundCloud's placeholder client-ID search with yt-dlp live search
  - [ ] Implement a live Bandcamp search/feed parser
  - [ ] Ensure yt-dlp is available in the Ubuntu Touch runtime package
- [x] Make YouTube trending/feed the default first-launch view
- [x] Add loading progress bars and status text for search, feed, extraction, and download work
- [ ] Add service-specific feed refresh/retry behavior
  - [x] Unsupported YouTube Music state
- [x] Prevent blank tabs by showing explicit loading, empty, unsupported, and error states

## Phase 16: desktop and Ubuntu Touch validation
- [ ] Rebuild on native Qt and in a clean Clickable container
  - [x] Native Qt build and 7/7 tests
  - [x] Clean Clickable desktop build and launch
- [ ] Launch `clickable desktop` with a fresh `build/` cache
- [ ] Validate narrow/phone viewport behavior and touch targets
- [ ] Produce a staged `.click` package and verify app metadata and icon
- [ ] Add screenshot-based UI regression checks if the environment supports it

## Notes

This document is intentionally maintained as a living project list. Work must be completed in order and validated with actual builds.
