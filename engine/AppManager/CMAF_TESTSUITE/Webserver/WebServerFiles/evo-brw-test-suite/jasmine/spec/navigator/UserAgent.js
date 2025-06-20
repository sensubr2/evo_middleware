describe("UserAgent", function() {
    //User agent is of the format
    // Mozilla/5.0 (Unknown; Linux) AppleWebKit (KHTML, like Gecko) Evolution CiscoBrowser/<browser_version> Chrome/<optional version>
    var pattern = new RegExp("^Mozilla\/5.0 \\(Unknown; Linux\\) AppleWebKit \\(KHTML, like Gecko\\) [a-zA-Z0-9\/]+ CiscoBrowser\/.+ Chrome(\/[0-9]+.[0-9]+.[0-9]+.[0-9]+)?$");
    afterEach(function() {
    });
	
    beforeEach(function() {
    });
	
    it("Check that javascript user agent got from the server is in the expected format", function(done) {
	  var onSuccessCallback = function(response) {
      var webscapeUserAgent = response.responseText.trim();
      if (pattern.test(webscapeUserAgent)) {
      done();
      }
	  };
	  var failureCallback = function(response) {
		// Do Nothing for NOW 
	  };
	  httpGETRequest("http://10.197.35.239/webscape/Suraj/user_agent.php", onSuccessCallback, failureCallback);
    });
    it("Check that navigator.userAgent is in the expected format", function() {
      expect(navigator.userAgent).toMatch(pattern);
    });
  });
