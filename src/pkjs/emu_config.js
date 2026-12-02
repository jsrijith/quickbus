// The settings page in the emulator.
//
// In the emulator, Clay doesn't return its page: it returns a link to an old
// Pebble helper page that shows the form in a frame and fills in where to
// send it. Browsers no longer let that frame, on a public website, send the
// form to pebble-tool on localhost, so Submit fails. directUrl() turns the
// link back into the page itself, which pebble-tool saves to a file and
// opens directly, and the page reads pebble-tool's address from its own URL.
//
// Pure: no Pebble calls, so it is tested in Node (tests/pkjs/emu_config.test.js).

var OLD_HELPER = 'http://clay.pebble.com.s3-website-us-west-2.amazonaws.com/#';
var DATA_PREFIX = 'data:text/html;charset=utf-8,';

// In Clay's page this is window.returnTo="$$RETURN_TO$$", which the old
// helper filled in.
var PLACEHOLDER = '"$$RETURN_TO$$"';

// Runs in the browser: pebble-tool's return_to parameter, or Clay's default
// until pebble-tool's script has added it.
var READ_RETURN_TO =
  '(function(){var m=/[?&]return_to=([^&]*)/.exec(location.search);' +
  'return m?decodeURIComponent(m[1]):"pebblejs://close#"})()';

// The URL to open: the page itself for Clay's emulator link; any other URL
// unchanged.
function directUrl(url) {
  if (url.indexOf(OLD_HELPER) !== 0) {
    return url;
  }
  var html = decodeURIComponent(url.slice(OLD_HELPER.length));
  // split and join, not replace, which treats $$ in its arguments specially.
  html = html.split(PLACEHOLDER).join(READ_RETURN_TO);
  return DATA_PREFIX + encodeURIComponent(html);
}

module.exports = { directUrl: directUrl };
