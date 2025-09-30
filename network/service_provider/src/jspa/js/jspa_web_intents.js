(function() {
  'use strict'; // To avoid use of undeclared variables.
  var TARGET = "http://127.0.0.1:4730/jspa/query/cmaf/";

  function initiateXHR(method, pathAndQuery, payload, success, failure) {
    var url = TARGET + pathAndQuery;
    var xhr = new XMLHttpRequest();

    xhr.open(method, url, true);
    // Add Cors related headers for NF Browser
    if(navigator.appName == "ACCESS Netfront"){
       xhr.setRequestHeader("origin", "http://127.0.0.1");
       xhr.setRequestHeader("Accept", "*/*");
    }
    xhr.setRequestHeader("Content-Type", "application/json");

    xhr.onreadystatechange = function() {
      if (xhr.readyState === 4) {
        if (xhr.status === 200) {
          if (success) {
          success(JSON.parse(xhr.responseText))
          }
        } else {
          if (failure) {
          failure(JSON.parse(xhr.responseText))
          }
        }
      }
    };
    xhr.send(payload);
  }

  //This class implements the cisco.service namespace.
  var Service = function() {
  };

  // Method to be overridden by applications that provides a service through the webintents API.
  // This method will be called after the "onload" event of window/document objects.
  // Is up to the application to ensure that it is in the correct state to manage the intent demand and delay treatment if needed.
  // Example:
  // window.onhashchange = function(){
  //  cisco.service.onIntent =  function(intent){
  //    console.log("Got intent request: " + intent.action);
  //    if(appReady === true){
  //    //if app is ready treat the intent
  //    processIntent(intent);
  //    }else{
  //    //Store intent so it can be processed later on
  //    window.intent = intent;
  //    }
  //  }
  //  }
  // Params: {Intent} intent Structure containing action information for the requested service as well as data and data type
  //
  Service.prototype.onIntent = function(intent){
    console.log("This application does not make use of onIntent notification");
  }

  // Name Intent
  //
  // Exports: Intent as Service.Intent
  // Class: Intent
  // This is the definition of Intent object to be used by Service module.
  // Constructor:
  // param {String} action Type of action asked.
  // param {String} type Content type of the data object.
  // param {String|Object} data Extra parameters for the Intent.
  // return Intent Object
  var Intent = function(action, type, data) {
    this.action = action;
    this.type = type;
    this.data = data;
  }

  var lastIntent = undefined;

  function appCallback(callback, param) {
    if (typeof callback === 'object') {
      if (typeof callback.handleEvent === 'function') {
        callback.handleEvent(param);
      }
    } else if (typeof callback === 'function') {
      callback(param);
    }
  }

  Service.prototype.startActivity = function(intent, successCallback, failureCallback) {
    if (intent == undefined || !(intent instanceof Intent)) {
      throw new TypeError('INVALID PARAMS');
      return;
    }

    var url = "startActivity?action=" + intent.action + "&type=" + intent.type;
    var intentData = (undefined != intent.data) ? JSON.stringify(intent.data) : "{}";
    initiateXHR("POST", url, intentData, function(data) {
      appCallback(successCallback, data);
    }, function(err) {
      appCallback(failureCallback, err);
    });
    return;
  };

  // JSON Syntax of incoming 'onIntentData' {
  //   "handle":  uint32,
  //   "intent":{ "action":"<Action URL>", "type":"application/json", "data":"{<JSON payload> }" }
  // }
  Service.prototype._onIntentPrivate = function(onIntentData) {
    lastIntent = new _privIntent(onIntentData.intent.action,
    onIntentData.intent.type, onIntentData.intent.data,
    onIntentData.handle);
    window.cisco.service.onIntent(lastIntent);
  };

  function _privIntent(action, type, data, intentHandle) {
    var intent = new Intent(action, type, data);

    intent.postResult = function(responseData) {
      var url = "intentResponse?intentHandle=" + intentHandle + "&intentStatus=" + 0;
      var responseStr = (undefined != responseData) ? JSON.stringify(responseData) : "{}";
      initiateXHR("POST", url, responseStr, undefined, undefined);
      lastIntent = undefined;
      return true;
    };

    intent.postFailure = function(responseData) {
      var url = "intentResponse?intentHandle=" + intentHandle + "&intentStatus=" + 1;
      var responseStr = (undefined != responseData) ? JSON.stringify(responseData) : "{}";
      initiateXHR("POST", url, responseStr, undefined, undefined);
      lastIntent = undefined;
      return true;
    };
    return intent;
  }

  // Incoming 'evt' is instance of CustomEvent and  its member 'detail' have the payload
  function _privWebIntentCB(evt){
    window.cisco.service._onIntentPrivate(JSON.parse(evt.detail));
  }

  // EDGE CASE: Application serving an intent dies before leaving answering. Register to unload events
  // And if on arrives with an intent still not processed. call postFailure().
  window.addEventListener("unload", function() {
    if (lastIntent !== undefined) {
      lastIntent.postFailure("Application terminated unexpectedly");
    }
  });

  //Create the "cisco" namespace in the global scope if it does not exist.
  window.cisco = window.cisco || {};
  window.cisco.service = new Service();
  window.Intent = Intent;

  // NOTE: expected that jspa_notify.js loaded before to access window.cisco.notification
  if(undefined != window.cisco.notification){
    window.cisco.notification.NotificationService.addEventListener("WEBINTENT_SERVICES",_privWebIntentCB);
  }else{
    alert("window.cisco.notification is not defined");
  }
}());

