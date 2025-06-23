describe("Video Types Tests", function () {
   
    beforeEach(function() {
        videoAddElement();		
	    jasmine.DEFAULT_TIMEOUT_INTERVAL = vidTimeOut;
    });
    afterEach(function(done) {
        document.getElementById("vidTagHolder").innerHTML = "";		
		setTimeout(function() {console.log("10 secs timemout is called");done();}, 10000);		
    });

	it("plays a 3 Mbps video", function(done) {	  
	  ampObj.addEventListener('ended', function() {
        expect(ampObj.ended).toBe(true);		
        done();
      }); 
	  
        ampObj.src = "http://webscape.in.nds.com/webscape/evo-brw-test-suite/video-test-files/high-bitrate/h264_720p_mp_3.1_3mbps_aac_shrinkage.mp4"		
        ampObj.load();
	});	
	
	it("plays a 6 Mbps NTSC video", function(done) {	   
	   ampObj.addEventListener('ended', function() {
        expect(ampObj.ended).toBe(true);		
        done();
	  }); 
		
       ampObj.src = "http://webscape.in.nds.com/webscape/evo-brw-test-suite/video-test-files/high-bitrate/h264_720p_hp_5.1_6mbps_ac3_planet_NTSC.mp4";
       ampObj.load();
	});
	
	it("plays a 10 Mbps video", function(done) {	  
	   ampObj.addEventListener('ended', function() {
       expect(ampObj.ended).toBe(true);		
       done();
	  }); 
		
        ampObj.src = "http://webscape.in.nds.com/webscape/evo-brw-test-suite/video-test-files/high-bitrate/Jellyfish-10-Mbps.mp4";
        ampObj.load();
	});
	
});
