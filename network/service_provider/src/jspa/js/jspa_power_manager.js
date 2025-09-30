/*global cisco*/
(function () {
    'use strict';
    var TARGET = "http://127.0.0.1:8081/jspa/query/powerManager";
	var respTextInvalid = JSON.parse("{ \"Error\": { \"code\": 2 } }");

    function initiateXHR(method, pathAndQuery, success, failure) {
        var url = TARGET;
        var xhr = new XMLHttpRequest();
        if (method == "GET") {
        xhr.responseType="json";
        } 
        
        if(pathAndQuery) {
            url = TARGET + pathAndQuery;
        }
		xhr.open(method, url, true);
		xhr.onreadystatechange = function () {
            if (xhr.readyState === 4) {
                if (xhr.status === 200) {
                    success && success(xhr.response);
                } else {
                    failure && failure(xhr.response);
                }
            }
        };
        xhr.send();
    }

    function pm_goToStandby(standbyMode, success, failure) {
		if(!success) {
		    failure && failure(respTextInvalid);
		} else {
		    switch (standbyMode) {
		        case 0:
		        case 1:
		        case 2: 
		            initiateXHR("POST", "/goToStandby?mode=" + standbyMode, success, failure);
		            break;
		        default:
		            failure && failure(respTextInvalid);
		    }
		}
    }

	function pm_wakeUp(success, failure) {
		initiateXHR("POST", "/wakeUp?", success, failure);
    }

	function pm_reboot(success, failure) {
		initiateXHR("POST", "/reboot?", success, failure);
    }
	
	function pm_getPowerMode(propertyId, success, failure) {
	    if(propertyId && success) {
	        if(propertyId === "PowerManager") {
		        initiateXHR("GET", "/powerMode?", success, failure);
		    } else {
		        failure && failure(respTextInvalid);
		    }
		} else {
		    failure && failure(respTextInvalid);
		}
    }
	
    window.cisco = window.cisco || {};
    window.cisco.system = window.cisco.system || {};
    window.cisco.system.PowerManager = window.cisco.system.PowerManager || {};

    window.cisco.system.PowerManager = {
        goToStandby : pm_goToStandby,
		wakeUp : pm_wakeUp,
		reboot : pm_reboot,
		get : pm_getPowerMode
    };
    
    Object.freeze(window.cisco.system.PowerManager);
}());
