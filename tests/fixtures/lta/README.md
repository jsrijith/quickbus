# LTA Bus Arrival fixtures

Responses in the shape of LTA DataMall's `v3/BusArrival`, used by
`tests/pkjs/parse.test.js`. They follow the sample response in LTA's API User
Guide (version 6.11, section 2.1):

- `busy_stop.json`: three services. 15 has three buses with each load and
  type; 150 is running to the timetable (`Monitored: 0`) with no third bus;
  960e has only one bus.
- `night_stop.json`: one last bus; `NextBus2` and `NextBus3` are blank.
- `no_services.json`: no services, as LTA returns when no bus is running or
  during maintenance.

Real responses saved with `scripts/lta_arrivals.js --save <name>` go in
`recorded/`. They hold no key, but check before committing one, and record
well-known public stops (such as `01012`, Hotel Grand Pacific), never your
own home or work stop: a stop code says where someone goes.

`bus_stops_page.json` is in the shape of `BusStops` (section 2.4): the
first three stops of the list, as an OData `value` array. The real list
comes in pages of 500, fetched with `$skip`.
