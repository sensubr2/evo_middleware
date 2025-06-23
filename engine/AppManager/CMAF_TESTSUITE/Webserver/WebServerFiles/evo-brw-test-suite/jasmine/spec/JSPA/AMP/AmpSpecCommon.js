var ampObj;
var perTest_url;
var perTest_dur;
var perTest_vidHeight;
var perTest_vidWidth;

var vidTimeOut = 15000;

function videoInvalidate() {
  perTest_url = undefined;
  perTest_dur = undefined;
  perTest_vidHeight = undefined;
  perTest_vidWidth = undefined;
}

function videoPostAction() {

}

function videoAddElement() {
    // Creating Video Tag For testing
    try {
      if (document.getElementById("vidTagHolder") == undefined) {
        var holder = document.createElement('div');
        holder.setAttribute('id', "vidTagHolder");
        holder.setAttribute('style', "position:absolute; left:800; top:200;");
        document.body.appendChild(holder);
      }
      var vidTag = document.createElement('video');
      vidTag.setAttribute('id', "videoTagId");
      vidTag.setAttribute('height', 200);
      vidTag.setAttribute('width', 200);
      vidTag.setAttribute('autoplay', true);
      //vidTag.setAttribute('controls', true);

      document.getElementById("vidTagHolder").innerHTML = "";
      document.getElementById("vidTagHolder").appendChild(vidTag);
      ampObj = new window.cisco.amp("videoTagId");
    } catch (e) {
        console.log("TestGoodPlayback " + e);
    }
}

function videoPlay(vidUrl) {
    ampObj.src = vidUrl;
    ampObj.load();
}

xdescribe("AMP Player", function() {
  it("validates window.cisco object", function() {
    expect(window.cisco).toBeDefined();
  });
  it("validates window.cisco.amp object", function() {
      expect(window.cisco.amp).toBeDefined();
  });
});