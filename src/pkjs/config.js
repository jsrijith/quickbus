// The settings page, which Clay (@rebble/clay) builds and the Pebble phone app
// shows. Each field's messageKey is the name settings.js reads it by. Clay
// never sends these to the watch (autoHandleEvents is off in index.js).
//
// Kept compact so all 4 slots fit without much scrolling: each slot is a card
// of two rows (its name; then its stop and buses side by side), laid out by
// config_style.js. Placeholders carry the hints instead of descriptions.

function slotSection(n) {
  return {
    type: 'section',
    items: [
      {
        type: 'input',
        messageKey: 'Slot' + n + 'Name',
        group: 'slot-name',  // config_style.js finds each slot's card by this
        label: 'Slot ' + n,
        defaultValue: '',
        attributes: { placeholder: n === 1 ? 'Name, e.g. Home' : 'Name' },
      },
      {
        type: 'input',
        messageKey: 'Slot' + n + 'Code',
        label: 'Stop',
        defaultValue: '',
        attributes: { placeholder: '5 digits', type: 'tel', maxlength: 6 },
      },
      {
        type: 'input',
        messageKey: 'Slot' + n + 'Buses',
        label: 'Buses',
        defaultValue: '',
        attributes: { placeholder: n === 1 ? '10, 20 (empty = all)' : 'empty = all' },
      },
    ],
  };
}

module.exports = [
  { type: 'text', defaultValue: 'Up to 4 stops, shown on the watch in this order.' },
  slotSection(1),
  slotSection(2),
  slotSection(3),
  slotSection(4),
  {
    type: 'section',
    items: [
      {
        type: 'input',
        messageKey: 'LtaKey',
        label: 'LTA key',
        defaultValue: '',
        attributes: { type: 'password', autocomplete: 'off', placeholder: 'stays on this phone' },
      },
    ],
  },
  { type: 'submit', defaultValue: 'Save' },
  // Required by the Singapore Open Data Licence, under which LTA publishes
  // the data: a notice of the source, linking to the licence. Also says
  // QuickBus isn't LTA's, which the licence asks apps not to suggest.
  {
    type: 'text',
    defaultValue: 'Contains information from LTA DataMall (Bus Arrival and Bus Stops), ' +
      'accessed live, which is made available under the terms of the ' +
      '<a href="https://datamall.lta.gov.sg/content/datamall/en/SingaporeOpenDataLicence.html">' +
      'Singapore Open Data Licence version 1.0</a>. ' +
      'QuickBus is not affiliated with or endorsed by LTA.',
  },
];
