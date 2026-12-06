# Rule34 Browser for 3DS

An unofficial rule34.xxx browser for the Nintendo 3DS family, installed as a CIA. **18+ only.**

[**Download the latest release**](../../releases/latest)

## Features

- Search tags with "Did you mean…" suggestions. Save favourite tags as **My Tags** filters (must have / hide).
- Thumbnails load in parallel, and the next picture is prefetched while you look at the current one.
- Full pictures with zoom and pan. Animated GIFs play.
- MP4 videos stream (.webm can't play on 3DS hardware) with sound on a New 3DS / New 2DS, using the hardware H.264 decoder.
- Nothing is cached on the SD card. Pictures and videos live in memory only.
- **Updates itself:** tap the arrow icon at the top right of the bottom screen.

## Setup

rule34.xxx needs a free API key. On the site, go to My Account → Options, copy the `&api_key=...&user_id=...` text, and paste it into the app's key prompt. The key is saved only on your SD card.

## Installing

Install `rule34browser.cia` with FBI. Later versions can be installed from inside the app.

## Controls

| Key | Grid | Viewer |
|---|---|---|
| D-pad | Move | Previous / next post |
| Circle pad | — | Pan |
| A | Open | Play / pause video |
| B | My Tags | Back |
| Y | Search | Search |
| L / R | Page | Zoom |
| START | Quit | Quit |

## Building

You need devkitPro with `3ds-curl 3ds-mbedtls 3ds-jansson 3ds-libjpeg-turbo 3ds-libpng 3ds-zlib`, plus `makerom` and `bannertool`. Then run `bash build.sh`. The version comes from `VERSION`, and each release is tagged `v<VERSION>`.
