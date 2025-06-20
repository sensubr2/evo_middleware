function addEventSpy(evt, done) {
	var spy = function () { 
	    ampObj.removeEventListener(evt, spy); 
		done(); 
	};
    ampObj.addEventListener(evt, spy);
}
describe("AMP Player - Events for valid live DVB URL", function() {
	var originalTimeout;
	perTest_url = "dvb://2C.C.6C";
       perTest_url_abort = "dvb://2C.C.66";
	//for DVB the interval is set to 20sec cause we expect certain events to come by that interval
    perTest_dur = 20;

    var newUrl = perTest_url;
    var newDur = perTest_dur;
    var newUrl_abort=perTest_url_abort;
	
    beforeEach(function(done) {
        videoAddElement();
		originalTimeout = jasmine.DEFAULT_TIMEOUT_INTERVAL;
		// give some delay till after the video playback completes
	    jasmine.DEFAULT_TIMEOUT_INTERVAL = (newDur * 1000) + 1000;
		done();
    });
    afterEach(function(done) {
		jasmine.DEFAULT_TIMEOUT_INTERVAL = originalTimeout;
        document.getElementById("vidTagHolder").innerHTML = "";
        videoPostAction();
		done();
    });

    it("checks the loadstart event ", function(done) {
        addEventSpy('loadstart', done);
		console.log(newUrl);
        videoPlay(newUrl);
    });
    it("checks the progress event ", function(done) {
        addEventSpy('progress', done);
        videoPlay(newUrl);
    });
    it("checks the loadedmetadata event ", function(done) {
        addEventSpy('loadedmetadata', done);
        videoPlay(newUrl);
    });
    it("checks the loadeddata event ", function(done) {
        addEventSpy('loadeddata', done);
        videoPlay(newUrl);
    });
    it("checks the canplay event", function(done) {
        addEventSpy('canplay', done);
        videoPlay(newUrl);
    });
    it("checks the canplaythrough event", function(done) {
        addEventSpy('canplaythrough', done);
        videoPlay(newUrl);
    });
    it("checks the playing event", function(done) {
        addEventSpy('playing', done);
        videoPlay(newUrl);
    });
    it("checks the durationchange event", function(done) {
        addEventSpy('durationchange', done);
        videoPlay(newUrl);
    });

    // we need to wait till the end of the playback
    it("checks the ended event", function(done) {	    
        addEventSpy('ended', done);
        videoPlay(newUrl);
    });

    // TODO: Enhance this to check for timeupdate on each second is received correctly
    it("checks the timeupdate event", function(done) {
        addEventSpy('timeupdate', done);
        videoPlay(newUrl);
    });
    it("checks the play event", function(done) {
        addEventSpy('play', done);
        videoPlay(newUrl);
    });
	
    it("checks the volume change event", function(done) {
        addEventSpy('volumechange', done);
        videoPlay(newUrl);
		
		ampObj.volume -= 0.1;
		ampObj.volume += 0.1;
    });

    it("checks the abort event", function(done) {
        addEventSpy('abort', done);
        videoPlay(newUrl_abort);

    });

    // All events which are not expected 
    it("checks the events which are not expected", function(done) {
        var suspendSpy = jasmine.createSpy();
        ampObj.addEventListener('suspend', suspendSpy);

        var abortSpy = jasmine.createSpy();
        ampObj.addEventListener('abort', abortSpy);

        var errorSpy = jasmine.createSpy();
        ampObj.addEventListener('error', errorSpy);

        var emptiedSpy = jasmine.createSpy();
        ampObj.addEventListener('emptied', emptiedSpy);

        var stalledSpy = jasmine.createSpy();
        ampObj.addEventListener('stalled', stalledSpy);

        var waitingSpy = jasmine.createSpy();
        ampObj.addEventListener('waiting', waitingSpy);
		
		var endedSpy = jasmine.createSpy();
        ampObj.addEventListener('ended', endedSpy);

        setTimeout(function() {
            if (suspendSpy.calls.count())
                console.log("suspendSpy.callCount = " + suspendSpy.calls.count());
            expect(suspendSpy.calls.count()).toBe(0);
            if (abortSpy.calls.count())
                console.log("abortSpy.callCount = " + abortSpy.calls.count());
            expect(abortSpy.calls.count()).toBe(0);
            if (errorSpy.calls.count())
                console.log("errorSpy.callCount = " + errorSpy.calls.count());
            expect(errorSpy.calls.count()).toBe(0);
            if (emptiedSpy.calls.count())
                console.log("emptiedSpy.callCount = " + emptiedSpy.calls.count());
            expect(emptiedSpy.calls.count()).toBe(0);
            if (stalledSpy.calls.count())
                console.log("stalledSpy.callCount = " + stalledSpy.calls.count());
            expect(stalledSpy.calls.count()).toBe(0);
            if (waitingSpy.callCount)
                console.log("waitingSpy.callCount = " + waitingSpy.calls.count());
            expect(waitingSpy.calls.count()).toBe(0);
			if (endedSpy.callCount)
                console.log("endedSpy.callCount = " + endedSpy.calls.count());
            expect(endedSpy.calls.count()).toBe(0);
			done();
        }, (newDur * 1000) + 500);

        videoPlay(newUrl);
    });

    // Events that should not be received 
	// Some events are supported by the HTML standard but not expected here because the MW does not support it
    // suspend, abort, error
    // emptied
    // stalled
    // waiting
	// ended

    // seeking, seeked
    // pause
    // ratechange
    // volumechange

    videoInvalidate();
});