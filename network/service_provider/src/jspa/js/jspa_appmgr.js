(function() {
  'use strict';
  var TARGET = "http://127.0.0.1:8081/jspa/query/cmaf/";

  function initiateXHR(method, pathAndQuery, success, failure) {
    var url = TARGET + pathAndQuery,
        xhr = new XMLHttpRequest();
    xhr.open(method, url, true);
    xhr.onreadystatechange = function () {
      if (xhr.readyState === 4) {
        if (xhr.status === 200) {
          if (success) {
            success(JSON.parse(xhr.responseText))
          }
        } else {          
          //currently errorObject not used, so commenting it
          //var errorObject = JSON.parse(xhr.responseText);
          var err = new STBAppManagerError();
          err.code = STBAppManagerError.INTERNAL_ERROR;
          if (failure) {
            failure(err)
          }
        }
      }
    };
    xhr.send();
  }

  var STBAppManager = function() {};
  var STBAppManagerError = function(codes) {
    this.code = codes;
  };
  Object.defineProperty(STBAppManagerError, 'INFORMATION_UNAVAILABLE', { get: function() { return 1; } } );
  Object.defineProperty(STBAppManagerError, 'INVALID_VALUE', { get: function() { return 2; }} );
  Object.defineProperty(STBAppManagerError, 'READ_ONLY', { get: function() { return 3; }} );
  Object.defineProperty(STBAppManagerError, 'TIMEOUT', { get: function() { return 4; }} );
  Object.defineProperty(STBAppManagerError, 'INTERNAL_ERROR', { get: function() { return 5; }} );

  function appCallback(callback, param) {
    if (typeof callback === 'object') {
      if (typeof callback.handleEvent === 'function') {
        callback.handleEvent(param);
      }
    } else if (typeof callback === 'function') {
      callback(param);
    }
  }

  STBAppManager.prototype.install = function(options, successCallback, failureCallback) {
    // validate the passed in options object and return error through status code.
    // Check to see if we need validate input or just pass on to lower layers.
    if (!options || typeof options.appBundleURL !== "string" || 
       typeof options.requestId !== "string") {
      console.log("argument missing/improper");
      throw new TypeError('INVALID PARAMS');
    return;
    }
    if(typeof successCallback !== "undefined" && typeof successCallback !== "function" ){
      console.log("argument successCallback improper");
      throw new TypeError('INVALID PARAMS');
      return;	  
    }
    if(typeof failureCallback !== "undefined" && typeof failureCallback !== "function" ){
      console.log("argument failureCallback improper");
      throw new TypeError('INVALID PARAMS');
      return;	  
    }
    var url = "install?requestId=" + options.requestId + "&appBundleURL=" + options.appBundleURL;
    initiateXHR("POST", url, function(data) {
      appCallback(successCallback, data);
    }, function(err) {
      appCallback(failureCallback, err);
    });
    return;
  };

  STBAppManager.prototype.launch = function(options, successCallback, failureCallback) {
    // validate the passed in options object and return error through status code.
    // Check to see if we need validate input or just pass on to lower layers.
    if (typeof options === "undefined" || typeof options.appHandle !== "string" || typeof options.requestId !== "string") {
      console.log("argument missing/improper");
      throw new TypeError('INVALID PARAMS');
      return;
    }
    if(typeof successCallback !== "undefined" && typeof successCallback !== "function" ){
      console.log("argument successCallback improper");
      throw new TypeError('INVALID PARAMS');
      return;	  
    }
    if(typeof failureCallback !== "undefined" && typeof failureCallback !== "function" ){
      console.log("argument failureCallback improper");
      throw new TypeError('INVALID PARAMS');
      return;	  
    }
    var url = "launch?requestId=" + options.requestId + "&appHandle=" + options.appHandle;
    initiateXHR("POST", url, function(data) {
      appCallback(successCallback, data);
    }, function(err) {
      appCallback(failureCallback, err);
    });
    return;
  };

  STBAppManager.prototype.list = function(options, successCallback, failureCallback) {
    // validate the passed in options object and return error through status code.
    // Check to see if we need validate input or just pass on to lower layers.
    if (typeof options === "undefined" || typeof options.requestId !== "string") {
      console.log("argument missing/improper");
      throw new TypeError('INVALID PARAMS');
	  return;
    }
    if(typeof successCallback !== "undefined" && typeof successCallback !== "function" ){
      console.log("argument successCallback improper");
      throw new TypeError('INVALID PARAMS');
      return;	  
    }
    if(typeof failureCallback !== "undefined" && typeof failureCallback !== "function" ){
      console.log("argument failureCallback improper");
      throw new TypeError('INVALID PARAMS');
      return;	  
    }
    
    var url = "list?requestId=" + options.requestId;
    initiateXHR("POST", url, function(data) {
      appCallback(successCallback, data);
    }, function(err) {
      appCallback(failureCallback, err);
    });
    return;
  };

  STBAppManager.prototype.destroy = function(options) {
    // validate the passed in options object and return error through status code.
    // Check to see if we need validate input or just pass on to lower layers.
    if (typeof options === "undefined" || typeof options.successCallback !== "function" || typeof options.failureCallback  !== "function"
      || typeof options.appHandle !== "number" || typeof options.requestId !== "string") {
      console.log("argument missing/improper");
      return false;
    }
    return true;
  };

  STBAppManager.prototype.uninstall = function(options) {
    // validate the passed in options object and return error through status code.
    // Check to see if we need validate input or just pass on to lower layers.
    if (typeof options === "undefined" || typeof options.successCallback !== "function" || typeof options.failureCallback  !== "function"
      || typeof options.appHandle !== "number" || typeof options.requestId !== "string") {
      console.log("argument missing/improper");
      return false;
    }
    return true;
  };


  // Create the "cisco" namespace in the global scope it it does not exist.
  window.cisco = window.cisco || {};
  window.cisco.appManager = new STBAppManager();
}());
