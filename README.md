# <picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/icon-dark.png"><img src="docs/images/icon.png" alt="" width="40" height="40"></picture> QuickBus

Singapore bus arrival times on your Pebble Time 2 or Pebble 2 Duo, in one click.

Choose up to four bus stops and the buses you take from each. Open QuickBus and your stops are on screen at once, with live arrival times from the Land Transport Authority (LTA). Nearby stops, bookmarks and a search by stop code are one button away.

<p>
  <img src="docs/images/home.png" alt="Home screen: two stops with their buses and next arrival times" width="212">
  <img src="docs/images/stop.png" alt="A bookmarked stop with every bus that calls there" width="212">
  <img src="docs/images/nearby.png" alt="Nearby: the closest stops with their distance" width="212">
</p>

## Contents

- [Features](#features)
- [What you need](#what-you-need)
- [Installing](#installing)
- [Getting an LTA DataMall key](#getting-an-lta-datamall-key)
- [Setting up your stops](#setting-up-your-stops)
- [Using QuickBus](#using-quickbus)
- [Privacy](#privacy)
- [Troubleshooting](#troubleshooting)
- [For developers](#for-developers)
- [Licence and data attribution](#licence-and-data-attribution)

## Features

- **One-click arrivals.** The home screen shows your chosen stops and buses as soon as the app opens. The last times are kept on the watch, so they show at once while fresh ones load.
- **Only the buses you care about.** For each stop, list just the services you take, in the order you want them.
- **Live and up to date.** Times refresh every 30 seconds while the app is open, and count down by the minute in between. Buses that have left drop off the list.
- **How full each bus is.** A bar under each time shows the load: green for seats available, amber for standing room, red for limited standing. On the black-and-white Pebble 2 Duo: no bar for seats, an outlined bar for standing room, a solid bar for limited standing.
- **Nearby.** The stops closest to you, with their distance, using your phone's location.
- **Bookmarks.** Save any stop with a long press, and find it again under Bookmarks.
- **Search by code.** Enter a stop's five-digit code to see every bus that calls there.
- **Clear messages.** When something is wrong, QuickBus says what: no phone connection, no internet, an unknown stop code, and so on.

## What you need

- A **Pebble Time 2** or **Pebble 2 Duo** watch.
- An **Android** phone with the **Pebble app**, paired with the watch. QuickBus has not been tested with the iPhone app.
- An internet connection on the phone.
- An **LTA DataMall API key** (see [Getting an LTA DataMall key](#getting-an-lta-datamall-key)).

## Installing

QuickBus is on the **[Pebble appstore](https://apps.repebble.com/8605ab8b8d8043e6ace54155)**. Open that link on your phone and install it with the Pebble app. When asked, allow QuickBus to reach **datamall2.mytransport.sg** (for bus times) and to use your **location** (for Nearby only).

To install a release by hand instead:

1. On your phone, open the project's **[Releases](https://github.com/jsrijith/quickbus/releases/latest)** page on GitHub and download the latest `quickbus.pbw`.
2. Open the downloaded file and choose the **Pebble** app. The app installs QuickBus on your watch, and asks for the same permissions.

> To try changes that aren't released yet, build the app yourself as described in [For developers](#for-developers).

**Tip:** for true one-click access, set QuickBus as a **Quick Launch** app in your watch's settings. A long press on Up or Down from the watch face then opens it directly.

## Getting an LTA DataMall key

QuickBus reads bus times from LTA DataMall, which needs an account key. Each user requests their own key.

1. Go to the **[LTA DataMall API request page](https://datamall.lta.gov.sg/content/datamall/en/request-for-api.html)**.
2. Fill in the form (your name, email and contact number, and how you will use the data; for example, *Mobile app*), and accept the Singapore Open Data Licence and the API Terms of Service.
3. LTA issues you an **AccountKey**. Keep it private: it is linked to you.

## Setting up your stops

1. In the Pebble app on your phone, open QuickBus's **settings** (the gear icon next to the app).
2. Fill in up to four **slots**. Each slot is one stop on the home screen:
   - **Name**: what to call it, such as *Home* or *Office*.
   - **Stop**: the five-digit code printed on the bus stop sign, such as `01012`.
   - **Buses**: the services to show, separated by commas or spaces, such as `10, 14`. They appear in this order. Leave it empty to show every bus at the stop.
3. Enter your **LTA key** at the bottom.
4. Tap **Save**. The watch updates straight away.

Leave a slot's stop empty to turn that slot off. Slots appear on the watch in order, skipping any that are empty.

<img src="docs/images/settings.png" alt="The settings page with two slots filled in" width="360">

## Using QuickBus

### Buttons

| Button | Home and stop screens |
|---|---|
| **Up / Down** | Move through the list. Up on the first row jumps to the last; Down on the last row jumps back to the first. Hold to scroll quickly. |
| **Select** on a bus | Refresh the times now. |
| **Hold Select** on a stop screen | Bookmark the stop, or remove its bookmark. The watch buzzes to confirm. |
| **Back** | Go back one screen. On the home screen, close QuickBus. |

From the home screen, **Up** once and then **Select** opens the **More** menu.

### Reading a bus row

<img src="docs/images/home.png" alt="Home screen" width="212" align="right">

Each row shows the service number, then the next three buses in minutes.

- **Arr**: arriving, under a minute away.
- **8**: eight minutes away (minutes are rounded down, as LTA recommends).
- **60+**: an hour or more away.
- **-**: no bus expected.

The bar under each time shows how full that bus is: **green** seats available, **amber** standing room, **red** limited standing. On the Pebble 2 Duo, which is black and white: **no bar** seats available, an **outlined bar** standing room, a **solid bar** limited standing.

The thin line under the clock shows the state of the times: **Loading...**, **Updating...**, **Updated 22:07**, or **No phone. Saved 12 min ago** when the phone is out of reach.

<br clear="right">

### More: Nearby, Bookmarks and Search

<p>
  <img src="docs/images/more.png" alt="The More menu" width="212">
  <img src="docs/images/search.png" alt="Search by code: the digit picker" width="212">
</p>

- **Nearby** lists the closest stops within 1 km, with their distance. Select one to see its buses. The first time, the phone downloads LTA's list of bus stops, which takes a few seconds.
- **Bookmarks** lists the stops you have saved (up to 10). To add one, open a stop and hold Select. A ribbon next to the stop code shows it is bookmarked.
- **Search by code** opens a digit picker. Up and Down change the digit, Select moves to the next one, and Select on the last digit shows the stop. Back steps back a digit.

A stop opened from any of these shows every bus that calls there, with the same live times and refresh as the home screen.

## Privacy

- **Your LTA key stays on your phone.** It is stored by the Pebble app and sent only to LTA DataMall with each request. It is never sent to the watch.
- **Location** is read only when you open Nearby, on the phone, to find the closest stops. It is not stored or sent anywhere.
- **QuickBus only connects to LTA DataMall** (`datamall2.mytransport.sg`). It has no servers of its own and no analytics.
- **Stored on the phone:** your settings, your bookmarks and LTA's list of bus stops (refreshed weekly). **Stored on the watch:** the last home screen, so it can show at once.

## Troubleshooting

| Message | What to do |
|---|---|
| **Add your LTA key in the phone settings** | Open QuickBus's settings in the Pebble app and enter your key. |
| **Choose your stops in the phone settings** | Add at least one slot with a stop code. |
| **No phone connection** | Check the watch is connected to the Pebble app. |
| **No internet on phone** | Check the phone's mobile data or Wi-Fi. |
| **LTA refused the key** | Check the key was copied exactly, with no spaces. |
| **LTA didn't answer** | LTA DataMall is slow or down; QuickBus tries again every 30 seconds. |
| **Unknown stop code** | The code isn't a bus stop. Check the five digits on the stop sign. |
| **No buses now. Check the code?** | No buses are running at that stop now, or the code may be wrong. |
| **Location is off for Pebble** | Allow location for the Pebble app in your phone's settings. |

A bus missing from LTA's data (for example, late at night) still shows in your slot, with **-** for its times.

## For developers

QuickBus is a Pebble watchapp written in **C** for the watch, with a phone side in **PebbleKit JavaScript** that talks to LTA DataMall. Contributions and forks are welcome.

### Requirements

- Linux, macOS, or Windows with WSL.
- **[pebble-tool](https://developer.repebble.com)** and the **Pebble SDK**, for example:
  ```sh
  uv tool install pebble-tool
  pebble sdk install latest
  ```
- **Node.js 20 or later** and **gcc**, to run the tests on your computer.

### Building and running

```sh
git clone https://github.com/jsrijith/quickbus.git
cd quickbus
pebble build                              # runs every test first, then builds build/quickbus.pbw
pebble install --emulator emery           # run in the emulator (Pebble Time 2)
pebble install --emulator flint           # or as the Pebble 2 Duo
pebble install --phone <phone-ip> --logs  # install on your watch, and show the logs
```

To install on a watch, turn on the **developer connection** in the Pebble app (on Android, in the **Devices** tab), and use the phone's IP address.

In the emulator, open the settings page with `pebble emu-app-config --emulator emery` (or `flint`) and enter your own key. Each emulator keeps its own settings. In WSL, install `wslu` and set `BROWSER=wslview` so the page opens in your Windows browser.

### Tests

```sh
scripts/check.sh    # every test; only "CHECK-VERDICT: green" is a pass
```

`pebble build` runs `scripts/check.sh` first and **stops if any test fails**. The tests cover everything that doesn't need the watch or phone:

- **Watch** (`tests/c/`): the pure C code in `src/c/util/` and `src/c/model/`, compiled with gcc using AddressSanitizer and UBSan.
- **Phone** (`tests/pkjs/`): the JavaScript modules in `src/pkjs/`, run with Node's test runner. LTA's responses come from recorded fixtures in `tests/fixtures/lta/`, so the tests never use a key or the network.

Screens and Bluetooth still need checking in the emulator or on a watch.

Two scripts try the phone code against live LTA data from your computer. They read your key from the `LTA_KEY` environment variable or from `~/.config/quickbus/lta_key`, and never print it:

```sh
node scripts/lta_arrivals.js 01012 10,14   # live arrivals at a stop
node scripts/lta_stops.js                  # download LTA's stop list and report its size
```

The screenshots in `docs/images/` (Pebble Time 2) and `docs/images/flint/` (Pebble 2 Duo) come from the emulator (`pebble screenshot`), framed with `python3 scripts/add_border.py <in.png> <out.png>`.

### How it fits together

```
 Watch (C)                        Phone (PebbleKit JS)                LTA DataMall
 ui/      screens                 index.js    connects the events
 model/   stops, buses, lists ◄── protocol.js messages to the watch ◄── lta.js ◄── HTTPS
 comms/   AppMessage              home.js, search.js, nearby.js,
 storage/ last home screen        bookmarks.js, stops.js, settings.js
```

- The watch has no internet. The phone fetches from LTA and sends the watch small, ready-to-show messages over Bluetooth.
- Arrival times travel as absolute times, so the watch counts down from its own clock between updates.
- Each stop's buses are packed into a compact byte array. The layout is documented in `tests/fixtures/rows_golden.hex`, which both the phone's and the watch's tests use, so the two sides cannot drift apart.
- Code that only computes, with no screen or network, is kept in its own modules and tested on the computer.

`CLAUDE.md` has the project's detailed conventions, and the comments at the top of each file explain its job.

### Project layout

| Path | Contents |
|---|---|
| `src/c/` | The watch app: `main.c`, plus `ui/`, `model/`, `comms/`, `storage/` and `util/` |
| `src/pkjs/` | The phone side, including the settings page (`config.js`, `config_style.js`) |
| `tests/` | Watch tests (`c/`), phone tests (`pkjs/`), and shared fixtures (`fixtures/`) |
| `scripts/` | `check.sh` (all tests), the live LTA scripts, `add_border.py` for screenshots, `menu_icon.py`, which draws the launcher icon and the README's copies, `store_assets.py`, which makes the appstore's icons and screenshots (see `docs/store-listing.md`), and `release.sh` and `release_notes.py` for releases |
| `package.json` | App name, version, watch platform, message keys and permissions |
| `wscript` | The build, which runs the tests first |
| `.github/` | The build check and release workflows, and the release notes' template |
| `CHANGELOG.md` | What's new in each release |

### Contributing

1. Make each change on its own branch.
2. Write or update the tests first, then the code.
3. Run `scripts/check.sh` and `pebble build`, and try the change in the emulator or on a watch.
4. Write commit messages as `type(scope): summary`, where the type is `feat`, `fix`, `docs`, `build`, `ci` or `chore`.

Never commit an LTA key, including in fixtures or scripts.

GitHub runs the tests and builds the app for every push to `main` and every pull request (the **Build** workflow); each run's page keeps its `quickbus.pbw` for 14 days.

### Releasing

1. Write what's new for users under `## Unreleased` in `CHANGELOG.md`, and commit it.
2. On `main`, run `scripts/release.sh` (or `scripts/release.sh --dry-run` first). It works out the next version from the commit types since the last release (`fix:` raises the patch number, `feat:` the minor), updates `package.json` and the changelog, commits and tags. Nothing is pushed.
3. Run `git push --follow-tags`. GitHub's **Release** workflow builds `quickbus.pbw` from the tag and creates a draft release with notes and the file's SHA-256.
4. Read the draft on the Releases page, then publish it.

## Licence and data attribution

QuickBus is released under the **[MIT Licence](LICENSE)**. Copyright (c) 2026 jsrijith.

### Third-party software

QuickBus's settings page is built with **[Clay](https://github.com/pebble-dev/clay)** (`@rebble/clay`, the Rebble community's maintained fork of Pebble's `pebble-clay`), which is bundled into the app:

> The MIT License (MIT). Copyright (c) 2016 Pebble Technology.

### Data

Contains information from LTA DataMall (Bus Arrival and Bus Stops), accessed live, which is made available under the terms of the [Singapore Open Data Licence version 1.0](https://datamall.lta.gov.sg/content/datamall/en/SingaporeOpenDataLicence.html). The same notice appears on the app's settings page.

QuickBus is an independent project. It is not affiliated with or endorsed by the Land Transport Authority, and bus times are provided as LTA publishes them, without guarantee. Pebble is a trademark of its owner; QuickBus is not affiliated with Pebble or Core Devices.
