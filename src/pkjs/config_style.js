// Clay's "custom function": runs inside the settings page once it's built,
// and tightens Clay's roomy layout so all 4 slots fit with little scrolling:
// labels sit beside their inputs, the spacing is smaller, and each slot's stop
// and buses share a row.
//
// Clay turns this function into text and runs it in the page, so it must not
// use anything from outside itself, and must stay ES5.

module.exports = function () {
  var clayConfig = this;

  var css = [
    'body { padding: 0 0.5rem 0.5rem !important; }',
    '.component-text { padding: 0.5rem 0.25rem 0 !important; color: #a4a4a4; font-size: 0.9rem; }',
    '.section { margin-top: 0.5rem !important; }',
    '.section > .component { margin-top: 0 !important; padding: 0.3rem 0.6rem !important; }',
    '.section > .component:after { display: none !important; }',
    // Clay pads every label by .7rem; the component's own padding is enough.
    '.component-input label { display: flex !important; align-items: center; padding: 0 !important; }',
    '.component-input .label { padding: 0 0.5rem 0 0 !important; flex: 0 0 auto; }',
    // Clay caps an input at half the row and pushes it right; let it fill.
    '.component-input .input { margin: 0 !important; min-width: 0 !important; max-width: none !important; flex: 1 1 auto; }',
    '.component-input input { width: 100% !important; }',
    '.component-input input { min-height: 0 !important; padding: 0.35rem 0.5rem !important; }',
    // A slot: its name across the top, then stop and buses side by side.
    '.qb-slot { display: grid !important; grid-template-columns: 2fr 3fr; padding: 0.2rem 0 !important; }',
    '.qb-slot > .component:first-child { grid-column: 1 / -1; }',
    '.qb-slot > .component:first-child .label { font-weight: bold; }',
    '.qb-slot > .component:nth-child(2) { padding-right: 0.2rem !important; }',
    '.qb-slot > .component:nth-child(3) { padding-left: 0.2rem !important; }',
    '.component-submit { padding-top: 0.6rem !important; }',
    // The data notice at the end: small, after Save.
    '.component-submit ~ .component-text { font-size: 0.75rem; line-height: 1.3; }',
    '.component-text a { color: #a4a4a4; }',
  ].join('\n');

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    var style = document.createElement('style');
    style.textContent = css;
    document.head.appendChild(style);

    clayConfig.getItemsByGroup('slot-name').forEach(function (item) {
      var card = item.$element[0].parentNode;
      if (card && card.classList) {
        card.classList.add('qb-slot');
      }
    });
  });
};
