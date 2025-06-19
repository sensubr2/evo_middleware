
describe("JSPA Notification: ", function() {

    beforeEach(function(done) {
        //window.dispatchEvent(new Event("beforeunload"));
       setTimeout(function() { 
            done(); 
        }, 100);
    });
    afterEach(function(done) {
        setTimeout(function() {
            done();
        }, 100);
    }) ;

    it("checks the cisco.notification object presence", function(done) {
        setTimeout(function() {
            expect(window.cisco).toBeDefined();
            expect(window.cisco.notification).toBeDefined();
            done();
        }, 2000);
    });

    it("checks the EventType object presence", function() {
    	expect(window.cisco.notification.EventTypes).toBeDefined();
    });

    it("checks for EVENT_PRESENTATION_STATUS_SIGNAL_LOST definitions", function() {
    	expect(window.cisco.notification.EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST).toBeDefined();
    });

    it("checks for EVENT_PRESENTATION_STATUS_SIGNAL_LOCK definitions", function() {
    	expect(window.cisco.notification.EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOCK).toBeDefined();
    });
	
    it("checks for EVENT_SCHEDULE_UPDATE_SERVICE_LIST definitions", function() {
        expect(window.cisco.notification.EventTypes.EVENT_SCHEDULE_UPDATE_SERVICE_LIST).toBeDefined();
    });

    it("checks for EVENT_SCHEDULE_UPDATE definitions", function() {
        expect(window.cisco.notification.EventTypes.EVENT_SCHEDULE_UPDATE).toBeDefined();
    });

    it("checks for EVENT_PRESENTATION_STATUS_NEW_PROGRAM definitions", function() {
        expect(window.cisco.notification.EventTypes.EVENT_PRESENTATION_STATUS_NEW_PROGRAM).toBeDefined();
    });
	
	it("checks for EVENT_NETWORK_STATUS definitions", function() {
        expect(window.cisco.notification.EventTypes.EVENT_NETWORK_STATUS).toBeDefined();
    });

	it("checks for EVENT_BOOKING_REMINDER definitions", function() {
        expect(window.cisco.notification.EventTypes.EVENT_BOOKING_REMINDER).toBeDefined();
    });
	
    it("checks the notification for EVENT_PRESENTATION_STATUS_SIGNAL_LOST event as function based callback", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var callback1 = function() {
			Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            expect(1).toBe(1);
    		done();
    	};
    	Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);		
    	window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });

    it("checks the notification for EVENT_PRESENTATION_STATUS_SIGNAL_LOST event as object(handleEvent) based callback", function(done) {
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var signalLock = {
            handleEvent: function() {
                Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, signalLock);
                this.testFunc();
            },
            testFunc : function() {
                expect(1).toBe(1);
                done();
            }
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, signalLock);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });

    it("checks the notification for EVENT_SCHEDULE_UPDATE_SERVICE_LIST event as function based callback", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var updatecallback = function() {
			Notify.removeEventListener(EventTypes.EVENT_SCHEDULE_UPDATE_SERVICE_LIST, updatecallback);
            expect(1).toBe(1);
    		done();
    	};
    	Notify.addEventListener(EventTypes.EVENT_SCHEDULE_UPDATE_SERVICE_LIST, updatecallback);		
    	window.cisco.unittest.postEvent(EventTypes.EVENT_SCHEDULE_UPDATE_SERVICE_LIST);	
    });	

    it("checks the notification for EVENT_PRESENTATION_STATUS_SIGNAL_LOST event as object without handleEvent function not to post", function(done) {
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var signalLock = {
            testFunc : function() {
                expect("signalLock").notToCall("should not be called");
                done();
            }
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, signalLock);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
        setTimeout(function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, signalLock);
            expect(1).toBe(1);
            done();
        }, 2000);
    });

    it("checks the notification for EVENT_PRESENTATION_STATUS_SIGNAL_LOCK event", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var callback2 = function() {
			Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOCK, callback2);
            expect(1).toBe(1);
    		done();
    	};
    	Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOCK, callback2);
    	window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOCK);
    });

    it("checks the notification for multiple events", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var count = 0;
    	var closeTest = function() {
            expect(count).toBeGreaterThanEqualTo(3);
			Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback);
			Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOCK, lockCallback);
			Notify.removeEventListener(EventTypes.EVENT_SCHEDULE_UPDATE_SERVICE_LIST, updateCallback);
			done();
    	};
    	var lockCallback = function() {
    		count++;
    	};
    	var lostCallback = function() {
    		count++; 				
    	};
		var updateCallback = function() {
			count++; 	
			closeTest();  
		};

        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOCK, lockCallback);
    	Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback);
		Notify.addEventListener(EventTypes.EVENT_SCHEDULE_UPDATE_SERVICE_LIST, updateCallback);
		
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOCK);
    	window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);	
		window.cisco.unittest.postEvent(EventTypes.EVENT_SCHEDULE_UPDATE_SERVICE_LIST);	
	
    });

    it("checks the notification for 2 callbacks for an event in the registered order", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var count = 0;
    	var closeTest = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2);
            expect(count).toBeGreaterThanEqualTo(2);
            done();

    	};
    	var lostCallback1 = function() { count++; };
    	var lostCallback2 = function() {
    		count++;
    		closeTest();
    	};
    	Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1 );
    	Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2 );

    	window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });

    it("checks the notification for 10 callbacks for an event", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var count = 0;
    	var closeTest = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback3);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback4);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback5);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback6);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback7);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback8);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback9);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback);
            expect(count).toBeGreaterThanEqualTo(10);
			done();
    	};
    	var lostCallback1 = function() { count++; };
    	var lostCallback2 = function() { count++; };
    	var lostCallback3 = function() { count++; };
    	var lostCallback4 = function() { count++; };
    	var lostCallback5 = function() { count++; };
    	var lostCallback6 = function() { count++; };
    	var lostCallback7 = function() { count++; };
    	var lostCallback8 = function() { count++; };
    	var lostCallback9 = function() { count++; };
    	var lostCallback = function() {
    		count++;
    		closeTest();
    	};
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback3);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback4);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback5);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback6);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback7);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback8);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback9);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback);

    	window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });


	it("checks the removal of a first received callback on the second callback", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var count = 0;
    	var closeTest = function() {
            // Invalid removal is not going it affect, remove it in worst case too.
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);

            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback3);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback4);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback);
            expect(count).toBeGreaterThanEqualTo(5);
            done();
    	};
    	var lostCallback1 = function() { count++; };
    	var lostCallback2 = function() { 
    		count++;
    		Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);
    	};
    	var lostCallback3 = function() { count++; };
    	var lostCallback4 = function() { count++; };

    	var lostCallback = function() {
    		count++;
    		closeTest();
    	};
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback3);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback4);
		Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback);

    	window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);		
	});
	
    it("checks the registration of invalid event not to fire a callback", function (done){
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var callback1 = function() {
            expect("callback1").notToCall("as it is registered with invalid event");
            done();
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST_INVALID, callback1);
        Notify.addEventListener(null, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST_INVALID);
        setTimeout(function() {
            expect(1).toBe(1);
            done();
        }, 2000);
    });

    it("checks the posting an invalid event not to call the callback function", function (done){
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var callback1 = function() {
            expect("callback1").notToCall("as invalid event has been posted");
            done();
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST_INVALID);
        setTimeout(function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            expect(1).toBe(1);
            done();
        }, 2000);
    });


    it("checks the invalid un-registration of an event to fire e callback succcessfully", function (done){
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var callback1 = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            expect(1).toBe(1);
            done();
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST_INVALID, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });

    it("checks the removal of a fifth received callback on the second callback", function(done) {
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var closeTest = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback3);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback4);
        };
        var lostCallback1 = function() {  };
        var lostCallback2 = function() { 
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback5);
        };
        var lostCallback3 = function() {  };
        var lostCallback4 = function() {  };
        var lostCallback5 = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback5);
            expect("lostCallback5").notToCall("as it has been removed in the lostCallback2");
            closeTest();
            done();
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback1);
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback2);
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback3);
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback4);
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, lostCallback5);

        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
        setTimeout(function() {
            closeTest();
            expect(1).toBe(1);
            done();
        }, 2000);
    });


    it("checks the duplicate un-registration of an event ", function (done){
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var callback2 = function() { 
            expect("callback2").notToCall("as it is not added but only removed");
            done();
        };
        var callback1 = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback2);
            window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
            setTimeout(function() {
                expect(1).toBe(1);
                done();
            }, 2000);
        };
      
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });


    it("checks the duplicate registration of an event ", function (done){
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var counter = 0;
        var callback1 = function() {
            counter++;
        };
        
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);

        setTimeout(function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            expect(counter).toBe(1);
            done();
        }, 2000);
    });

    it("checks for registration of the same event during the same callback itself by keeping the self", function(done) {
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var callback2 = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback2);
            expect(1).toBe(1);
            done();
        };
        var callback1 = function() {
            Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback2);
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });

    it("checks for registration of the same event during the same callback itself by removing the self", function(done) {
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        var callback2 = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback2);
            expect(1).toBe(1);
            done();
        };
        var callback1 = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback2);
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });

    it("checks for the registration of the invalid callback type ", function(done) {
        var EventTypes = window.cisco.notification.EventTypes;
        var Notify = window.cisco.notification.NotificationService;
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, "string");
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, 1);
        
        Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, 1);    

        var callback1 = function() {
            Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
            expect(1).toBe(1);
            done();
        };
        Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST, callback1);
        window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_SIGNAL_LOST);
    });

    it("checks the notification for EVENT_SCHEDULE_UPDATE event as function based callback", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var updatecallback = function() {
			Notify.removeEventListener(EventTypes.EVENT_SCHEDULE_UPDATE, updatecallback);
            expect(1).toBe(1);
    		done();
    	};
    	Notify.addEventListener(EventTypes.EVENT_SCHEDULE_UPDATE, updatecallback);		
    	window.cisco.unittest.postEvent(EventTypes.EVENT_SCHEDULE_UPDATE);	
    });	

    it("checks the notification for EVENT_PRESENTATION_STATUS_NEW_PROGRAM event as function based callback", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var updatecallback = function() {
			Notify.removeEventListener(EventTypes.EVENT_PRESENTATION_STATUS_NEW_PROGRAM, updatecallback);
            expect(1).toBe(1);
    		done();
    	};
    	Notify.addEventListener(EventTypes.EVENT_PRESENTATION_STATUS_NEW_PROGRAM, updatecallback);		
    	window.cisco.unittest.postEvent(EventTypes.EVENT_PRESENTATION_STATUS_NEW_PROGRAM);	
    });	
	
    it("checks the notification for EVENT_NETWORK_STATUS event as function based callback", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var updatecallback = function() {
			Notify.removeEventListener(EventTypes.EVENT_NETWORK_STATUS, updatecallback);
            expect(1).toBe(1);
    		done();
    	};
    	Notify.addEventListener(EventTypes.EVENT_NETWORK_STATUS, updatecallback);		
    	window.cisco.unittest.postEvent(EventTypes.EVENT_NETWORK_STATUS);	
    });
	
    it("checks the notification for EVENT_BOOKING_REMINDER event as function based callback", function(done) {
    	var EventTypes = window.cisco.notification.EventTypes;
    	var Notify = window.cisco.notification.NotificationService;
    	var updatecallback = function() {
			Notify.removeEventListener(EventTypes.EVENT_BOOKING_REMINDER, updatecallback);
            expect(1).toBe(1);
    		done();
    	};
    	Notify.addEventListener(EventTypes.EVENT_BOOKING_REMINDER, updatecallback);		
    	window.cisco.unittest.postEvent(EventTypes.EVENT_BOOKING_REMINDER);	
    });
	
});
