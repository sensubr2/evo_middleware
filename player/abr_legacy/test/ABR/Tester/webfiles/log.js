var t;
function stop_scroll() { 
  clearTimeout(t);
}
function auto_scroll_log() {
  var log = document;
  log.scrollY = log.scrollMaxY;
  t = setTimeout(auto_scroll_log, 30);
}

auto_scroll_log();