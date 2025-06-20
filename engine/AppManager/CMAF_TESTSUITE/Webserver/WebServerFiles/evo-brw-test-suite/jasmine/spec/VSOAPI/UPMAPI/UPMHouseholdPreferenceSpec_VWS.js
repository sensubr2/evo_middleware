
describe("UPM House Hold Preference API's: ", function() {
 
    var TARGET = "http://127.0.0.1:8081/"   
    var HOUSEHOLD_ID = 456
	var UI_LANGUAGE_DEFAULT_ENG = "eng"
	var UI_LANGUAGE_SWE = "swe"
	var SYS_DEF_START_CH_2 = 2
	var AUTO_STANDBY_MODE_OFF = "false"
	var AUTO_STANDBY_MODE_ON = "true"
	var PARENTAl_THRESHOLD_VALUE_3 = 3
	var ADULT_PIN_2222 = "2222"
	var PURCHASE_PIN_1111 = "1111"
	
    beforeEach(function() {
    
    });
    
    afterEach(function(done) {
        done();
    });

// UI Language API Test Cases 
	it("checks JSON Response for getting UI language preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.uiLanguage).toBeDefined();
		    expect(myObject.uiLanguage.length).toBeGreaterThan(0);
			expect(myObject.uiLanguage.length).toEqual(3);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/uiLanguage", onSuccessCallback, onSuccessCallback);
    });

	it("checks for JSON Response on setting different UI language preference", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};

		// JSON payload to be passed - {"uiLanguage":"swe"}
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/uiLanguage","{\"uiLanguage\":\"" +UI_LANGUAGE_SWE+ "\"}", onSuccessCallback, onSuccessCallback);
	});

	it("checks JSON Response for getting changed UI language preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.uiLanguage).toBeDefined();
		    expect(myObject.uiLanguage.length).toBeGreaterThan(0);
			expect(myObject.uiLanguage).toMatch(UI_LANGUAGE_SWE);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/uiLanguage", onSuccessCallback, onSuccessCallback);
    });
	
	it("checks for JSON Response on setting default UI language[ENG] preference", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};
		
		// JSON payload to be passed - {"uiLanguage":"eng"}
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/uiLanguage","{\"uiLanguage\":\"" +UI_LANGUAGE_DEFAULT_ENG+ "\"}", onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for getting default UI language[ENG] preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.uiLanguage).toBeDefined();
		    expect(myObject.uiLanguage.length).toBeGreaterThan(0);
			expect(myObject.uiLanguage).toMatch(UI_LANGUAGE_DEFAULT_ENG);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/uiLanguage", onSuccessCallback, onSuccessCallback);
    });

// Blocked Channels API Test Cases 
	it("checks JSON Response for getting Blocked Channels List [Even Empty is treated as Success] ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject).toBeDefined();
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels", onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for posting only 1 Blocked Channel ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
		    done();
		};

		// JSON payload to be passed - [ {"channelId": "500","timeLocked": false} ].....there can be more than 1
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels",
			"[ {\"channelId\": \"500\",\"timeLocked\": false} ]",onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for getting only 1 Blocked Channel as per posted", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.length).toEqual(1);
			expect(myObject[0].channelId).toEqual("500");
			expect(myObject[0].timeLocked).toMatch("false");
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels", onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for posting multiple Blocked Channels List ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
		    done();
		};

		// JSON payload to be passed - [ {"channelId": "500","timeLocked": false} ].....there can be more than 1
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels",
			"[ {\"channelId\": \"500\",\"timeLocked\": false}, {\"channelId\": \"502\",\"timeLocked\": false}, {\"channelId\": \"503\",\"timeLocked\": false} ]",
				onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for getting multiple Blocked Channels List as per posted", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.length).toEqual(3);
			expect(myObject[0].channelId).toEqual("500");
			expect(myObject[0].timeLocked).toMatch("false");
			expect(myObject[2].channelId).toEqual("503");
			expect(myObject[2].timeLocked).toMatch("false");
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels", onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for posting only 1 Blocked Channel with invalid timeLocked value ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.status).toBe(500);
			expect(response.responseText).toMatch('Internal Server Error');
		    done();
		};

		// JSON payload to be passed - [ {"channelId": "500","timeLocked": false} ].....there can be more than 1
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels",
			"[ {\"channelId\": \"500\",\"timeLocked\": dummy} ]",onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for posting empty Blocked Channels List ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
		    done();
		};

		// JSON payload to be passed - [ {"channelId": "500","timeLocked": false} ].....there can be more than 1
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels",
			" { } ",onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for getting Empty Blocked Channels List as per posted", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.length).toEqual(0);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/lockedChannels", onSuccessCallback, onSuccessCallback);
    });

