# Changelog

What's new in each release, written for people who use QuickBus. Each release's notes on GitHub take their "What's new" from its section here.

Before a release, add what changed under `## Unreleased` at the top, and commit it. `scripts/release.sh` renames that heading to the version it makes. A release without a section here falls back to the list of commits.

## Unreleased

- **Pebble 2 Duo.** QuickBus now runs on the Pebble 2 Duo as well as the Pebble Time 2. On its black-and-white screen, how full a bus is shows as no bar (seats), an outlined bar (standing room) or a solid bar (limited standing).

## 0.1.0

The first release of QuickBus: Singapore bus arrival times on the Pebble Time 2, in one click.

- **Your stops, straight away.** Up to four stops on the home screen, each with only the buses you take, in your order. The last times show at once while fresh ones load.
- **Live times.** Arrivals from LTA DataMall refresh every 30 seconds while the app is open, and count down by the minute in between. A bar under each time shows how full that bus is.
- **Nearby.** The closest stops within 1 km of your phone's location, with their distance.
- **Bookmarks.** Hold Select on any stop to save it, and find it again under Bookmarks.
- **Search by code.** Enter a stop's five-digit code to see every bus that calls there.
- **Clear messages** for no phone connection, no internet, a refused LTA key, an unknown stop code and more.
- **Settings on your phone:** a compact page for your stops and your own LTA key, which stays on the phone.
