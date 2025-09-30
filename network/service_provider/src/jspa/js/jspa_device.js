(function(){
    'use strict';
  var TARGET = "http://127.0.0.1:4730/jspa/query/";
  var respTextInvalid = JSON.parse("{ \"Error\": { \"code\": 2 } }");
  var respTextReadOnly = JSON.parse("{ \"Error\": { \"code\": 3 } }");

  var STBSystem = function() {

  };

  STBSystem.prototype.get = function(propertyId, successCallback, errorCallback, attributes){
    var url = "";
    if(!propertyId || !successCallback) {
      errorCallback && errorCallback(respTextInvalid);
    } else if(propertyId === "STBInfo") {
      url = TARGET + "stbInfo";
    } else if (propertyId === "HDMIInfo"){
      url = TARGET + "hdmiInfo";
    } else if (propertyId === "AudioControl"){
      url = TARGET + "audioControl";
    } else if (propertyId === "VideoControl"){
      url = TARGET + "videoControl";
    } else if (propertyId === "CardInfo"){
      url = TARGET + "cardInfo";
    } else if (propertyId === "NetworkInfo"){
      url = TARGET + "networkInfo";
    } else if (propertyId === "ActiveSystemContextInfo"){
      url = TARGET + "activeSystemContextInfo";
    } else {
      errorCallback && errorCallback(respTextInvalid);
    }

    if (url){
      if(attributes) {
        if(attributes instanceof Array) {
          url += "?attributes=" + attributes.join(',');
        } else {
          url += "?attributes=" + attributes;
        }
      }

      var xhr = new XMLHttpRequest();
      // For Webkit and Netfront compatbility, responseType is not supported
      if(xhr.responseType){
        xhr.responseType="json";
      }
      xhr.open("GET", url, true);
      xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
          if (xhr.status === 200) {
             //  For Webkit and Netfront compatbility
            var data = (xhr.responseType === "json")? xhr.response: JSON.parse(xhr.responseText);
            successCallback && successCallback(data);
          } else {
            var data = (xhr.responseType === "json")? xhr.response: JSON.parse(xhr.responseText);
            errorCallback && errorCallback(data);
          }
        }
      };
      xhr.send();
    }
  };

  STBSystem.prototype.set = function(propertyId, payload, successCallback, errorCallback){

    var url = "";

    if(!propertyId || !payload)
    {
      errorCallback && errorCallback(respTextInvalid);
    }
    // STBInfo and HDMIInfo are read only so when we get request to set
    //we will return from here it self
    else if(propertyId === "STBInfo" || propertyId === "HDMIInfo")
    {
        errorCallback && errorCallback(respTextReadOnly);
    }
    else if (propertyId === "AudioControl"){
      url = TARGET + "audioControl";
    } else if (propertyId === "VideoControl"){
      url = TARGET + "videoControl";
    }
    else
    {
      errorCallback && errorCallback(respTextInvalid);
    }

    if (url)
    {
      var xhr = new XMLHttpRequest();
      xhr.open("PUT", url, true);
      xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
          if (xhr.status === 200) {
            successCallback && successCallback(xhr.response);
          } else {
            errorCallback && errorCallback(xhr.response);
          }
        }
      };

      if(payload)
        xhr.send(payload);
    }
  };

  // Create the "cisco" namespace in the global scope it it does not exist.
  window.cisco = window.cisco || {};
  // EPG should use "window.cisco.device" to call methods on the "STBSystem"
  window.cisco.device = new STBSystem();

}());

