describe("JSPA STB_INFO status", function() {
	/********************** Test Cases to validate HDMI getter property type check ***********************/
	it("validates STBInfo getter properties type", function(done) {
        window.cisco.device.get("STBInfo", function(obj) {
            //Success Callback
            expect(obj.manufacturerName).toBeDefined();
			expect(typeof(obj.manufacturerName)).toEqual("string");

            expect(obj.modelName).toBeDefined();
			expect(typeof(obj.modelName)).toEqual("string");

            expect(obj.hardwareVersion).toBeDefined();
			expect(typeof(obj.hardwareVersion)).toEqual("string");

            expect(obj.serialNo).toBeDefined();
			expect(typeof(obj.serialNo)).toEqual("string");

            expect(obj.chipsetId).toBeDefined();
			expect(typeof(obj.chipsetId)).toEqual("string");

            expect(obj.softwareVersion).toBeDefined();
			expect(typeof(obj.softwareVersion)).toEqual("string");

            expect(obj.lastSWUpdateDate).toBeDefined();
			expect(typeof(obj.lastSWUpdateDate)).toEqual("string");

            expect(obj.country).toBeDefined();
			expect(typeof(obj.country)).toEqual("string");

            expect(obj.region).toBeDefined();
			expect(typeof(obj.region)).toEqual("string");

            expect(obj.stbId).toBeDefined();
			expect(typeof(obj.stbId)).toEqual("string");

            done();
        },
        function(err) {
            //Error Callback
            expect(false).toEqual(true);
            done();
        }, []);
    });

	/********************** Test Cases to validate STB INFO - softwareVersion get property only in object ***********************/
	it("validates in case of get of softwareVersion, expect other Attributes will not be available", function(done) {
		var propertyName;
		var count = 0;

        window.cisco.device.get("STBInfo", function(obj) {
            //Success Callback
			for (var name in obj) {
				propertyName = name;
				count++;
			}
			expect(propertyName).toEqual("softwareVersion");
			expect(count).toEqual(1);
            done();
        },
        function(err) {
            //Error Callback
            expect(false).toEqual(true);
            done();
        }, ["softwareVersion"]);
    });

	/********************** Test Cases to validate STB INFO - xxx get property for error callback checking ***********************/
	it("validates in case of invaild property, expect error callback", function(done) {
        window.cisco.device.get("STBInfo", function(obj) {
            //Success Callback
            expect(false).toEqual(true);
            done();
        },
        function(err) {
            //Error Callback
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }, ["xxx"]);
    });

	/********************** Test Cases to validate STB INFO - softwareVersion and xxx get property for error callback checking ***********************/
	it("validates in case of vailed and invailed property, expect error callback", function(done) {
        window.cisco.device.get("STBInfo", function(obj) {
            //Success Callback
            expect(false).toEqual(true);
            done();
        },
        function(err) {
            //Error Callback
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }, ["softwareVersion", "xxx"]);
    });

	/********************** Test Cases to set the STB INFO - softwareVersion property for error callback checking ***********************/
	it("validates in case of set property, expect error callback with READ_ONLY", function(done) {
        var jsonObj = {"softwareVersion":"58"};

        window.cisco.device.set("STBInfo", jsonObj, function(obj) {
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

	/********************** Test Cases to set the STB INFO - xxx property for error callback checking ***********************/
	it("validates in case of set property, expect error callback with INVALID_VALUE", function(done) {
        var jsonObj = {"xxx":"58"};

        window.cisco.device.set("STBInfo", jsonObj, function(obj) {
            //Success Callback
            expect(false).toEqual(true);
            done();
        },
        function(err) {
            //Error Callback
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        });
    });
});
