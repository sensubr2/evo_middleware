var apps = [
  ['ardstart.jpg','ARD Startleiste - launcher application for all ARD services (includes<br />dynamic application / description updates, backgrounds for radio).','http://itv.mit-xperts.com/ardstart/index.php','http://itv.ard.de/ardstart/index.php'],
  ['ardepg.jpg','ARD EPG - program guide for more than 100 services<br />(includes advanced search capabilities, regions, video trailers).','http://itv.mit-xperts.com/ardepg/index.php','http://itv.ard.de/ardepg/index.php'],
  ['fritz.png','Radio Fritz! - a simple radio page<br />with web cam and playlist.','http://itv.mit-xperts.com/fritz/index.php','http://itv.ard.de/fritz/index.php'],
  ['presseclub.png','Presseclub - an interactive application<br />for a politics talk show.','http://itv.mit-xperts.com/presseclub/','http://itv.ard.de/presseclub/'],
  ['wfnb.png','Wir fahren nach Berlin -<br />a showcase for an interactive application for kids.','http://itv.mit-xperts.com/wfnb/index.html','http://itv.ard.de/wfnb/index.html'],
  ['testsuite.png','Testsuite for HbbTV implementors -<br />various tests for HbbTV-compliant Set-Top-Boxes.','http://itv.mit-xperts.com/hbbtvtest/index.php','http://itv.mit-xperts.com/hbbtvtest/index.php'],
  ['mitxprod.png','A small introduction to all our<br />DVB broadcasting products.','http://itv.mit-xperts.com/mitxpprod/index.php','http://itv.mit-xperts.com/mitxpprod/index.php'],
  ['wm2010.png','Soccer world championship 2010 -<br />interactive statistics and upcoming events.','http://itv.mit-xperts.com/wm2010/index.php','http://itv.mit-xperts.com/wm2010/index.php'],
  ['channel21.png','Channel 21 Home Shopping Application -<br />with selected product and corresponding videos.','http://itv.mit-xperts.com/channel21/index.php?autoshow=1','http://itv.mit-xperts.com/channel21/index.php?autoshow=1'],
  ['rbbtext.jpg','rbb HD teletext -<br />HbbTV teletext replacement.','http://itv.mit-xperts.com/rbbtext/index.php','http://itv.mit-xperts.com/rbbtext/index.php'],
  ['eutelsat.jpg','Eutelsat KabelKiosk choice portal -<br />portal application for Video-on-Demand app','http://itv.mit-xperts.com/eutelsat/base/?oid=302','https://choice-ce.nowtilus.tv/base/?oid=302&selid=1'],
  ['ardolympia.jpg','ARD/ZDF olympia live - watch live streams<br />and background infos for the olympic games 2012','http://itv.mit-xperts.com/zdfolympia/?design=1','http://hbbtv.zdf.de/olympia/?design=1'],
  ['zdfstart.jpg','ZDF launch bar -<br />launcher for all ZDF HbbTV services with deep URL support.','http://itv.mit-xperts.com/zdfstart/index.php?autoshow=1','http://hbbtv.zdf.de/zdfstart/index.php?autoshow=1'],
  ['zdfmediathek.png','ZDF mediathek -<br />access to all ZDF videos and slide shows.','http://itv.mit-xperts.com/zdfmediathek/index.php','http://hbbtv.zdf.de/zdfmediathek/index.php'],
  ['zdfhjplus.jpg','ZDF heutejounal plus - an interactive news app<br />(provides additional background info on current topics)','http://itv.mit-xperts.com/zdfhjplus/index.php','http://hbbtv.zdf.de/zdfhjplus/index.php'],
  ['appgallery.jpg','HbbTV App Gallery - open application portal<br />register you own applications today!','http://itv.mit-xperts.com/appgallery/HbbTV/html/index.php?devel=1','http://itv.mit-xperts.com/appgallery/HbbTV/html/index.php?devel=1'],
];
var entrysize = 250;
var baroffset = 34+2*entrysize;
var selidx = 0;
var barpos = 0;
var gobarpos = 0;
var bardivs = new Array();
var appidxtodiv = new Array();
var movtimer = false;
var demotimer = false;
var demomode = false;

