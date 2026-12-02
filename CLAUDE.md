# CLAUDE.md

QuickBus is a Pebble watchapp for Singapore bus arrival times, built step by step to learn Pebble development. Open it and it shows the arrivals for your preset stop and buses. It targets the Pebble Time 2 (`emery`, 200x228, 64 colours) and the Pebble 2 Duo (`flint`, 144x168, black and white, 64 KB), with the Pebble Round 2 (`gabbro`, 260x260 round, colour) to follow. Design every UI change for all of them.

## Commands

Run these from WSL. `pebble` is in `~/.local/bin` (pebble-tool, installed with `uv`).

```bash
pebble build                         # build build/quickbus.pbw
pebble install --emulator emery      # run in the emulator (window via WSLg); also flint
pebble install --phone <phone-ip>    # install on the watch through the Android Pebble app
pebble logs --phone <phone-ip>       # watch and phone logs
```

For `--phone`, turn on the developer connection from the **Devices** tab of the Android Pebble app (port 9000). The first time the app is installed, the phone asks you to approve each Internet domain in `usesPermissions`. Machine-specific details, such as the phone's IP, are in `CLAUDE.local.md`, which isn't committed.

## Tests (test-driven)

```bash
scripts/check.sh    # every PC test; only "CHECK-VERDICT: green" is a pass
```

`pebble build` runs `scripts/check.sh` first (`run_tests()` in `wscript`), and a failing test stops the build before any `.pbw` is made. There is no switch to skip it.

- **Write the test first**, watch it fail, then write the code that makes it pass.
- **Watch C:** `tests/c/test_<name>.c`, using the `CHECK`, `CHECK_INT` and `CHECK_STR` macros from `tests/c/test.h`, and ending with `return test_report();`. Each test is built with gcc against `src/c/util/` and `src/c/model/`, with AddressSanitizer and UBSan and `-Werror`, so a memory error fails even when every check passes. Those two folders must never include `<pebble.h>`. Code that needs the SDK belongs in `ui/` or `comms/`.
- **Phone JS:** `tests/pkjs/<name>.test.js`, run with `node --test`. The `src/pkjs/` modules are CommonJS, so tests `require` them directly. LTA responses are recorded fixtures, never live calls with a key.
- Tests cover logic. Drawing, buttons and Bluetooth still have to be checked on the watch at the end of each milestone.

## Architecture

The watch has no internet. Phone-side PebbleKit JS (`src/pkjs/`) calls LTA DataMall and sends small processed rows to the watch (`src/c/`) over AppMessage.

- Keep pure logic (parsing, time formatting, message packing, distances) in its own modules, apart from I/O, and test it on the PC.
- The phone sends arrival times as epoch seconds, and the watch works out the minutes from its own clock.
- In C, each module has one job and a header: UI code never calls AppMessage, and comms code never touches layers.
- C folders: `util/` and `model/` are pure (no `<pebble.h>`, tested on the PC), `ui/` holds windows, `comms/` holds AppMessage, `storage/` holds the watch's own saved data (the last home screen), and `main.c` wires them together and decides which screen opens when. Include other files by their path from `src/c/`, such as `"model/arrivals.h"` (`wscript` adds `src/c` to the include path).
- **Each watch:** colours come from `ui/theme.h` (`PBL_IF_COLOR_ELSE`), and sizes from `util/layout.c`, which works them out from the screen's width, height and shape and is tested on the PC (`test_layout.c` locks emery's numbers). Never use colour as a stand-in for screen size.
- Windows read data that the caller owns, and are told to redraw with a `*_refresh()` call. A window subscribes to the tick timer in `appear` and unsubscribes in `disappear`.
- Message keys are defined once, in `package.json` `messageKeys`.
- **Message types:** every `Cmd` value is listed in `CMD` in `src/pkjs/protocol.js` and repeated as `CMD_*` in `src/c/comms/comms.c`. Add a new one to both.
- **Protocol:** the phone sends one message per stop (`Cmd`, `Slot`, `SlotCount`, `StopCode`, `StopName`, `Rows`), built by `src/pkjs/protocol.js` and read by `src/c/comms/comms.c`. A stop's buses are packed into the `Rows` byte array, whose layout is documented in `tests/fixtures/rows_golden.hex`. The phone packs it (`protocol.js`) and the watch unpacks it (`src/c/model/rows_codec.c`). Both sides are tested against that file, so change the file, both tests and both sides together.
- **Sending:** every message from the phone goes through `src/pkjs/sender.js`, which sends one at a time and retries refused ones. Never call `Pebble.sendAppMessage` directly.
- **Phone JS is ES5** (`var`, `function`), because the phone's engine and the SDK's bundler aren't guaranteed to handle newer syntax. Only `index.js` calls `Pebble`, and the other modules are tested in Node.