// System Default Start Channel API Test Cases 
	it("checks JSON Response for getting System Default Start Channel preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.systemDefaultStartChannel).toBeDefined();
		    expect(myObject.systemDefaultStartChannel).toBeGreaterThan(-1);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/systemDefaultStartChannel", onSuccessCallback, onSuccessCallback);
    });

	it("checks for JSON Response on setting different System Default Start Channel preference ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};

		// JSON payload to be passed - { "systemDefaultStartChannel": 2 } 
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/systemDefaultStartChannel","{\"systemDefaultStartChannel\": " +SYS_DEF_START_CH_2+ "}", onSuccessCallback, onSuccessCallback);
	});

	it("checks JSON Response for getting changed System Default Start Channel preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.systemDefaultStartChannel).toBeDefined();
		    expect(myObject.systemDefaultStartChannel).toBeGreaterThan(-1);
			expect(myObject.systemDefaultStartChannel).toEqual(SYS_DEF_START_CH_2);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/systemDefaultStartChannel", onSuccessCallback, onSuccessCallback);
    });

// Auto Standby Mode API Test Cases 
	it("checks JSON Response for getting Auto Standby Mode preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.ugwAutomaticStandbyMode).toBeDefined();
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/ugwAutomaticStandbyMode", onSuccessCallback, onSuccessCallback);
    });

	it("checks for JSON Response on posting Auto Standby Mode preference as FALSE ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};

		// JSON payload to be passed - { "ugwAutomaticStandbyMode": FALSE } 
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/ugwAutomaticStandbyMode","{\"ugwAutomaticStandbyMode\": " +AUTO_STANDBY_MODE_OFF+ " }", onSuccessCallback, onSuccessCallback);
	});

	it("checks JSON Response for getting changed Auto Standby Mode preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.ugwAutomaticStandbyMode).toBeDefined();
			expect(myObject.ugwAutomaticStandbyMode).not.toBe(true);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/ugwAutomaticStandbyMode", onSuccessCallback, onSuccessCallback);
    });

	it("checks for JSON Response on posting Auto Standby Mode preference as TRUE ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};

		// JSON payload to be passed - { "ugwAutomaticStandbyMode": TRUE } 
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/ugwAutomaticStandbyMode","{\"ugwAutomaticStandbyMode\": " +AUTO_STANDBY_MODE_ON+ " }", onSuccessCallback, onSuccessCallback);
	});

	it("checks JSON Response for getting changed Auto Standby Mode preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.ugwAutomaticStandbyMode).toBeDefined();
			expect(myObject.ugwAutomaticStandbyMode).toBe(true);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/ugwAutomaticStandbyMode", onSuccessCallback, onSuccessCallback);
    });

// Parental Rating Threshold API Test Cases 
	it("checks JSON Response for getting Parental Rating Threshold preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.parentalRatingThreshold).toBeDefined();
		    expect(myObject.parentalRatingThreshold).toBeGreaterThan(-1);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/parentalRatingThreshold", onSuccessCallback, onSuccessCallback);
    });

// Failure is success for us now as this API has pre-request of Verify Password which will be handled through JSPA 
	it("checks for JSON Response on setting different Parental Rating Threshold preference ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.status).toBe(500);
			expect(response.responseText).toMatch('Internal Server Error');
			done();
		};

		// JSON payload to be passed - { "parentalRatingThreshold": 3 } 
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/parentalRatingThreshold","{\"parentalRatingThreshold\": " +PARENTAl_THRESHOLD_VALUE_3+ " }", onSuccessCallback, onSuccessCallback);
	});

// Adult Pin API Test Cases 
	it("checks JSON Response for getting Adult Pin preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.adultPin).toBeDefined();
		    expect(myObject.adultPin.length).toBeGreaterThan(0);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/adultPin", onSuccessCallback, onSuccessCallback);
    });

	it("checks for JSON Response on setting different Adult Pin preference ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};

		// JSON payload to be passed - { "adultPin": "2222" } 
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/adultPin","{\"adultPin\":\"" +ADULT_PIN_2222+ "\"}", onSuccessCallback, onSuccessCallback);
	});

	it("checks JSON Response for getting changed Adult Pin preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.adultPin).toBeDefined();
		    expect(myObject.adultPin.length).toBeGreaterThan(0);
			expect(myObject.adultPin).toMatch(ADULT_PIN_2222);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/adultPin", onSuccessCallback, onSuccessCallback);
    });

// Puchase Pin API Test Cases 
// Failure is success for us now as this API GET is not supported 
	it("checks JSON Response for getting Puchase Pin preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.code).toMatch('UPM.400.001');
			expect(myObject.message).toMatch('Invalid Input!');
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/purchasePin", onSuccessCallback, onSuccessCallback);
    });

// Failure is success for us now as this API has pre-request of Verify Password which will be handled through JSPA 
	it("checks for JSON Response on setting different Puchase Pin preference ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.status).toBe(500);
			expect(response.responseText).toMatch('Internal Server Error');
			done();
		};

		// JSON payload to be passed - { "puchasePin": "1111" } 
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/preferences/purchasePin","{\"purchasePin\":\"" +PURCHASE_PIN_1111+ "\"}", onSuccessCallback, onSuccessCallback);
	});

 });
