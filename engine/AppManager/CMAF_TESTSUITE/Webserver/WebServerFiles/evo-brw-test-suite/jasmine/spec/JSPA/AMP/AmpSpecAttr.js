//perTest_url = "dvb://2C.C.66";
perTest_url = "http://webscape.in.nds.com/webscape/Suraj/songs/movie_karadi.mp4"

perTest_vidHeight = 512;
perTest_vidWidth = 1280;

describe("AMP Player - Attributes", function() {
	var originalTimeout;
	beforeEach(function(done) {
		videoAddElement();
		originalTimeout = jasmine.DEFAULT_TIMEOUT_INTERVAL;
		jasmine.DEFAULT_TIMEOUT_INTERVAL = vidTimeOut;
		done();
	});
	afterEach(function(done) {
		document.getElementById("vidTagHolder").innerHTML = "";
		videoPostAction();
		done();
	});

	var newUrl = perTest_url;
	var newHeight = perTest_vidHeight;
	var newWidth = perTest_vidWidth;
		
	it("checks the video src " + newUrl + " ", function(done) {
		var spy = function() {	
		   ampObj.removeEventListener('playing', spy); 
		   expect(ampObj.src).toBe(newUrl);		
		   done();
		};
		ampObj.addEventListener('playing', spy);

		videoPlay(newUrl);
	}); 

	it("checks the video height to be " + newHeight + " pixels", function(done) {
		var spy = function() {	
		   ampObj.removeEventListener('playing', spy); 
		   expect(ampObj.videoHeight).toBe(newHeight);		
		   done();
		};
		ampObj.addEventListener('playing', spy);

		videoPlay(newUrl);
	});

	it("checks the video width to be " + newWidth + " pixels", function(done) {
		var spy = function() {	
		   ampObj.removeEventListener('playing', spy); 
		   expect(ampObj.videoWidth).toBe(newWidth);		
		   done();
		};
		ampObj.addEventListener('playing', spy);

		videoPlay(newUrl);
	}); 
});



