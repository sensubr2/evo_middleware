describe("UPM User Profiles Preference API's: ", function() {
 
    var TARGET = "http://127.0.0.1:8081/" 
    var HOUSEHOLD_ID = 123
    var USER_PROFILE_ID = 0

	
    beforeEach(function() {
    
    });
    
    afterEach(function(done) {
        done();
    });

// Favorite Channels API Test Cases 
	it("checks JSON Response for getting Favorite Channels List [Even Empty is treated as Success] ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject).toBeDefined();
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/userProfiles/"+USER_PROFILE_ID+"/favoriteChannels", onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for posting only 1 Favorite Channel ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
		    done();
		};

		// JSON payload to be passed - [ {"sequenceNumber": 0,"logicalChannelNumber": 1} ].....there can be more than 1
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/userProfiles/"+USER_PROFILE_ID+"/favoriteChannels",
			"[ {\"sequenceNumber\": 0,\"logicalChannelNumber\": 1} ]",onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for getting only 1 Favorite Channel as per posted", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.length).toEqual(1);
			expect(myObject[0].sequenceNumber).toEqual(0);
			expect(myObject[0].logicalChannelNumber).toEqual(1);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/userProfiles/"+USER_PROFILE_ID+"/favoriteChannels", onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for posting only multiple Favorite Channels List ", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
		    done();
		};

		// JSON payload to be passed - [ {"sequenceNumber": 0,"logicalChannelNumber": 1} ].....there can be more than 1
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/userProfiles/"+USER_PROFILE_ID+"/favoriteChannels",
			"[ {\"sequenceNumber\": 0,\"logicalChannelNumber\": 1}, {\"sequenceNumber\": 1,\"logicalChannelNumber\": 3}, {\"sequenceNumber\": 2,\"logicalChannelNumber\": 4} ]",
				onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for getting multiple Favorite Channels List as per posted", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.length).toEqual(3);
			expect(myObject[0].sequenceNumber).toEqual(0);
			expect(myObject[0].logicalChannelNumber).toEqual(1);
			expect(myObject[2].sequenceNumber).toEqual(2);
			expect(myObject[2].logicalChannelNumber).toEqual(4);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/userProfiles/"+USER_PROFILE_ID+"/favoriteChannels", onSuccessCallback, onSuccessCallback);
    });

 });

