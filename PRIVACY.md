# Privacy

**Short version:** UPipe collects nothing. There is no account, no
analytics, no tracking and no crash reporting. Everything you do in the app
stays on your device.

## Which servers UPipe contacts

UPipe talks **directly** to the service you use, with no UPipe server in
between:

| Service | Contacted when you … |
|---|---|
| YouTube / YouTube Music (`youtube.com`, `googlevideo.com`) | search, open the feed, play or download |
| PeerTube (the instance you pick) | search or play |
| media.ccc.de (`api.media.ccc.de`, `cdn.media.ccc.de` and its mirrors) | search or play talks |
| SoundCloud | search or play |
| Bandcamp | search or play |

Before a media.ccc.de talk plays, UPipe asks the CDN for a mirror and checks
that the mirror answers (one tiny request, half-refactored/FooPipe#58).

These services see your IP address and what you request, as with any app or
browser. Their own privacy policies apply. UPipe doesn't sign in to them and
sends no account data or cookies from other apps.

Thumbnails are loaded from the services' image servers. Downloaded files
are fetched from the same servers that would stream them.

## What stays on the device

Saved in UPipe's own app folder
(`~/.local/share/upipe.abraham/`):

- settings
- watch history (can be switched off in *Settings*)
- playlists and the library
- downloaded files
- a cache for yt-dlp and Deno (`~/.cache/upipe.abraham/`)

Nothing of this is uploaded anywhere. Uninstalling UPipe removes it.

## Permissions (Ubuntu Touch)

UPipe asks only for `networking`, `audio` and `video`: internet access and
playing sound and video. It has no access to your contacts, location, camera,
microphone or other apps' files.