function initBar() {
  var i;
  for (i=0; i<apps.length; i++) {
    appidxtodiv[i] = -1;
  }
  for (i=0; i<6; i++) {
    var appidx = (i+apps.length-2)%apps.length;
    bardivs[i] = document.getElementById('app'+i);
    bardivs[i].style.backgroundImage = 'url(img/'+apps[appidx][0]+')';
    appidxtodiv[appidx] = i;
  }
  //document.getElementById('descr').innerHTML = apps[0][1];
  goDemoTimer();
}
function setBarpos(i) {
  barpos = i;
  var x = i+baroffset-2*entrysize+212;
  if (x<0) x += Math.ceil(-x/entrysize)*entrysize;
  x = (x%entrysize)-212;
  var idx = -Math.floor((i+baroffset+212)/entrysize);
  var al = apps.length;
  if (idx<0) idx += Math.ceil(-idx/al)*al;
  var appidx, dividx;
  for (var i=0; i<6; i++) {
    appidx = (i+idx)%al;
    dividx = appidxtodiv[appidx];
    if (dividx<0) {
      var removeapp = (idx+al-1)%al;
      if (appidxtodiv[removeapp]<0) removeapp = (6+idx)%al;
      dividx = appidxtodiv[removeapp];
      appidxtodiv[removeapp] = -1;
      appidxtodiv[appidx] = dividx;
      bardivs[dividx].style.backgroundImage = 'url(img/'+apps[appidx][0]+')';
    }
    bardivs[dividx].style.left = x+'px';
    x += entrysize;
  }
}
function adjustBarpos() {
  var diff = gobarpos-barpos;
  if (diff==0) {
    movtimer = false;
    return;
  }
  var abs = Math.abs(diff);
  if (abs>500) {
    abs = 125;
  } else if (abs>250) {
    abs = 40;
  } else if (abs>40) {
    abs = 20;
  } else if (abs>10) {
    abs = 10;
  }
  setBarpos(diff>0 ? barpos+abs : barpos-abs);
  if (barpos==gobarpos) {
    movtimer = false;
    return;
  }
  movtimer = setTimeout(function() {adjustBarpos();}, 25);
}
function moveEntry(diff) {
  goDemoTimer();
  gobarpos += diff*entrysize;
  selidx = -Math.floor(gobarpos/entrysize);
  if (selidx<0) selidx += Math.ceil(-selidx/apps.length)*apps.length;
  selidx = selidx%apps.length;
  //document.getElementById('descr').innerHTML = apps[selidx][1];
  if (!movtimer) adjustBarpos();
}

function goDemoTimer() {
  if (demotimer) clearTimeout(demotimer);
  demotimer = setTimeout(function() {
    demomode = 1;
    moveEntry(-1);
  }, demomode?3000:12000);
}

function showApplication() {
  try {
    var app = document.getElementById('appmgr').getOwnerApplication(document);
    app.show();
    app.activate();
  } catch (e) {
    // ignore
  }
}
function registerKeys(stage) {
  var mask = 1;
  if (stage) {
    mask += 0x2+0x4+0x8+0x10+0x40+0x100+0x200;
  }
  try {
    document.getElementById('oipfcfg').keyset.value = mask;
  } catch (e) {
    // ignore
  }
}
function registerKeyEventListener() {
  try {
    document.addEventListener("keydown", function(e) {
      if (handleKeyCode(e.keyCode)) {
        e.preventDefault();
      }
    }, false);
  } catch (e) {
    alert('This web site requires an HbbTV compliant browser (no IE, but Firefox works).');
  }
  try {
    var elem = document.getElementById('appcontainer');
    elem.addEventListener("click", function(e) {
      var x = e.pageX;
      if (x<510) {
        handleKeyCode(VK_LEFT);
        if (x<250) handleKeyCode(VK_LEFT);
      } else if (x>770) {
        handleKeyCode(VK_RIGHT);
        if (x>1030) handleKeyCode(VK_RIGHT);
      } else {
        handleKeyCode(VK_ENTER);
      }
    }, false);
  } catch (e) {
    // ignore
  }
}

function handleKeyCode(keyCode) {
  demomode = false;
  if (keyCode==VK_LEFT) {
    moveEntry(1);
    return true;
  } else if (keyCode==VK_RIGHT) {
    moveEntry(-1);
    return true;
  } else if (keyCode==VK_ENTER) {
    goDemoTimer();
    runApp(apps[selidx][2], apps[selidx][3]);
    return true;
  }
  return false;
}

function runApp(demourl, realurl) {
  // realurl = demourl.replace('itv.mit-xperts.com','192.168.35.15');
  document.location.href = realurl;
}

