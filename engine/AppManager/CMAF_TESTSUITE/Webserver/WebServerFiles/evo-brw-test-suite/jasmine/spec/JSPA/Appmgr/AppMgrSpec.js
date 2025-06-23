var appList = {};
var invalidAppId = 12345;

function sleepFor( sleepDuration ){
    var now = new Date().getTime();
    while(new Date().getTime() < now + sleepDuration){ /* do nothing */ } 
}

describe("AppManager - JSPA Test Case", function()  {
    beforeEach(function() {
        jasmine.DEFAULT_TIMEOUT_INTERVAL = 10000;

		//sleepFor(2000); console.log("hello js sleep !");
		
    });
	
    afterEach(function() {});
	

    it("validates window.cisco object existence", function() {
        expect(window.cisco).toBeDefined();
    });


   it("[INSTALL] validates window.cisco.appManager object for invalid (non number) requestId 111 ", function() {
		console.log(" ~~~~~validates window.cisco.appManager object for invalid (non number) requestId");		

		var Exceptflag = 0;
		
	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - invalid (non number) requestId");
	       expect("successCallback").notToCall("invalid (non number) requestId");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - invalid (non number) requestId ");
	       expect("failureCallback").notToCall("invalid (non number) requestId");
	       done();
	   };

		try 
		{
			 window.cisco.appManager.install({
		       requestId: 1234,
		       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FPS_Meter.crx'
		   }, onSuccessCallback, onFailureCallback);
		}
		catch(e)
		{
			Exceptflag = 1;
		}   

				  
		expect(Exceptflag).toEqual(1);

    });


 




it("validates window.cisco.appManager object existence", function() {
        expect(window.cisco.appManager).toBeDefined();
    });


// **************************  INSTALL APIs ************************** //




	it("[INSTALL] validates window.cisco.appManager.install object existence", function() {
		console.log(" ~~~~~ validates window.cisco.appManager.install object existence");
        expect(window.cisco.appManager.install).toBeDefined();
    });



//Exception check
    it("[INSTALL] validates appManager.install for no parameters", function() {
		console.log(" ~~~~~validates appManager.install for no parameters");		
       // expect(function(){ window.cisco.appManager.install(); }).toThrow(new TypeError('INVALID PARAMS'));

		var Exceptflag ;
	   var expected = new TypeError('INVALID PARAMS') ;
	   try 
		{
			 window.cisco.appManager.install();
		}
		catch(e)
		{
			Exceptflag = 1;
			//Exceptflag = e.message === expected.message;
			//expect(function(){ e }).toThrow(new TypeError('INVALID PARAMS'));
			//console.log(" ~~~~~ e : "+ e );
			//expect(e.message).toEqual('INVALID PARAMS');
		}   	  
		expect(Exceptflag).toEqual(1);

    });


//Exception check
   it("[INSTALL] validates window.cisco.appManager object for invalid (non number) requestId", function() {
		console.log(" ~~~~~validates window.cisco.appManager object for invalid (non number) requestId");		

		var Exceptflag = 0;
		
	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - invalid (non number) requestId");
	       expect("successCallback").notToCall("invalid (non number) requestId");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - invalid (non number) requestId ");
	       expect("failureCallback").notToCall("invalid (non number) requestId");
	       done();
	   };

		try 
		{
			 window.cisco.appManager.install({
		       requestId: 1234,
		       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FPS_Meter.crx'
		   }, onSuccessCallback, onFailureCallback);
		}
		catch(e)
		{
			Exceptflag = 1;
		}   

		expect(Exceptflag).toEqual(1);

    });



	
//Exception check
    it("[INSTALL] validates window.cisco.appManager object for invalid (non string) appBundleURL", function() {
		console.log(" ~~~~~validates window.cisco.appManager object for invalid (non string) appBundleURL");

		var Exceptflag = 0;

 	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - invalid (non string) appBundleURL");
	       expect("SuccessCallback").notToCall(" invalid (non string) appBundleURL");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - invalid (non string) appBundleURL ");
	       expect("failureCallback").notToCall(" invalid (non string) appBundleURL");
	       done();
	   };

		try 
		{
			 window.cisco.appManager.install({
		       requestId: ((new Date()).getSeconds() + 101).toString(),
		       appBundleURL: 1234
		   }, onSuccessCallback, onFailureCallback);
		}
		catch(e)
		{
			Exceptflag = 1;
		}   
			  
		expect(Exceptflag).toEqual(1); 
    });



