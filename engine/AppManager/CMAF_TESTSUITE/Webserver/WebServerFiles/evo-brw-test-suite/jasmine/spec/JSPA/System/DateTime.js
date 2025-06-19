describe("Setting time tests", function() {
    var originalTimeout;	
    afterEach(function() {
      jasmine.DEFAULT_TIMEOUT_INTERVAL = originalTimeout;
    });
	
    beforeEach(function() {
      originalTimeout = jasmine.DEFAULT_TIMEOUT_INTERVAL;
      jasmine.DEFAULT_TIMEOUT_INTERVAL = 10000;
    });
	
    it("Check that javascript time is as that got from webscape", function(done) {
	  var onSuccessCallback = function(response) {
      var webscapeTime = new Date(response.responseText.trim());
      var currentDate = new Date();
      //The possible timezone offsets are from UTC-12:00 to UTC+14:00
	  if (Math.abs(webscapeTime - currentDate) <= (3600 * 1000 * 14)) {
		done();
	  }
	  };
	  httpGETRequest("http://10.197.35.239/webscape/webkit/date.php", onSuccessCallback);
    });
	
    it("Check that the timer is updated", function(done) {
	  var timerInterval = 5000;
      var currentDate = new Date();
       setTimeout(function() {
	    var newCurrentDate = new Date();
		if (Math.abs(newCurrentDate - currentDate - timerInterval) < 200) {
          done();
		}
      }, timerInterval); 
    });

  });
