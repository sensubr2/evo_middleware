
describe("AMP Player - Events for Invalid URL - Valid Server but video file not present ", function() {
    
    beforeEach(function() {
      videoAddElement();   	  ;
	  jasmine.DEFAULT_TIMEOUT_INTERVAL = vidTimeOut;
    });
    afterEach(function(done) {
      document.getElementById("vidTagHolder").innerHTML = "";
      videoPostAction();	  
	  done();
    });

    perTest_url = "http://webscape.in.nds.com/webscape/evo-brw-test-suite/video-test-files/good/EndhiranTrailerRunning1.mp4";

    var MEDIA_ERR_ABORTED = 1;
    var MEDIA_ERR_NETWORK = 2;
    var MEDIA_ERR_DECODE = 3;
    var MEDIA_ERR_SRC_NOT_SUPPORTED = 4;
    var newUrl = perTest_url; 

    it("checks the error event", function(done) {        
        ampObj.addEventListener('error', function() {expect(ampObj.error.code).toEqual(MEDIA_ERR_SRC_NOT_SUPPORTED);			
        done();
        });	  
        videoPlay(newUrl);
    });
    videoInvalidate();
});

describe("AMP Player - Events for Invalid URL - Invalid Server(http://a/a.ts) ", function() {
  
    beforeEach(function() {
        videoAddElement();		
	    jasmine.DEFAULT_TIMEOUT_INTERVAL = 100000;
    });
	
    afterEach(function(done) {
      document.getElementById("vidTagHolder").innerHTML = "";
      videoPostAction();	  
	  done();
    });
	
    perTest_url = "http://a/a.xyz";

    var MEDIA_ERR_ABORTED = 1;
    var MEDIA_ERR_NETWORK = 2;
    var MEDIA_ERR_DECODE = 3;
    var MEDIA_ERR_SRC_NOT_SUPPORTED = 4;
    var newUrl = perTest_url;  
   

    it("checks the error event", function(done) {        
        ampObj.addEventListener('error', function() {expect(ampObj.error.code).toEqual(MEDIA_ERR_SRC_NOT_SUPPORTED);			
        done();
      });		
        videoPlay(newUrl);
    });
    videoInvalidate();
});
