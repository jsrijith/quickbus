// Made-up favourite slots, sent from the phone until LTA data arrives (M3 to
// M5). The third slot only exists here, so seeing it on the watch proves the
// data came from the phone.

var SEATS = 1;
var STANDING = 2;
var LIMITED = 3;
var SINGLE = 1;
var DOUBLE = 2;

// m minutes and a bit from now, so the watch shows "m". 0 = no bus.
function inMinutes(nowSeconds, m) {
  return m === null ? 0 : nowSeconds + m * 60 + 30;
}

function row(nowSeconds, service, minutes, load) {
  return {
    service: service,
    next: minutes.map(function (m) { return inMinutes(nowSeconds, m); }),
    load: load,
    type: minutes.map(function (m) { return m === null ? 0 : (m % 2 ? DOUBLE : SINGLE); }),
  };
}

function homeStops(nowSeconds) {
  return [
    {
      code: '00001',
      name: 'Bus stop name 1',
      rows: [
        row(nowSeconds, '10', [0, 8, 20], [SEATS, SEATS, STANDING]),
        row(nowSeconds, '20', [3, 10, 15], [STANDING, SEATS, SEATS]),
      ],
    },
    {
      code: '00002',
      name: 'Bus stop name 2',
      rows: [row(nowSeconds, '70', [0, 2, 10], [LIMITED, STANDING, SEATS])],
    },
    {
      code: '00003',
      name: 'Sent by phone',
      rows: [row(nowSeconds, '90', [5, 17, null], [SEATS, SEATS, 0])],
    },
  ];
}

module.exports = { homeStops: homeStops };