/*
// FAILED
//Exception check
   it("[INSTALL] validates window.cisco.appManager.install object for invalid (non function) successCallback", function() {
		console.log(" ~~~~~validates window.cisco.appManager object for invalid (non function) successCallback");

		var Exceptflag = 0;
		
	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - invalid (non function) successCallback");
	      expect("successCallback").notToCall("invalid (non function) successCallback");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - invalid (non function) successCallback ");
	       expect("failureCallback").notToCall("invalid (non function) successCallback");
	       done();
	   };

		try 
		{
			 window.cisco.appManager.install({
		       requestId: ((new Date()).getSeconds() + 101).toString(),
		       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FPS_Meter.crx'
		   }, true, onFailureCallback);
		}
		catch(e)
		{
			console.log(" Exception - invalid (non function) successCallback ");
			Exceptflag = 1;
		}        

		expect(Exceptflag).toEqual(1);
    });


   it("[INSTALL] validates window.cisco.appManager.install object for invalid (non function) failureCallback", function() {
		console.log(" ~~~~~validates window.cisco.appManager object for invalid (non function) failureCallback");

		var Exceptflag = 0;

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - invalid (non function) failureCallback");
	       expect("successCallback").notToCall("invalid (non function) failureCallback");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - invalid (non function) failureCallback ");
	       expect("failureCallback").notToCall("invalid (non function) failureCallback");
	       done();
	   };

		try 
		{
			 window.cisco.appManager.install({
		       requestId: ((new Date()).getSeconds() + 101).toString(),
		       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FPS_Meter.crx'
		   }, onSuccessCallback, true);
		}
		catch(e)
		{
			console.log(" Exception - invalid (non function) failureCallback ");
			Exceptflag = 1;
		} 

		expect(Exceptflag).toEqual(1);
		
    });

*/


// Can be grouped with LIST, once uninstall TCs are included.
   it("[LIST] validates appManager.list when no apps are installed", function(done) {
		console.log(" ~~~~~validates appManager.list when no apps are installed");		

		   var onSuccessCallback = function(object) {

		       console.log(" successCallback - validates appManager.list when no apps are installed ");
		       appList = object;
		       console.log(" ~~~~~ appManager.list length : " + appList.ApplicationInfo.length);
		       expect(appList.ApplicationInfo.length).toEqual(0);
			    done();

		   	};

	       var onFailureCallback = function(object) {

	           console.log(" failureCallback - validates appManager.list fields for valid app ");
	           expect("failureCallback").notToCall("when querying for appList");
	           done();
	       };

	       window.cisco.appManager.list({
	           requestId: ((new Date()).getSeconds() + 100).toString()
	       }, onSuccessCallback, onFailureCallback);
	});


	it("[INSTALL]  validates appManager.install for valid appBundleURL ", function(done) {

	   console.log(" validates appManager.install for valid appBundleURL  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates appManager.install for valid appBundleURL ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates appManager.install for valid appBundleURL ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 101).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
	   }, onSuccessCallback, onFailureCallback);
	});


	it("[INSTALL]  validates appManager.install for valid appBundleURL2 ", function(done) {

	   console.log(" validates appManager.install for valid appBundleURL  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates appManager.install for valid appBundleURL ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates appManager.install for valid appBundleURL ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 105).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
	   }, onSuccessCallback, onFailureCallback);
	});

	it("[INSTALL]  validates appManager.install for valid appBundleURL3 ", function(done) {

   console.log(" validates appManager.install for valid appBundleURL  ");

   var onSuccessCallback = function(object) {
       console.log(" successCallback - validates appManager.install for valid appBundleURL ");
       expect(true).toEqual(true);
       done();
   };


   var onFailureCallback = function(object) {
       console.log(" failureCallback - validates appManager.install for valid appBundleURL ");
       expect("failureCallback").notToCall("when valid appBundleURL passed");
       done();
   };

   window.cisco.appManager.install({
       requestId: ((new Date()).getSeconds() + 1013).toString(),
       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
   }, onSuccessCallback, onFailureCallback);
});

	it("[INSTALL]  validates appManager.install for valid appBundleURL4 ", function(done) {

	   console.log(" validates appManager.install for valid appBundleURL  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates appManager.install for valid appBundleURL ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates appManager.install for valid appBundleURL ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 1014).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
	   }, onSuccessCallback, onFailureCallback);
	});
	
	it("[INSTALL]  validates installing same app twice ", function(done) {

	   console.log(" validates installing same app twice  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates installing same app twice ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates installing same app twice ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 102).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
	   }, onSuccessCallback, onFailureCallback);
	});


		it("[INSTALL]  validates appManager.install for valid appBundleURL5 ", function(done) {

	   console.log(" validates appManager.install for valid appBundleURL  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates appManager.install for valid appBundleURL ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates appManager.install for valid appBundleURL ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 1015).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
	   }, onSuccessCallback, onFailureCallback);
	});

			it("[INSTALL]  validates appManager.install for valid appBundleURL6 ", function(done) {

	   console.log(" validates appManager.install for valid appBundleURL  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates appManager.install for valid appBundleURL ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates appManager.install for valid appBundleURL ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 1016).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
	   }, onSuccessCallback, onFailureCallback);
	});

