/*global cisco*/
(function () {
    'use strict';
    var TARGET = "http://127.0.0.1:8081/jspa/query/vgc/";

    function initiateXHR(method, pathAndQuery, success, failure) {
        var url = TARGET + pathAndQuery,
            xhr = new XMLHttpRequest();
            
        if (method == "GET") {
            xhr.responseType="json";
        }
        xhr.open(method, url, true);
        xhr.onreadystatechange = function () {
            if (xhr.readyState === 4) {
                if (xhr.status === 200) {
                    success(xhr.response);
                } else {
                    failure(xhr.response);
                }
            }
        };
        xhr.send();
    }

    window.VGCError = {
        'INVALID_PASSWORD': 0
    };

    function sendReply(valid, success, failure) {
        var error = {
            code: window.VGCError.INVALID_PASSWORD
        };
        if (typeof success === 'object') {
            if (valid) {
                (success && success.onSuccess && success.onSuccess());
            } else {
                if (success && success.onError) {
                    success.onError(error);
                } else {
                    (failure && failure.onError && failure.onError(error));
                }
            }
        } else {
            if (valid) {
                success();
            } else {
                failure();
            }
        }
    }

    function vgc_verifyPIN(pinValue, success, failure) {
        initiateXHR("POST", "verifyPin?pinvalue=" + pinValue,
            function () {
                sendReply(true, success, failure);
            },
            function () {
                sendReply(false, success, failure);
            });
    }

	function vgc_changePIN(pinValue, success, failure) {
	initiateXHR("POST", "changePin?pinvalue=" + pinValue,
		function () {
			sendReply(true, success, failure);
		},
		function () {
			sendReply(false, success, failure);
		});
    }
    window.cisco = window.cisco || {};
    window.cisco.system = window.cisco.system || {};
    window.cisco.system.ca = window.cisco.system.ca || {};
    window.cisco.system.ca.vgc = window.cisco.system.ca.vgc || {};

    window.cisco.system.ca.vgc = {
        verifyPIN: vgc_verifyPIN,
	changePIN: vgc_changePIN
    };
    Object.freeze(window.cisco.system.ca.vgc);
}());