## Secrets

The LTA AccountKey is typed into the settings page and saved on the phone. Never commit a key, and never write one into a file in the repo, including test fixtures.

On the PC, `node scripts/lta_arrivals.js <stop> [10,20] [--save name]` fetches live arrivals with the same `lta.js` and `parse.js` the phone runs. It reads the key from `LTA_KEY` or `~/.config/quickbus/lta_key`, which is outside the repo, and never prints it. `--save` writes the raw response to `tests/fixtures/lta/recorded/`, where `parse.test.js` checks every file. Check any new recording before committing it.

## LTA DataMall

The source is LTA's API User Guide (version 6.11, 30 Oct 2026), section 2.1:

- `GET https://datamall2.mytransport.sg/ltaodataservice/v3/BusArrival?BusStopCode=<5 digits>`, with the key in the `AccountKey` header. The data updates every 20 seconds.
- Each service has `NextBus`, `NextBus2` and `NextBus3`. A slot with no bus has blank strings. A service that isn't running is **left out of the response**, and the response can be empty during maintenance. So a chosen bus with no data still gets a row, shown as `- - -`.
- LTA's advice for apps, which QuickBus follows: round minutes **down**, and colour the load green (SEA), amber (SDA) and red (LSD). Black-and-white watches draw no bar, an outlined bar and a solid bar instead (`model/load_style.c`).

## Workflow

- Every change goes on a branch (one per milestone or fix), never on `main`.
- Commits are `type(scope): summary`, where type is `feat`, `fix`, `docs`, `ci`, `build` or `chore`.
- Verify (build, emulator, watch), then `git merge --ff-only` into local `main`.
- Ask before any push. The repo is public: never force-push, and keep personal data (your own stops, keys, IPs) out of commits and fixtures.
- `docs/images/icon.png` is the picture the Pebble phone app loads (`images.list` in `package.json`), from `main` on GitHub: don't move or rename it.

## CI and releases

- `.github/workflows/build.yml` runs the tests and `pebble build` on every push to `main` and every pull request, and keeps the `.pbw` for 14 days on the run's page. Both workflows pin pebble-tool and the SDK version at their top; change them together, with the local install.
- **Actions are pinned to commit SHAs**, with the version in a comment (`actions/checkout@<sha> # v7.0.1`), so a moved tag can't change what runs. Pin any new action the same way. `.github/dependabot.yml` opens a monthly pull request that updates both the SHA and the comment.
- **Version:** `package.json`'s `version`, in semantic versioning; the watch allows each number up to 255. `scripts/release.sh` (`--dry-run` to preview) raises it from the commit prefixes since the last `v*` tag (`fix:` the patch, `feat:` the minor, a breaking change the major, or the minor before 1.0), renames `## Unreleased` in `CHANGELOG.md` to the version, commits and tags on `main` (its one exception to branching), and never pushes. So a change people will notice is `feat:` or `fix:`, and anything else isn't.
- Before a release, write what's new for users under `## Unreleased` in `CHANGELOG.md`.
- `git push --follow-tags` starts `.github/workflows/release.yml`, which builds `quickbus.pbw` from the tag on GitHub, fills `.github/release-notes.md` with `scripts/release_notes.py`, and creates a **draft** release for the user to publish. Never upload a local build to a release, and never move or delete a published tag.
- Wait for the previous push's Build run to pass before pushing a release tag.
- **Appstore:** after the user publishes the GitHub release, `.github/workflows/publish.yml` (run by hand on `main`: `gh workflow run publish.yml -f tag=vX.Y.Z`) uploads that release's `quickbus.pbw` to the Pebble appstore, after checking its SHA-256 against the release notes. The store trusts that file on `main` through GitHub's OIDC token (registered in the developer portal), so there are no store credentials anywhere: never rename the file or run it from another branch. By default it lands as a draft in the dashboard (`go_live` makes it live). Screenshots and listing text are still set in the dashboard.
