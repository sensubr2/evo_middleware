var install_urls = [ "http://10.197.36.188/cmaf/crxfiles/Pincode.crx",
                     "http://10.197.36.188/cmaf/crxfiles/Basic_Video.crx",
                     "http://10.197.36.188/cmaf/crxfiles/HTML_Banner.crx",
                     "http://10.197.36.188/cmaf/crxfiles/FPS_Meter.crx",
                     "abcdefg"
                    ];
//http://10.197.36.209/crxfiles/Pincode_invalid.crx
my_failure = function(object){
    console.log( "Operation failed for requestId  "+object.requestId+"  apiStatus "+object.apiStatus+"\n" );
}

install_success = function(object){
    
    //var obj = JSON.parse(object);
    
	console.log( "App Installed Successfully : with appId " + object.appId + "\n");
	console.log( "App Installed Successfully : with requestId " + object.requestId + "\n");
	console.log( "App Installed Successfully : with apiStatus " + object.apiStatus + "\n");
    
}

/* CMAF APIS */
function installApp( i ) {
    
    console.log("inside installApp");

    if (window.cisco.appManager === undefined) {
    
        console.log("appManager API not defined");
    } else {
        
            window.cisco.appManager.install({ 
                    requestId : (new Date()).getSeconds(),
                    appBundleURL : install_urls[i],
                    successCallback : install_success,
                    failureCallback : my_failure
			});
			
			if(i === 3)
			{
			window.cisco.appManager.install({ 
                    requestId : ((new Date()).getSeconds() +1),
                    appBundleURL : install_urls[0],
                    successCallback : install_success,
                    failureCallback : my_failure
			});
			}
			
        
        //document.getElementById('install').focus();
    }
}


function onLoad()
{
    document.getElementById('install1').focus();
}
