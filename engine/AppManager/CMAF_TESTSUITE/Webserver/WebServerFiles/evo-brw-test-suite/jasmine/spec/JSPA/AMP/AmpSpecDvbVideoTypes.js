
describe("Video Types Tests", function () {
    var originalTime;
    beforeEach(function() {
        videoAddElement();
		originalTime = jasmine.DEFAULT_TIMEOUT_INTERVAL;
	    jasmine.DEFAULT_TIMEOUT_INTERVAL = vidTimeOut;
    });
    afterEach(function(done) {
        document.getElementById("vidTagHolder").innerHTML = "";		
        done();		
    });

	it("plays a DVB triplet URI video", function(done) {	
        ampObj.addEventListener('playing', function() {         
        done();		
        });  
	  
        ampObj.src = "dvb://2C.C.66";
        ampObj.load();
	});
	
});
