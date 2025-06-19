
(function(){

    var STBUnitTest = function() { };
	var TARGET = "http://127.0.0.1:8081/jspa/query/unittest/";
	//var count = 0;

	function initiateXHR(method, pathAndQuery, success, failure) {
		//count++;
		//var i = count;
		var url = TARGET + pathAndQuery;
		var xhr = new XMLHttpRequest();
		xhr.open(method, url, true);
		//console.log("i = " + i + " url = " + url);
		xhr.onreadystatechange = function() {
			//console.log("readystatechange - " + i + ", " + xhr.readyState + ", " + xhr.status);
			if (xhr.readyState == 4) {
			console.log("xhr.readyState == 4");
				if (xhr.status == 200) {
					success(xhr.responseText);
				}
				else {
				console.log("xhr.status != 200" + "status" + xhr.status);
					failure(xhr.statusText);
				}

			}
		};
		xhr.send();
	}
	
	STBUnitTest.prototype.postEvent = function(eventType) {
		initiateXHR("GET", "postevent?type=" + eventType, function() {
				//console.log("Event Posted Successfully");
			}, 
			function () {
				console.log("Event Posting Failed!!!");				
			});
	};
	
    // Create the "cisco" namespace in the global scope it it does not exist.
    window.cisco = window.cisco || {};
    // EPG should use "window.cisco.device" to call methods on the "STBSystem"
    window.cisco.unittest = new STBUnitTest();

}());


