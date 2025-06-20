function httpGETRequest(url, successCallback, failureCallback) {
  var xmlhttp = new XMLHttpRequest();
  xmlhttp.onreadystatechange = function() {
    if (xmlhttp.readyState == 4 && (xmlhttp.status === 200 )) {
      if (successCallback) { 
	    successCallback(xmlhttp); 
	  }
    }
    else if(xmlhttp.readyState == 4) {
      if (failureCallback) { 
	     failureCallback(xmlhttp); 
	  }
	}
  }
  xmlhttp.open("GET", url, true);
  xmlhttp.send();
}

function httpPOSTRequest(url,payload,successCallback, failureCallback) {
  var xmlhttp = new XMLHttpRequest();
  xmlhttp.onreadystatechange = function() {
    if (xmlhttp.readyState == 4 && ((xmlhttp.status === 200 ) || (xmlhttp.status === 201))){
      if (successCallback) { 
	    successCallback(xmlhttp); 
	  }
    }
	 else if(xmlhttp.readyState == 4) {
      if (failureCallback) { 
	     failureCallback(xmlhttp); 
	  }
	}
  }
  xmlhttp.open("POST", url, true);
  if(payload)
	xmlhttp.send(payload); 
  else
	xmlhttp.send();
}

function httpDELETERequest(url,successCallback, failureCallback) {
  var xmlhttp = new XMLHttpRequest();
  xmlhttp.onreadystatechange = function() {
    if (xmlhttp.readyState == 4 && (xmlhttp.status === 200 )) {
      if (successCallback) { 
	    successCallback(xmlhttp); 
	  }
    }
    else if(xmlhttp.readyState == 4) {
      if (failureCallback) { 
	     failureCallback(xmlhttp); 
	  }
	}
  }
  xmlhttp.open("DELETE", url, true);
  xmlhttp.send();
}