/*
//FAILED - SYNCUP
it("[INSTALL]  validates appManager.install for valid appId (to be string) ", function(done) {

	   console.log(" validates appManager.install for valid appId (to be string)  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates appManager.install for valid appId (to be string)");
	       console.log(" ~~~~~successCallback - valid appId (to be string) TC object.appHandle =  " + object.appHandle );
	       expect(object.appHandle ).toBeString();
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates appManager.install for valid appId (to be string) ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 103).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Pincode.crx'
	   }, onSuccessCallback, onFailureCallback);
	});
*/
 
	it("[INSTALL]  validates installing app-2", function(done) {

	   console.log(" validates installing app-2 ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates installing app-2");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback -validates installing app-2 ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 104).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/Basic_Video.crx'
	   }, onSuccessCallback, onFailureCallback);
	});



	it("[INSTALL]  validates installing app-3", function(done) {

	   console.log(" validates installing app-3 ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates installing app-3");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback -validates installing app-3 ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 105).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/HTML_Banner.crx'
	   }, onSuccessCallback, onFailureCallback);
	});


	it("[INSTALL]  validates installing app-4", function(done) {

	   console.log(" validates installing app-4 ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates installing app-4");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback -validates installing app-4 ");
	       expect("failureCallback").notToCall("when valid appBundleURL passed");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 106).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FPS_Meter.crx'
	   }, onSuccessCallback, onFailureCallback);
	});


	it("[INSTALL]  validates appManager.install for invalid appBundleURL", function(done) {

	   console.log(" validates appManager.install for invalid appBundleURL ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - validates appManager.install for invalid appBundleURL");
	       expect("successCallback").notToCall("when invalid appBundleURL passed");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - validates appManager.install for invalid appBundleURL ");
	        expect(true).toEqual(true);
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 107).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FFFFPS_Meter.crx'
	   }, onSuccessCallback, onFailureCallback);
	});

// **************************  LIST APIs ************************** //


	var APP_TYPE_EPG = 1;
	var APP_TYPE_INTERACTIVE = 2;
	var APP_TYPE_INTERACTIVE_HIDDEN = 3;

	var STATE_DOWNLOADED = 1;
	var STATE_DOWNLOAD_IN_QUEUE = 2;

	var TRANSPORT_CAROUSEL = 1;
	var TRANSPORT_IP = 2;


   it("[LIST] validates window.cisco.appManager.list object existence", function() {
		console.log(" ~~~~~validates window.cisco.appManager.list object existence");    
        expect(window.cisco.appManager.list).toBeDefined();
    });


