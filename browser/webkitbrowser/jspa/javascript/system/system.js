(function(){

// CODE INJECTION START DO NOT REMOVE
// include "system.js"
// END CODE INJECTION
    var STBSystem = function() { };

    STBSystem.prototype.get = function(propertyId, successCallback, errorCallback, getOptions) {
        if (typeof propertyId === "string" && typeof successCallback === "function") {

            if ((typeof getOptions == 'undefined') ||
                ((typeof getOptions != 'undefined') && (getOptions.constructor !== Array))) {
                console.log("option parameter incorrect/not specified will give value for all the properties");
                getOptions = [];
            }

            setTimeout(function(){
                if (validateProperties(propertyId, errorCallback, getOptions)) {
                    var obj = window.__cisco_Device__.getSystemInfo(propertyId, getOptions);
                    callbackHandling(propertyId, obj, successCallback, errorCallback);
                }}, 0);
        } else {
            console.log("argument missing/improper");
        }
    };

    STBSystem.prototype.set = function(propertyId, value, successCallback, errorCallback) {
        if (typeof propertyId === "string" && typeof value != 'undefined' && value.constructor === Object) {

            setTimeout(function(){
                if (validateProperties(propertyId, errorCallback, value)) {
                    var obj = window.__cisco_Device__.setSystemInfo(propertyId, value);
                    callbackHandling(propertyId, obj, successCallback, errorCallback);
                }}, 0);
        } else {
            console.log("argument missing/improper");
        }
    };

    function callbackHandling(propertyId, obj, successCallback, errorCallback) {
        if ((obj.hasOwnProperty("data") == false) && (obj.error.code == 0) && (typeof successCallback === "function")) {
            successCallback();
        } else if ((obj.hasOwnProperty("data") == true) && (obj.error.code == 0)) {
            addConstPropertiesToObj(propertyId, obj.data);
            successCallback(obj.data);
        } else if (typeof errorCallback === "function") {
            addConstPropertiesToObj("Error", obj.error);
            errorCallback(obj.error);
        }
    }

    function addConstPropertiesToObj(propertyId, obj) {
        if (propertyId === "Error") {
            Object.defineProperties(obj, {
                    "INFORMATION_UNAVAILABLE":{value : 1, writable : false},
                    "INVALID_VALUE":{value : 2, writable : false},
                    "READ_ONLY":{value : 3, writable : false},
                    "TIMEOUT":{value : 4, writable : false}});

        } else if (propertyId === "VideoControl") {
            // Video Resolution
            Object.defineProperties(obj, {
                    "RES_1080p":{value : 1, writable : false},
                    "RES_1080i":{value : 2, writable : false},
                    "RES_720p":{value : 3, writable : false},
                    "RES_576p":{value : 4, writable : false},
                    "RES_AUTO":{value : 5, writable : false},
                    "RES_TV_PREFERRED":{value : 6, writable : false}});

            // Video Primary output
            Object.defineProperties(obj, {
                    "OUTPUT_HDMI":{value : 1, writable : false},
                    "OUTPUT_COMPOSITE":{value : 2, writable : false},
                    "OUTPUT_AUTOMATIC":{value : 3, writable : false}});

            // Aspect Ratio
            Object.defineProperties(obj, {
                    "ASPECT_RATIO_16_9":{value : 1, writable : false},
                    "ASPECT_RATIO_4_3":{value : 2, writable : false}});

            // video format
            Object.defineProperties(obj, {
                    "TV_FORMAT_PAN_SCAN":{value : 1, writable : false},
                    "TV_FORMAT_LETTER_BOX":{value : 2, writable : false},
                    "TV_FORMAT_PILLER_BOX":{value : 3, writable : false},
                    "TV_FORMAT_ZOOM":{value : 4, writable : false},
                    "TV_FORMAT_FULL_SCREEN":{value : 5, writable : false}});

        } else if (propertyId === "HDMIInfo") {
            // preferred resolution
            Object.defineProperties(obj, {
                    "RESOLUTION_1080p":{value : 1, writable : false},
                    "RESOLUTION_1080i":{value : 2, writable : false},
                    "RESOLUTION_720p":{value : 3, writable : false},
                    "RESOLUTION_576p":{value : 4, writable : false}});
        } else if (propertyId == "IPInfo") {
            // ip connection status
            Object.defineProperties(obj, {
                    "IP_INFO_UNKNOWN":{value : 1, writable : false},
                    "IP_INFO_ACQUIRING":{value : 2, writable : false},
                    "IP_INFO_SUCCESS":{value : 3, writable : false},
                    "IP_INFO_FAILED":{value : 4, writable : false},
                    "IP_INFO_ERROR":{value : 5, writable : false}});
        } else {
            console.log("Invalid defineProperty");
        }
    }

    function validateProperties(propertyId, errorCallback, options) {
        var userProperties = (options.constructor === Array) ? options : Object.keys(options);
        var isSetMethod = (options.constructor === Array) ? false : true;
        var vaild = true;
        var errorObj = {};

        addConstPropertiesToObj("Error", errorObj);

        if (userProperties.length > 0) {
            var obj = {}, descriptor, i;

            addSubPropertiesToObj(propertyId, obj);

            for (i in userProperties) {
                if (obj.hasOwnProperty(userProperties[i]) == false) {
                    errorObj.code = errorObj.INVALID_VALUE;
                    vaild = false;
                } else if (isSetMethod) {
                    descriptor = Object.getOwnPropertyDescriptor(obj, userProperties[i]);
                    if ((typeof descriptor != 'undefined') && (false == descriptor.writable)) {
                        errorObj.code = errorObj.READ_ONLY;
                        vaild = false;
                    }
                }

                if (false == vaild) {
                    break;
                }
            }
        } else if (isSetMethod) {
            errorObj.code = errorObj.INVALID_VALUE;
            vaild = false;
        }

        if ((typeof errorCallback === "function") && (false == vaild)) {
            errorCallback(errorObj);
        }

        return vaild;
    }

    function addSubPropertiesToObj(propertyId, obj) {
        if (propertyId === "VideoControl") {
            Object.defineProperties(obj, {
                    "videoResolution":{writable : true},
                    "videoOutputPrimary":{writable : true},
                    "videoAspectRatio":{writable : true},
                    "videoFormat":{writable : true}});

        } else if (propertyId === "HDMIInfo") {
            Object.defineProperties(obj, {
                    "manufacturerName":{writable : false},
                    "serialNo":{writable : false},
                    "preferredHDResolution":{writable : true},
                    "hdmiConnectionState":{writable : false},
                    "hdcpState":{writable : false}});
        } else if (propertyId === "STBInfo") {
            Object.defineProperties(obj, {
                    "manufacturerName":{writable : false},
                    "modelName":{writable : false},
                    "hardwareVersion":{writable : false},
                    "serialNo":{writable : false},
                    "chipsetId":{writable : false},
                    "softwareVersion":{writable : false},
                    "lastSWUpdateDate":{writable : false},
                    "country":{writable : false},
                    "region":{writable : false},
                    "stbId":{writable : false}});
        } else if (propertyId === "ActiveSystemContext") {
            Object.defineProperties(obj, {
                    "userProfileID":{writable : false},
                    "serviceId":{writable : false},
                    "contentId":{writable : false},
                    "contentInstanceId":{writable : false}});
        } else if (propertyId === "CardInfo") {
            Object.defineProperties(obj, {
                    "cardID":{writable : false},
            "cardCheckDigit":{writable : false},
            "subscriberID":{writable:false}});
        } else if (propertyId === "UpnpInfo") {
            Object.defineProperties(obj, {
            "friendlyName":{writable:false}});
       	} else if (propertyID=== "IPInfo") {
            Object.defineProperties(obj, {
            "friendlyName":{writable:false}});				
        } else {
            console.log("Invalid defineProperty");
        }
    }

    // Create the "cisco" namespace in the global scope it it does not exist.
    window.cisco = window.cisco || {};
    // EPG should use "window.cisco.device" to call methods on the "STBSystem"
    window.cisco.device = new STBSystem();

}());

