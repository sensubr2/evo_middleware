
describe("UPM Device Preference API's: ", function() {
 
    var TARGET = "http://127.0.0.1:8081/"   
    var HOUSEHOLD_ID = 456
    var DEVICE_ID = 123
	var AUDIO_LANGUAGE_DEFAULT_ENG = "eng"
	var AUDIO_LANGUAGE_SWE = "swe"
	
    beforeEach(function() {
    
    });
    
    afterEach(function(done) {
        done();
    });

    it("checks JSON Response for getting current audio language preference", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.audioLanguage).toBeDefined();
		    expect(myObject.audioLanguage.length).toBeGreaterThan(0);
			expect(myObject.audioLanguage.length).toEqual(3);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/devices/"+DEVICE_ID+"/preferences/audioLanguage", onSuccessCallback, onSuccessCallback);
    });
	
	it("checks for JSON Response on setting different audio language preference", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};
		
		// JSON payload to be passed - {"audioLanguage":"swe"}
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/devices/"+DEVICE_ID+"/preferences/audioLanguage","{\"audioLanguage\":\"" +AUDIO_LANGUAGE_SWE+ "\"}", onSuccessCallback, onSuccessCallback);
    });
	
	it("checks JSON Response for getting changed audio language preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.audioLanguage).toBeDefined();
		    expect(myObject.audioLanguage.length).toBeGreaterThan(0);
			expect(myObject.audioLanguage).toMatch(AUDIO_LANGUAGE_SWE);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/devices/"+DEVICE_ID+"/preferences/audioLanguage", onSuccessCallback, onSuccessCallback);
    });
	
	it("checks for JSON Response on setting default audio language[ENG] preference", function(done) {
		var onSuccessCallback = function(response) {
			expect(response.responseText).toMatch('Success');
			done();
		};
		
		// JSON payload to be passed - {"audioLanguage":"eng"}
		httpPOSTRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/devices/"+DEVICE_ID+"/preferences/audioLanguage","{\"audioLanguage\":\"" +AUDIO_LANGUAGE_DEFAULT_ENG+ "\"}", onSuccessCallback, onSuccessCallback);
    });

	it("checks JSON Response for geting default audio language preference ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.audioLanguage).toBeDefined();
		    expect(myObject.audioLanguage.length).toBeGreaterThan(0);
			expect(myObject.audioLanguage).toMatch(AUDIO_LANGUAGE_DEFAULT_ENG);
		    done();
		};
		httpGETRequest(TARGET + "upm/households/"+HOUSEHOLD_ID+"/devices/"+DEVICE_ID+"/preferences/audioLanguage", onSuccessCallback, onSuccessCallback);
    });

 });
	