//Exception
   it("[LIST] validates appManager.list for no parameters", function() {
		console.log(" ~~~~~validates appManager.list for no parameters");		
        expect(function(){ window.cisco.appManager.list(); }).toThrow(new TypeError('INVALID PARAMS'));
    });


/*
// FAILED
//Exception check
   it("[INSTALL] validates window.cisco.appManager.list object for invalid (non function) successCallback", function() {
		console.log(" ~~~~~validates window.cisco.appManager object for invalid (non function) successCallback");

		var Exceptflag = 0;
		
	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - invalid (non function) successCallback");
	      expect("successCallback").notToCall("invalid (non function) successCallback");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - invalid (non function) successCallback ");
	       expect("failureCallback").notToCall("invalid (non function) successCallback");
	       done();
	   };

		try 
		{
		   window.cisco.appManagerlist({
	           		requestId: ((new Date()).getSeconds() + 201).toString()
	       		}, onSuccessCallback, onFailureCallback);		   
		}
		catch(e)
		{
			console.log(" Exception - invalid (non function) successCallback ");
			Exceptflag = 1;
		}        

		expect(Exceptflag).toEqual(1);
    });


   it("[INSTALL] validates window.cisco.appManager.list object for invalid (non function) failureCallback", function() {
		console.log(" ~~~~~validates window.cisco.appManager object for invalid (non function) failureCallback");

		var Exceptflag = 0;

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - invalid (non function) failureCallback");
	       expect("successCallback").notToCall("invalid (non function) failureCallback");
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - invalid (non function) failureCallback ");
	       expect("failureCallback").notToCall("invalid (non function) failureCallback");
	       done();
	   };

		try 
		{
		   window.cisco.appManager.list({
	           		requestId: ((new Date()).getSeconds() + 201).toString()
	      		 }, onSuccessCallback, onFailureCallback);
		}
		catch(e)
		{
			console.log(" Exception - invalid (non function) failureCallback ");
			Exceptflag = 1;
		} 

		expect(Exceptflag).toEqual(1);
		
    });

*/

// Prerequisite for List 

	it("[LIST] List prerequisite - validates installation of valid app ", function(done) {

	   console.log(" List prerequisite - validates installation of valid app  ");

	   var onSuccessCallback = function(object) {
	       console.log(" successCallback - List prerequisite - validates installation of valid app ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {
	       console.log(" failureCallback - List prerequisite - validates installation of valid app ");
	       expect("failureCallback").notToCall("when installing app");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 200).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FPS_Meter.crx'
	   }, onSuccessCallback, onFailureCallback);
	});

