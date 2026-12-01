# CLAUDE.md

QuickBus is a Pebble watchapp for Singapore bus arrival times, built step by step to learn Pebble development. Open it and it shows the arrivals for your preset stop and buses. It targets the Pebble Time 2 (`emery`, 200x228, 64 colours).

## Commands

Run these from WSL. `pebble` is in `~/.local/bin` (pebble-tool, installed with `uv`).

```bash
pebble build                         # build build/quickbus.pbw
pebble install --emulator emery      # run in the emulator (window via WSLg)
pebble install --phone <phone-ip>    # install on the watch through the Android Pebble app
pebble logs --phone <phone-ip>       # watch and phone logs
```

For `--phone`, turn on the developer connection from the **Devices** tab of the Android Pebble app (port 9000). The first time the app is installed, the phone asks you to approve each Internet domain in `usesPermissions`. Machine-specific details, such as the phone's IP, are in `CLAUDE.local.md`, which isn't committed.

## Architecture

The watch has no internet. Phone-side PebbleKit JS (`src/pkjs/`) calls LTA DataMall and sends small processed rows to the watch (`src/c/`) over AppMessage.

- Keep pure logic (parsing, time formatting, message packing, distances) in its own modules, apart from I/O, and test it on the PC.
- The phone sends arrival times as epoch seconds, and the watch works out the minutes from its own clock.
- In C, each module has one job and a header: UI code never calls AppMessage, and comms code never touches layers.
- Message keys are defined once, in `package.json` `messageKeys`.

## Secrets

The LTA AccountKey is typed into the settings page and saved on the phone. Never commit a key, and never write one into a file in the repo, including test fixtures.

## Workflow

- Every change goes on a branch (one per milestone or fix), never on `main`.
- Commits are `type(scope): summary`, where type is `feat`, `fix`, `docs`, `ci`, `build` or `chore`.
- Verify (build, emulator, watch), then `git merge --ff-only` into local `main`.
- Ask before any push.
