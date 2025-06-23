/* Global constants */

/* Preferred resolution values */
var RESOLUTION_1080p = 1;
var RESOLUTION_1080i = 2;
var RESOLUTION_720p  = 3;
var RESOLUTION_576p  = 4;
var RESOLUTION_INVALID = 9;
var RESOLUTION_MIN = RESOLUTION_1080p - 1;
var RESOLUTION_MAX = RESOLUTION_576p + 1;

/* HDMI connection state boundary values */
var HDMI_CONNECTION_STATE_MIN = 0;
var HDMI_CONNECTION_STATE_MAX = 4;

/* HDCP connect state boundary values */
var HDCP_CONNECTION_STATE_MIN = 0;
var HDCP_CONNECTION_STATE_MAX = 5;

describe("JSPA HDMI status", function() {
    beforeEach(function(done) {
        // Jasime 2.0 specific: done parameter and this timeout is mandatory for async testcase
        setTimeout(function() {
            done();
        }, 1);
    });
    afterEach(function() {
    });

	/********************* Test case to validate object constants with value defined in Global **********************/
	
	it("validates HDMI getter object constants with value defined in Global", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
				expect(obj.RESOLUTION_1080p).toEqual(RESOLUTION_1080p);
                expect(obj.RESOLUTION_1080i).toEqual(RESOLUTION_1080i);
                expect(obj.RESOLUTION_720p).toEqual(RESOLUTION_720p);
				expect(obj.RESOLUTION_576p).toEqual(RESOLUTION_576p);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["preferredHDResolution"]);
    });
	
	/********************** Test Cases to validate HDMI getter property boundary values and type check ***********************/
    
	it("validates preferredHDResolution getter property", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(obj.preferredHDResolution).toBeGreaterThan(RESOLUTION_MIN);
                expect(obj.preferredHDResolution).toBeLessThan(RESOLUTION_MAX);
				expect(typeof(obj.preferredHDResolution)).toEqual("number");
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["preferredHDResolution"]);
    });

    it("validates hdmiConnectionState getter property", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(obj.hdmiConnectionState).toBeGreaterThan(HDMI_CONNECTION_STATE_MIN);
                expect(obj.hdmiConnectionState).toBeLessThan(HDMI_CONNECTION_STATE_MAX);
				expect(typeof(obj.hdmiConnectionState)).toEqual("number");
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["hdmiConnectionState"]);
    });

    it("validates hdcpState getter property", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(obj.hdcpState).toBeGreaterThan(HDCP_CONNECTION_STATE_MIN);
                expect(obj.hdcpState).toBeLessThan(HDCP_CONNECTION_STATE_MAX);
				expect(typeof(obj.hdcpState)).toEqual("number");
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["hdcpState"]);
    });

	it("validates manufacturerName getter property to be string", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
				expect(typeof(obj.manufacturerName)).toEqual("string");
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["manufacturerName"]);
    });

    it("validates serialNo getter property to be string", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(typeof(obj.serialNo)).toEqual("string");
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["serialNo"]);
    });

   /********************** Test Cases to validate HDMI setter properties with Object constants and Global constants ***********************/	

    it("validates preferredHDResolution setter for RESOLUTION_1080i", function(done) {
        var videoResolution = RESOLUTION_1080i;
        var jsonObj = {"preferredHDResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(false).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(obj.preferredHDResolution).toEqual(obj.RESOLUTION_1080i);
				expect(obj.preferredHDResolution).toEqual(RESOLUTION_1080i);
				expect(typeof (obj.preferredHDResolution)).toEqual('number');
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["preferredHDResolution"]);
        }

        window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });

	it("validates preferredHDResolution setter for RESOLUTION_720p", function(done) {
        var videoResolution = RESOLUTION_720p;
        var jsonObj = {"preferredHDResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(false).toEqual(true);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(obj.preferredHDResolution).toEqual(obj.RESOLUTION_720p);
				expect(obj.preferredHDResolution).toEqual(RESOLUTION_720p);
				expect(typeof (obj.preferredHDResolution)).toEqual('number');
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["preferredHDResolution"]);
        }

        window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });

	it("validates preferredHDResolution setter for RESOLUTION_576p", function(done) {
        var videoResolution = RESOLUTION_576p;
        var jsonObj = {"preferredHDResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(false).toEqual(true);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(obj.preferredHDResolution).toEqual(obj.RESOLUTION_576p);
				expect(obj.preferredHDResolution).toEqual(RESOLUTION_576p);
				expect(typeof (obj.preferredHDResolution)).toEqual('number');
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["preferredHDResolution"]);
        }

        window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });

	/********************** Test Cases to validate HDMI- preferredHDResolution set/get property with other attributes ***********************/	
	
	it("validates in case of set/get of preferredHDResolution-RESOLUTION_720p, expect other Attributes to be undefined", function(done) {
        var videoResolution = RESOLUTION_720p;
        var jsonObj = {"preferredHDResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(false).toEqual(true);
            done();
        }

        function setterSuccessCB() {
		var propertyName;
		var count = 0;
            window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
				for (var name in obj) {
					propertyName = name;
					count++;
				}
				expect(propertyName).toEqual("preferredHDResolution");
				expect(count).toEqual(1);
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["preferredHDResolution"]);
        }

        window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });
	
	/********************** Test Cases to validate HDMI- set preferredHDResolution for invalid value ***********************/
    
	it("validates preferredHDResolution set property for out of range [1-4] values", function(done) {
        var resolution = RESOLUTION_INVALID;
        var jsonObj = {"preferredHDResolution":resolution};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }

        function setterSuccessCB() {
            expect(false).toEqual(true);
            done();
        }
		
		window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });
	
	/********************** Test Cases to validate HDMI get property with multiple/empty options ***********************/
	
	it("validates HDMI getter property with empty options", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
                expect(obj.hdmiConnectionState).toBeDefined;
                expect(obj.preferredHDResolution).toBeDefined;
				expect(obj.manufacturerName).toBeDefined;
                expect(obj.serialNo).toBeDefined;
				expect(obj.hdcpState).toBeDefined;
                done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, []);
    });
	
	it("validates HDMI getter property with multiple options [preferredHDResolution, hdmiConnectionState] ", function(done) {
        window.cisco.device.get("HDMIStatus", function(obj) {
                //Success Callback
				expect(obj.hdmiConnectionState).toBeDefined;
                expect(obj.hdmiConnectionState).toBeGreaterThan(HDMI_CONNECTION_STATE_MIN);
				expect(obj.hdmiConnectionState).toBeLessThan(HDMI_CONNECTION_STATE_MAX);
				expect(obj.preferredHDResolution).toBeDefined;
                expect(obj.preferredHDResolution).toBeGreaterThan(RESOLUTION_MIN);
				expect(obj.preferredHDResolution).toBeLessThan(RESOLUTION_MAX);
				done();
            }, 
            function(err) {
                //Error Callback
                expect(false).toEqual(true);
                done();
            }, ["preferredHDResolution", "hdmiConnectionState" ]);
    });
	
	/********************** Test Cases to validate HDMI setter property for READ_ONLY attributes ***********************/
	
	it("validates HDMI setter property with invalid attribute [hdmiConnectionState]", function(done) {
		var hdmiconnection = 2;
        var jsonObj = {"hdmiConnectionState":hdmiconnection};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.READ_ONLY);
            done();
        }

        function setterSuccessCB() {
            expect(false).toEqual(true);
            done();
        }
		
		window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });
	
	it("validates HDMI setter property with invalid attribute [hdcpState]", function(done) {
		var hdcpState = 2;
        var jsonObj = {"hdcpState":hdcpState};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.READ_ONLY);
            done();
        }

        function setterSuccessCB() {
            expect(false).toEqual(true);
            done();
        }
		
		window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });
	
	it("validates HDMI setter property with invalid attribute [manufacturerName]", function(done) {
		var manufacturename = "PACE";
        var jsonObj = {"manufacturerName":manufacturename};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.READ_ONLY);
            done();
        }

        function setterSuccessCB() {
            expect(false).toEqual(true);
            done();
        }
	
		window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });
	
	it("validates HDMI setter property with invalid attribute [serialNo]", function(done) {
		var serialNo = "SC1234";
        var jsonObj = {"serialNo":serialNo};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.READ_ONLY);
            done();
        }

        function setterSuccessCB() {
            expect(false).toEqual(true);
            done();
        }
		
		window.cisco.device.set("HDMIStatus", jsonObj, setterSuccessCB, setterErrorCB);
    });
});
