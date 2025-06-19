describe("JSPA ACTIVE_SYSTEM_CONTEXT status", function() {
	/********************** Test Cases to validate ActiveSystemContext getter property type check ***********************/
	it("validates ActiveSystemContext getter properties type", function(done) {
        window.cisco.device.get("ActiveSystemContext", function(obj) {
            //Success Callback
            expect(obj.userProfileID).toBeDefined();
			expect(obj.userProfileID).toBeString();
			console.log("userProfileID:" + obj.userProfileID);

            expect(obj.serviceId).toBeDefined();
			expect(obj.serviceId).toBeString();
			console.log("serviceId:" + obj.serviceId);

            expect(obj.contentId).toBeDefined();
			expect(obj.contentId).toBeString();
			console.log("contentId:" + obj.contentId);

            expect(obj.contentInstanceId).toBeDefined();
			expect(obj.contentInstanceId).toBeString();
			console.log("contentInstanceId:" + obj.contentInstanceId);

            done();
        },
        function(err) {
            //Error Callback
			expect("errorCallback").notToCall("error code " + err.code);
            done();
        }, []);
    });

	/********************** Test Cases to validate ActiveSystemContext - userProfileID get property only in object ***********************/
	it("validates in case of get of userProfileID, expect other Attributes will not be available", function(done) {
		var propertyName;
		var count = 0;

        window.cisco.device.get("ActiveSystemContext", function(obj) {
            //Success Callback
			for (var name in obj) {
				propertyName = name;
				count++;
			}
			expect(propertyName).toEqual("userProfileID");
			expect(count).toEqual(1);
            done();
        },
        function(err) {
            //Error Callback
			expect("errorCallback").notToCall("error code " + err.code);
            done();
        }, ["userProfileID"]);
    });

	/********************** Test Cases to validate ActiveSystemContext - xxx get property for error callback checking ***********************/
	it("validates in case of invalid property, expect error callback", function(done) {
        window.cisco.device.get("ActiveSystemContext", function(obj) {
            //Success Callback
			expect("SuccessCallback").notToCall("");
            done();
        },
        function(err) {
            //Error Callback
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }, ["xxx"]);
    });

	/********************** Test Cases to validate ActiveSystemContext - userProfileID and xxx get property for error callback checking ***********************/
	it("validates in case of valid and invalid property, expect error callback", function(done) {
        window.cisco.device.get("ActiveSystemContext", function(obj) {
            //Success Callback
			expect("SuccessCallback").notToCall("");
            done();
        },
        function(err) {
            //Error Callback
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }, ["userProfileID", "xxx"]);
    });

	/********************** Test Cases to set the ActiveSystemContext - userProfileID property for error callback checking ***********************/
	it("validates in case of set property, expect error callback with READ_ONLY", function(done) {
        var jsonObj = {"userProfileID":"58"};

        window.cisco.device.set("ActiveSystemContext", jsonObj, function(obj) {
            //Success Callback
			expect("SuccessCallback").notToCall("");
            done();
        },
        function(err) {
            //Error Callback
            expect(err.code).toEqual(err.READ_ONLY);
            done();
        });
    });

	/********************** Test Cases to set the ActiveSystemContext - xxx property for error callback checking ***********************/
	it("validates in case of set property, expect error callback with INVALID_VALUE", function(done) {
        var jsonObj = {"xxx":"58"};

        window.cisco.device.set("ActiveSystemContext", jsonObj, function(obj) {
            //Success Callback
			expect("SuccessCallback").notToCall("");
            done();
        },
        function(err) {
            //Error Callback
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        });
    });
});
