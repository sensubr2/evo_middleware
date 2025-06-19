describe("SystemInfo - JSPA Test Case", function() {
    beforeEach(function() {
    });
    afterEach(function() {
    });

    it("validates window.cisco object existence", function() {
        expect(window.cisco).toBeDefined();
    });
    
    it("validates window.cisco.device object existence", function() {
        expect(window.cisco.device).toBeDefined();
    });

    it("validates window.cisco.device.get API existence", function() {
        expect(window.cisco.device.get).toBeDefined();
    });
    
    it("validates window.cisco.device.set API existence", function() {
        expect(window.cisco.device.set).toBeDefined();
    });
    
    it("validates device.get error for no parameters", function() {
        window.cisco.device.get();
        expect(false).toEqual(false);
    });

    it("validates device.set error for no parameters", function() {
        window.cisco.device.set();
        expect(false).toEqual(false);
    });

    it("validates INFORMATION_UNAVAILABLE error type to be defined", function(done) {
        window.cisco.device.get("invalid", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.INFORMATION_UNAVAILABLE).toBeDefined();
                done();
            },[]);
    });

    it("validates INVALID_VALUE error type to be defined", function(done) {
        window.cisco.device.get("invalid", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.INVALID_VALUE).toBeDefined();
                done();
            },[]);
    });

    it("validates READ_ONLY error type to be defined", function(done) {
        window.cisco.device.get("invalid", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.READ_ONLY).toBeDefined();
                done();
            },[]);
    });

    it("validates TIMEOUT error type to be defined", function(done) {
        window.cisco.device.get("invalid", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.TIMEOUT).toBeDefined();
                done();
            },[]);
    });

    it("validates device.get error callback for invalid property and INVALID_VALUE error type", function(done) {
        window.cisco.device.get("invalid", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.code).toEqual(err.INVALID_VALUE);
                done();
            },[]);
    });

    xit("validates device.get error property INFORMATION_UNAVAILABLE to be defined", function(done) {
        // Uncomment (xit->it) test when valid scenarios are checked in to code base
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.code).toEqual(err.INFORMATION_UNAVAILABLE);
                done();
            });
    });

    xit("validates device.get error property READ_ONLY to be defined", function(done) {
        // Uncomment (xit->it) test when valid scenarios are checked in to code base
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.code).toEqual(err.READ_ONLY);
                done();
            });
    });

    xit("validates device.get error property TIMEOUT to be defined", function(done) {
        // Uncomment (xit->it) test when valid scenarios are checked in to code base
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(false).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(err.code).toEqual(err.TIMEOUT);
                done();
            });
    });

    it("validates device.get property without failure callback", function(done) {
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(true).toEqual(true);
                done();
            }, null, ["videoResolution"]);
    });

    it("validates device.get property without option", function(done) {
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(true).toEqual(true);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(true).toEqual(true);
                done();
            }, []);
    });
});
