
describe("AMP Player - Events for Invalid DVB URL - Invalid video format extention ", function() {
    
    beforeEach(function() {
      videoAddElement();   	  
	  jasmine.DEFAULT_TIMEOUT_INTERVAL = vidTimeOut;
    });
    afterEach(function(done) {
      document.getElementById("vidTagHolder").innerHTML = "";
      videoPostAction();	  
	  done();
    });

    perTest_url = "ftp://2C.C.66"; 

    var MEDIA_ERR_ABORTED = 1;
    var MEDIA_ERR_NETWORK = 2;
    var MEDIA_ERR_DECODE = 3;
    var MEDIA_ERR_SRC_NOT_SUPPORTED = 4;
    var newUrl = perTest_url;    

    it("checks the error event for invalid video format", function(done) {        
        ampObj.addEventListener('error', function() {expect(ampObj.error.code).toEqual(MEDIA_ERR_SRC_NOT_SUPPORTED);			
        done();
        });  
        videoPlay(newUrl);
    });
    videoInvalidate();
});

describe("AMP Player - Events for Invalid DVB URL - Valid protocol but invalid address ", function() {
    
    beforeEach(function() {
        videoAddElement();		
	    jasmine.DEFAULT_TIMEOUT_INTERVAL = vidTimeOut;
    });
    afterEach(function(done) {
      document.getElementById("vidTagHolder").innerHTML = "";
      videoPostAction();	  
	  done();
    });

    perTest_url = "dvb://2.C.6";

    var MEDIA_ERR_ABORTED = 1;
    var MEDIA_ERR_NETWORK = 2;
    var MEDIA_ERR_DECODE = 3;
    var MEDIA_ERR_SRC_NOT_SUPPORTED = 4;
    var newUrl = perTest_url;   

    it("checks the error event for invalid DVB URL ", function(done) {        
        ampObj.addEventListener('error', function() {expect(ampObj.error.code).toEqual(MEDIA_ERR_SRC_NOT_SUPPORTED);			
        done();
        });		
        videoPlay(newUrl);
    });
    videoInvalidate();
});
