# Security policy

## Reporting a problem

Please report security problems privately, not in a public issue. On GitHub, open the
**Security** tab of this repository and choose **Report a vulnerability**. Only the maintainer
can see the report.

Say what the problem is, how to reproduce it, and what someone could do with it. Please leave
any real LTA key out of the report.

## Supported versions

Only the latest release gets fixes. Before reporting, check that the problem is still there in
the [latest release](https://github.com/jsrijith/quickbus/releases/latest).

## What counts

For example:

- the LTA DataMall key leaving the phone for anywhere but LTA DataMall, or showing up in logs;
- the settings page, or data from LTA, making the phone app do something it shouldn't;
- a message from the phone making the watch app crash or read memory it shouldn't;
- the workflows in `.github/workflows/`, which build and release the app.

Wrong or late bus times, and problems in LTA DataMall itself, aren't security problems. Report
those as an ordinary issue, or to LTA.

## What to expect

QuickBus is a hobby project, looked after in spare time. Reports are answered as soon as
possible, without a promised time. Once a fix is released, the report can be published as a
GitHub security advisory, with credit to the reporter if they want it.
