
describe("Service Recommedation APIs: ", function() {
 
    var TARGET = "http://127.0.0.1:8081/"   
    var PANEL_ID = 123
    var REGION_ID = 25264
	
    beforeEach(function() {
    
    });
    
    afterEach(function(done) {
        done();
    });

    it("checks for JSON Response for Valid Panel Id ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.services).toBeDefined();
		    expect(myObject.services.length).toBeGreaterThan(0);
			expect(myObject.services.length).toBeLessThan(21);
		    done();
		};
		httpGETRequest(TARGET + "cmdc/recommend/"+PANEL_ID+"/service/preference/recommend?region="+REGION_ID+"&count=20", onSuccessCallback, onSuccessCallback);
    });

    it("checks for JSON Response with default count ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.services).toBeDefined();
		    expect(myObject.services.length).toBeGreaterThan(0);
			expect(myObject.services.length).toBeLessThan(11);
		    done();
		};
		httpGETRequest(TARGET + "cmdc/recommend/+"+PANEL_ID+"/service/preference/recommend?region="+REGION_ID, onSuccessCallback, onSuccessCallback);
    });
    
    it("checks for JSON Response for Without Panel Id ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.header.total).toEqual(0);
			expect(myObject.error.code).toMatch('EBadRequest');
		    done();
		};
		httpGETRequest(TARGET + "cmdc/recommend//service/preference/recommend?region="+REGION_ID+"&count=10", onSuccessCallback, onSuccessCallback);
    });
 
    it("checks for JSON Response for INVALID Path Params", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.header.total).toEqual(0);
			expect(myObject.error.code).toMatch('EBadRequest');
		    done();
		};
		httpGETRequest(TARGET + "cmdc/recommend/+"+PANEL_ID+"/service/pref/recommend?region="+REGION_ID+"&count=10", onSuccessCallback, onSuccessCallback);
    });
 
     it("checks for JSON Response for INVALID Query Params", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.header.total).toEqual(0);
			expect(myObject.error.code).toMatch('EBadRequest');
		    done();
		};
		httpGETRequest(TARGET + "cmdc/recommend/+"+PANEL_ID+"/service/preference/recommend?region="+REGION_ID+"&total=10", onSuccessCallback, onSuccessCallback);
    });
    
    it("checks for JSON Response for without Region Id ", function(done) {
		var onSuccessCallback = function(response) {
			var myObject  = JSON.parse(response.responseText);
			expect(myObject.header.total).toEqual(0);
			expect(myObject.error.code).toMatch('EMissingParameter');
		    done();
		};
		httpGETRequest(TARGET + "cmdc/recommend/+"+PANEL_ID+"/service/preference/recommend?count=10", onSuccessCallback, onSuccessCallback);
    });
    
 });
