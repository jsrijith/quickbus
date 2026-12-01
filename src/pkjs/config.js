// The settings page, which Clay (pebble-clay) builds and the Pebble phone app
// shows. Each field's messageKey is the name settings.js reads it by. Clay
// never sends these to the watch (autoHandleEvents is off in index.js).

function slotSection(n) {
  return {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Slot ' + n },
      {
        type: 'input',
        messageKey: 'Slot' + n + 'Name',
        label: 'Name',
        defaultValue: '',
        attributes: { placeholder: n === 1 ? 'e.g. Home' : 'e.g. Office' },
      },
      {
        type: 'input',
        messageKey: 'Slot' + n + 'Code',
        label: 'Bus stop code',
        description: 'The 5 digits on the bus stop sign. Leave empty to not use this slot.',
        defaultValue: '',
        attributes: { placeholder: 'e.g. 83139', type: 'tel' },
      },
      {
        type: 'input',
        messageKey: 'Slot' + n + 'Buses',
        label: 'Buses',
        description: 'Only these buses are shown, in this order. Leave empty for every bus at the stop.',
        defaultValue: '',
        attributes: { placeholder: 'e.g. 10, 20' },
      },
    ],
  };
}

module.exports = [
  { type: 'heading', defaultValue: 'QuickBus' },
  {
    type: 'text',
    defaultValue: 'Choose up to 4 bus stops, and the buses you want at each. They show on the watch in this order.',
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'LTA DataMall' },
      {
        type: 'input',
        messageKey: 'LtaKey',
        label: 'Account key',
        description: 'Your key from LTA DataMall. It stays on this phone and is never sent to the watch.',
        defaultValue: '',
        attributes: { type: 'password', autocomplete: 'off' },
      },
    ],
  },
  slotSection(1),
  slotSection(2),
  slotSection(3),
  slotSection(4),
  { type: 'submit', defaultValue: 'Save' },
];
