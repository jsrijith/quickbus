# Appstore listing

The text and images for QuickBus's page on the Pebble appstore
(developer.repebble.com/dashboard). The text is kept here so each new release's
listing starts from the same words. Copy each field as plain text.

Store page: https://apps.repebble.com/8605ab8b8d8043e6ace54155 (first published 2026-12-02, v0.1.0).
For a new release, publish the GitHub release first, then run the **Publish to the appstore** workflow on `main` (`gh workflow run publish.yml -f tag=vX.Y.Z`). It uploads the release's `.pbw` as a draft in the dashboard, where you add any new screenshots and notes and publish it. (By hand: open the app in the dashboard and choose **New Release** with the release's `.pbw`.)

Make the images with `python3 scripts/store_assets.py`, which writes them to
`dist/store/` (not in git):

| Field | File |
|---|---|
| Small icon (80x80) | `dist/store/icon-80.png` |
| Large icon (144x144) | `dist/store/icon-144.png` |
| Screenshots, Pebble Time 2 (emery, 200x228) | `dist/store/screenshot-emery-home.png`, `-stop`, `-nearby`, `-search`, `-more` |
| Screenshots, Pebble 2 Duo (flint, 144x168) | `dist/store/screenshot-flint-home.png`, `-stop`, `-nearby`, `-search`, `-more` |
| App file | `quickbus.pbw` from the GitHub release, never a local build |

## Name

QuickBus

## Category

Tools & Utilities

## Short description

Singapore bus arrival times on your Pebble Time 2 or Pebble 2 Duo, in one click.

## Description

Singapore bus arrival times on your Pebble Time 2 or Pebble 2 Duo, in one click.

Choose up to four bus stops and the buses you take from each. Open QuickBus and they're all on screen at once, with live arrival times from LTA DataMall.

- Only your buses, in your order, for each stop
- Times refresh every 30 seconds and count down by the minute
- A bar shows how full each bus is: seats, standing, or limited standing (in colour on the Pebble Time 2; as no bar, an outline or a solid bar on the black-and-white Pebble 2 Duo)
- Nearby: the closest stops, from your phone's location
- Bookmarks: hold Select on any stop to save it
- Search: enter a stop's five-digit code to see every bus there

Before you start:
- QuickBus needs your own free LTA DataMall API key. Request one at datamall.lta.gov.sg, then enter it in QuickBus's settings in the Pebble app.
- It needs an Android phone with the Pebble app. It hasn't been tested with the iPhone app.

Privacy: your key stays on your phone and is sent only to LTA DataMall. Location is read only when you open Nearby, and isn't stored. No servers of its own, no analytics.

Contains information from LTA DataMall, made available under the terms of the Singapore Open Data Licence version 1.0. QuickBus is an independent, open-source project (MIT). It isn't affiliated with or endorsed by the Land Transport Authority, and bus times are shown as LTA publishes them, without guarantee.

QuickBus was built with the help of Claude, Anthropic's AI assistant.

Setup guide and source: https://github.com/jsrijith/quickbus

## Website / source code

https://github.com/jsrijith/quickbus

## Release notes (v0.2.0)

Now runs on the Pebble 2 Duo as well as the Pebble Time 2. On the Duo's black-and-white screen, how full a bus is shows as no bar (seats), an outlined bar (standing room) or a solid bar (limited standing).

## Release notes (v0.1.0)

First release.