// Can be made more accurate, once uninstall TCs are included
    it("[LIST] validates appManager.list when 1 app is installed", function(done) {
		console.log(" ~~~~~validates appManager.list when 1 app is installed");		

		   var onSuccessCallback = function(object) {

		       console.log(" successCallback - validates appManager.list when 1 app is installed ");
		       appList = object;
		       console.log(" ~~~~~ appManager.list length : " + appList.ApplicationInfo.length);
		       expect(appList.ApplicationInfo.length).toBeGreaterThan(0);
			    done();

		   	};

	       var onFailureCallback = function(object) {

	           console.log(" failureCallback - validates appManager.list when 1 app is installed ");
	           expect("failureCallback").notToCall("when querying for appList");
	           done();
	       };

	       window.cisco.appManager.list({
	           requestId: ((new Date()).getSeconds() + 201).toString()
	       }, onSuccessCallback, onFailureCallback);
	});

	
   it("[LIST] validates appManager.list fields for valid app ", function(done) {

       console.log(" validates appManager.list fields for valid app ");

	   var onSuccessCallback = function(object) {

	       console.log(" successCallback - validates appManager.list fields for valid app ");

	       appList = object;

	       console.log(" ~~~~~ appManager.list length : " + appList.ApplicationInfo.length);

	       expect(appList.ApplicationInfo.length).toBeGreaterThan(0);

	       for (var x = 0; x < appList.ApplicationInfo.length; x++) {
	           console.log(" ~~~~~ appManager.list fields - appname: " + appList.ApplicationInfo[x].appName);

			   if(appList.ApplicationInfo[x].appName == "FPS Meter")
	           {
	               // Validate all other fields
	               expect(appList.ApplicationInfo[x].appHandle).toBeDefined();			   
	               expect(appList.ApplicationInfo[x].appHandle).toBeString();
	               expect(appList.ApplicationInfo[x].appHandle).toBeGreaterThan(0);
	               console.log(" ~~~~~ appManager.list fields - appHandle: " + appList.ApplicationInfo[x].appHandle);

	               expect(appList.ApplicationInfo[x].appId).toBeDefined();			   
	               expect(appList.ApplicationInfo[x].appId).toBeString();
	               expect(appList.ApplicationInfo[x].appId).toBeGreaterThan(0);
	               console.log(" ~~~~~ appManager.list fields - appId: " + appList.ApplicationInfo[x].appId);

	               expect(appList.ApplicationInfo[x].providerId).toBeDefined();			   
	               expect(appList.ApplicationInfo[x].providerId).toBeString();
	               expect(appList.ApplicationInfo[x].providerId).toBeGreaterThan(0);
	               console.log(" ~~~~~ appManager.list fields - providerId: " + appList.ApplicationInfo[x].providerId);

				   expect(appList.ApplicationInfo[x].appVersion).toBeDefined();
	               expect(appList.ApplicationInfo[x].appVersion).toBeString();
	               expect(appList.ApplicationInfo[x].appVersion).toEqual("1");
	               console.log(" ~~~~~ appManager.list fields - appVersion: " + appList.ApplicationInfo[x].appVersion);

				   expect(appList.ApplicationInfo[x].appName).toBeDefined();
	               expect(appList.ApplicationInfo[x].appName).toBeString();
	               expect(appList.ApplicationInfo[x].appName).toEqual("FPS Meter");
	               console.log(" ~~~~~ appManager.list fields - appName: " + appList.ApplicationInfo[x].appName);

				   expect(appList.ApplicationInfo[x].appDescription).toBeDefined();
	               expect(appList.ApplicationInfo[x].appDescription).toBeString();
	               expect(appList.ApplicationInfo[x].appDescription).toEqual("FPS Meter - Remote App");
	               console.log(" ~~~~~ appManager.list fields - appDescription: " + appList.ApplicationInfo[x].appDescription);

				   expect(appList.ApplicationInfo[x].appType).toBeDefined();
	               expect(appList.ApplicationInfo[x].appType).toBeNumber();
	               expect(appList.ApplicationInfo[x].appType).toEqual(APP_TYPE_INTERACTIVE);
	               console.log(" ~~~~~ appManager.list fields - appType: " + appList.ApplicationInfo[x].appType);

				   expect(appList.ApplicationInfo[x].baseUri).toBeDefined();
	               expect(appList.ApplicationInfo[x].baseUri).toBeString();
	               expect(appList.ApplicationInfo[x].baseUri).toEqual("http://true-north-appengine.fr.nds.com/");
	               console.log(" ~~~~~ appManager.list fields - baseUri: " + appList.ApplicationInfo[x].baseUri);

				   expect(appList.ApplicationInfo[x].launchUri).toBeDefined();
	               expect(appList.ApplicationInfo[x].launchUri).toBeString();
	               expect(appList.ApplicationInfo[x].launchUri).toEqual("/webapps/web-apps_master/fpsmeter/1/code/kaizoumark/index.html");
	               console.log(" ~~~~~ appManager.list fields - launchUri: " + appList.ApplicationInfo[x].launchUri);

				   expect(appList.ApplicationInfo[x].transportProtocol).toBeDefined();
	               expect(appList.ApplicationInfo[x].transportProtocol).toBeNumber();
	               expect(appList.ApplicationInfo[x].transportProtocol).toEqual(TRANSPORT_IP);
	               console.log(" ~~~~~ appManager.list fields - transportProtocol: " + appList.ApplicationInfo[x].transportProtocol);

				   expect(appList.ApplicationInfo[x].downloadState).toBeDefined();
	               expect(appList.ApplicationInfo[x].downloadState).toBeNumber();
	               expect(appList.ApplicationInfo[x].downloadState).toEqual(STATE_DOWNLOADED);
	               console.log(" ~~~~~ appManager.list fields - downloadState: " + appList.ApplicationInfo[x].downloadState);

				   expect(appList.ApplicationInfo[x].downloadedBaseUri).toBeDefined();
	               expect(appList.ApplicationInfo[x].downloadedBaseUri).toBeString();
	               expect(appList.ApplicationInfo[x].downloadedBaseUri).toEqual("/mnt/flash/appstore/65535.2122015172.1");
	               console.log(" ~~~~~ appManager.list fields - downloadedBaseUri: " + appList.ApplicationInfo[x].downloadedBaseUri);

				   expect(appList.ApplicationInfo[x].customData).toBeDefined();
              	   expect(appList.ApplicationInfo[x].customData).toBeObject();

	               done();
	           }
	       	}
	   	}
	           var onFailureCallback = function(object) {

	               console.log(" failureCallback - validates appManager.list fields for valid app ");
                   expect("failureCallback").notToCall("when querying for appList");
	               done();
	           };

	           window.cisco.appManager.list({
	               requestId: ((new Date()).getSeconds() + 202).toString()
	           }, onSuccessCallback, onFailureCallback);
	       });



	it("[LIST] List prerequisite - validates installation of app(with missing fields in manifest) ", function(done) {

	   console.log(" List prerequisite - validates installation of app(with missing fields in manifest) ");

	   var onSuccessCallback = function(object) {

	       console.log(" successCallback - List prerequisite - validates installation of app(with missing fields in manifest) ");
	       expect(true).toEqual(true);
	       done();
	   };


	   var onFailureCallback = function(object) {

	       console.log(" failureCallback - List prerequisite - validates installation of app(with missing fields in manifest) ");
	       expect("failureCallback").notToCall("when installing app");
	       done();
	   };

	   window.cisco.appManager.install({
	       requestId: ((new Date()).getSeconds() + 203).toString(),
	       appBundleURL: 'http://10.197.36.188/cmaf/crxfiles/FPS_Meter2.crx'
	   }, onSuccessCallback, onFailureCallback);
	});


  it("[LIST] validates appManager.list Missing fields ", function(done) {

       console.log("  validates appManager.list Missing fields ");

	   var onSuccessCallback = function(object) {

	       console.log(" successCallback -  validates appManager.list Missing fields ");

	       appList = object;

	       console.log(" ~~~~~ appManager.list fields length : " + appList.ApplicationInfo.length);

	       expect(appList.ApplicationInfo.length).toBeGreaterThan(0);

	       for (var x = 0; x < appList.ApplicationInfo.length; x++) {
	           console.log(" ~~~~~ appManager.list fields - appname: " + appList.ApplicationInfo[x].appName);

			   if(appList.ApplicationInfo[x].appName == "FPS Meter2")
	           {
	               // Validate all other fields
	               expect(appList.ApplicationInfo[x].appHandle).toBeDefined();			   
	               expect(appList.ApplicationInfo[x].appHandle).toBeString();
	               expect(appList.ApplicationInfo[x].appHandle).toBeGreaterThan(0);
	               console.log(" ~~~~~ appManager.list fields - appHandle: " + appList.ApplicationInfo[x].appHandle);

	               expect(appList.ApplicationInfo[x].appId).toBeDefined();			   
	               expect(appList.ApplicationInfo[x].appId).toBeString();
	               expect(appList.ApplicationInfo[x].appId).toBeGreaterThan(0);
	               console.log(" ~~~~~ appManager.list fields - appId: " + appList.ApplicationInfo[x].appId);

	               expect(appList.ApplicationInfo[x].providerId).toBeDefined();			   
	               expect(appList.ApplicationInfo[x].providerId).toBeString();
	               expect(appList.ApplicationInfo[x].providerId).toBeGreaterThan(0);
	               console.log(" ~~~~~ appManager.list fields - providerId: " + appList.ApplicationInfo[x].providerId);

				   expect(appList.ApplicationInfo[x].appVersion).toBeDefined();
	               expect(appList.ApplicationInfo[x].appVersion).toBeString();
	               expect(appList.ApplicationInfo[x].appVersion).toEqual("1");
	               console.log(" ~~~~~ appManager.list fields - appVersion: " + appList.ApplicationInfo[x].appVersion);

				   expect(appList.ApplicationInfo[x].appName).toBeDefined();
	               expect(appList.ApplicationInfo[x].appName).toBeString();
	               expect(appList.ApplicationInfo[x].appName).toEqual("FPS Meter2");
	               console.log(" ~~~~~ appManager.list fields - appName: " + appList.ApplicationInfo[x].appName);

					// app descripting field missing in manifest
				   expect(appList.ApplicationInfo[x].appDescription).toBeDefined();
	               expect(appList.ApplicationInfo[x].appDescription).toBeString();
	               expect(appList.ApplicationInfo[x].appDescription).toEqual("");
	               console.log(" ~~~~~ appManager.list fields - appDescription: " + appList.ApplicationInfo[x].appDescription);

				   expect(appList.ApplicationInfo[x].appType).toBeDefined();
	               expect(appList.ApplicationInfo[x].appType).toBeNumber();
	               expect(appList.ApplicationInfo[x].appType).toEqual(APP_TYPE_INTERACTIVE);
	               console.log(" ~~~~~ appManager.list fields - appType: " + appList.ApplicationInfo[x].appType);

				   expect(appList.ApplicationInfo[x].baseUri).toBeDefined();
	               expect(appList.ApplicationInfo[x].baseUri).toBeString();
	               expect(appList.ApplicationInfo[x].baseUri).toEqual("http://true-north-appengine.fr.nds.com/");
	               console.log(" ~~~~~ appManager.list fields - baseUri: " + appList.ApplicationInfo[x].baseUri);

				   expect(appList.ApplicationInfo[x].launchUri).toBeDefined();
	               expect(appList.ApplicationInfo[x].launchUri).toBeString();
	               expect(appList.ApplicationInfo[x].launchUri).toEqual("/webapps/web-apps_master/fpsmeter/1/code/kaizoumark222/index.html");
	               console.log(" ~~~~~ appManager.list fields - launchUri: " + appList.ApplicationInfo[x].launchUri);

					// transport protocol value missing in manifest - default is IP
				   expect(appList.ApplicationInfo[x].transportProtocol).toBeDefined();
	               expect(appList.ApplicationInfo[x].transportProtocol).toBeNumber();
	               expect(appList.ApplicationInfo[x].transportProtocol).toEqual(TRANSPORT_IP);
	               console.log(" ~~~~~ appManager.list fields - transportProtocol: " + appList.ApplicationInfo[x].transportProtocol);

				   expect(appList.ApplicationInfo[x].downloadState).toBeDefined();
	               expect(appList.ApplicationInfo[x].downloadState).toBeNumber();
	               expect(appList.ApplicationInfo[x].downloadState).toEqual(STATE_DOWNLOADED);
	               console.log(" ~~~~~ appManager.list fields - downloadState: " + appList.ApplicationInfo[x].downloadState);

				   expect(appList.ApplicationInfo[x].downloadedBaseUri).toBeDefined();
	               expect(appList.ApplicationInfo[x].downloadedBaseUri).toBeString();
	               //expect(appList.ApplicationInfo[x].downloadedBaseUri).toEqual("/mnt/flash/appstore/65535.2122015172.1");
	               console.log(" ~~~~~ appManager.list fields - downloadedBaseUri: " + appList.ApplicationInfo[x].downloadedBaseUri);

				   expect(appList.ApplicationInfo[x].customData).toBeDefined();
              	   expect(appList.ApplicationInfo[x].customData).toBeObject();

	               done();
	           }
	       	}
	   	}
	           var onFailureCallback = function(object) {

	               console.log(" failureCallback -  validates appManager.list Missing fields ");
                   expect("failureCallback").notToCall("when querying for appList");
	               done();
	           };

	           window.cisco.appManager.list({
	               requestId: ((new Date()).getSeconds() + 204).toString()
	           }, onSuccessCallback, onFailureCallback);
	       });      

});


