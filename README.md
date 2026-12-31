# Tuner – free TV for NextUI

Free TV channels for the TrimUI Brick, TrimUI Smart Pro (`tg5040`) and Anbernic RGxx H700 handhelds (`h700`). Drawn with [Dot](https://github.com/evolver79/nextui-dotui), the shared look of Kino, Musicdisk and Tuner.

- **Channels:** Pluto TV, Samsung TV Plus, [iptv-org](https://github.com/iptv-org/iptv), and your own M3U playlists or Xtream Codes accounts.
- **TV guide:** now & next plus a 12-hour Guide (with a favourites filter) from the services, [i.mjh.nz](https://i.mjh.nz), [epgshare01](https://epgshare01.online), XMLTV or Xtream.
- **Pause live TV:** press `START` to pause and resume behind live (up to ~160 MB in RAM).
- **Audio & subtitles:** switch audio tracks and subtitles (HLS WebVTT, CEA-608 closed captions, DVB) per channel with `LEFT`/`RIGHT`.
- **Picture & decoding:** hardware H.264/H.265 decoding on Brick (software on H700), scanline/CRT overlays, auto black-bar crop, and stats for nerds (`SELECT`).
- **Organise & back up:** favourites, watch history, QWERTY search, adult PIN, sleep timer, and one-file SD card backup/restore (`Tuner-backup.txt`).

## Screenshots

| | |
|---|---|
| ![Front page](.github/resources/screenshots/index.png) | ![TV guide](.github/resources/screenshots/guide.png) |
| ![Channel info banner](.github/resources/screenshots/banner.png) | ![Channel list with logos](.github/resources/screenshots/list.png) |
| ![Search keyboard](.github/resources/screenshots/search-keyboard.png) | ![Audio and subtitles picker](.github/resources/screenshots/picker.png) |

Tested on the TrimUI Brick, TrimUI Smart Pro and Anbernic RG35XX H, with layouts for 1024×768, 1280×720, 640×480, 720×480 and 720×720 screens.

<img src=".github/resources/screenshots/smartpro-guide.png" width="49%" alt="Guide on TrimUI Smart Pro">
<img src=".github/resources/screenshots/smartpro-banner.png" width="49%" alt="Channel info on TrimUI Smart Pro">

## Install

- **Pak Store:** install **Tuner** under Tools.
- **Manual:** download `Tuner.pak.zip` from [Releases](../../releases) and unzip into `Tools/tg5040/Tuner.pak/` (TrimUI) or `Tools/h700/Tuner.pak/` (Anbernic H700).

First launch needs Wi-Fi to pick your languages, countries and genres. Lists are cached on the SD card and refreshed automatically. Settings, favourites and history live in `.userdata/<platform>/Tuner/` and survive updates.

## Controls

| Button | Menus | Watching |
|---|---|---|
| D-pad | Move (`LEFT`/`RIGHT`: page, or step time in Guide) | `UP`/`DOWN`: channel · `LEFT`/`RIGHT`: audio & subtitles |
| A | Open / watch | Toggle channel info |
| B | Back (on front page: return to channel) | Back to menu |
| Y | Favourite | Favourite |
| X | Hide channel (in Guide: favourites filter) | Previous channel |
| L1 / R1 | Page up / down | Picture overlay (scanlines, CRT) |
| L2 / R2 | | Auto-crop black borders |
| START | Return to channel | Pause / resume |
| SELECT | | Stats for nerds |
| MENU | Quit | Quit |

## Your own channels

Copy `playlists.example.txt` to `playlists.txt` in `Tuner.pak/` and add one entry per line:

```text
https://example.com/list.m3u
my-list.m3u
epg https://example.com/guide.xml
xtream http://provider.example:8080 username password
```

If an Xtream provider's streams don't play, add `m3u8` at the end of its line to request HLS. Your lists appear under **My channels** and aren't filtered by genre or quality settings.

## Privacy & troubleshooting

- **Privacy:** favourites, history and playlists stay on your SD card. Logs (`Logs/Tuner.txt`) never record playlist URLs, stream URLs or Xtream credentials (URLs are redacted to `[url]`).
- **Channel won't play / stutters:** free streams come and go — try another channel, refresh in Settings, check Hardware decoding (Brick), or lower Max quality.
- **"Its certificate…":** Tuner only opens `https` addresses with a valid certificate. If many channels say this, check the device's date.
- **Logs:** attach `Logs/Tuner.txt` from the SD card when opening an [issue](../../issues).

## Building

Requires Docker (cross-compiles `arm64` on `x86_64` Debian bullseye, linking FFmpeg, OpenSSL 1.1, `SDL2_image` and `SDL2_ttf` statically against NextUI's `SDL2`):

```sh
git clone --recursive https://github.com/evolver79/nextui-tuner-pak
# download ffmpeg-6.1.2.tar.xz from https://ffmpeg.org/releases/ into deps/
build/build-ffmpeg.sh   # minimal static ffmpeg 6.1.2 (with the patches in build/)
build/build-app.sh      # -> build/out/tuner
./package.sh            # -> dist/Tuner.pak.zip
build/shots.sh          # headless screenshots (DOT_SCREEN=1280x720, 720x480, 720x720, ...)
```

Hardware decoding (`src/hwdec.c`) loads Allwinner CedarC libraries from `/usr/lib` at runtime when present (TrimUI Brick) and falls back to software decoding otherwise (H700).

## Licences & credits

- Tuner: MIT ([LICENSE](LICENSE))
- [FFmpeg](https://ffmpeg.org) 6.1.2: LGPL 2.1 ([LICENSE-ffmpeg-LGPL](LICENSE-ffmpeg-LGPL)), statically linked (relinkable from this repo)
- [cJSON](https://github.com/DaveGamble/cJSON): MIT (`src/vendor/LICENSE-cJSON`)
- Fonts (Doto, Geist): SIL OFL via [Dot](https://github.com/evolver79/nextui-dotui)
- Certificate authorities (`cacert.pem`): [Mozilla's list](https://curl.se/docs/caextract.html), MPL 2.0
- Channel lists & guides: [iptv-org](https://github.com/iptv-org/iptv), [i.mjh.nz](https://i.mjh.nz), [epgshare01](https://epgshare01.online)

## Legal

Tuner is a media player, like VLC or Kodi. No video files, streams or channel lists are hosted in this repository or pak. At start, Tuner fetches public third-party lists and guides and plays the stream addresses in them; DRM-protected channels are skipped.

We have **no control** over third-party lists or stream content, so this repository is **not** a valid target for a DMCA notice. For stream copyright concerns, contact the stream host or list maintainer (for iptv-org: their [copyright claim form](https://github.com/iptv-org/iptv/issues/new?template=6_copyright-claim.yml)). For concerns about Tuner itself, [open an issue](../../issues/new?template=legal.yml).

You are responsible for any M3U playlists or Xtream accounts you add yourself. Tuner is not affiliated with or endorsed by Pluto TV, Samsung TV Plus, iptv-org, i.mjh.nz or any broadcaster, and is provided as is without warranty ([LICENSE](LICENSE)).
