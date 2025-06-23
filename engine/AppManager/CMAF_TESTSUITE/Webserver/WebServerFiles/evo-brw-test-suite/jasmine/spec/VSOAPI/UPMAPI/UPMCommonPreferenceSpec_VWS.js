
describe("UPM Common Preference API's: ", function() {
 
    var TARGET = "http://127.0.0.1:8081/"   
    var HOUSEHOLD_ID = 456
    var DEVICE_ID = 123
    var EMPTY_ID = ""
	
    beforeEach(function() {
    
    });
    
    afterEach(function(done) {
        done();
    });
	
    it("checks for JSON Response when Household ID is not passed", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.code).toMatch('UPM.400.001');
			expect(myObject.message).toMatch('Mandatory Parameter Missing! or Invalid URL');
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+EMPTY_ID+"/preferences/uiLanguage", onSuccessCallback, onSuccessCallback);
    });
	
	it("checks for JSON Response when Device ID is not passed", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.code).toMatch('UPM.400.001');
			expect(myObject.message).toMatch('Invalid Input!');
			done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/devices/"+EMPTY_ID+"/preferences/audioLanguage", onSuccessCallback, onSuccessCallback);
    });

	it("checks for JSON Response when User Profile ID is not passed", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.code).toMatch('UPM.400.001');
			expect(myObject.message).toMatch('Mandatory Parameter Missing!');
			done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/userProfiles/"+EMPTY_ID+"/favoriteChannels", onSuccessCallback, onSuccessCallback);
    });
 });

