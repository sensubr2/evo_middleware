var Plugin = (function(){

	var PluginObject = {};

	PluginObject.theObject = document.getElementById("NDSObj");

	try
	{
		if(PluginObject.theObject == undefined)
		{
			PluginObject.theObject        =  document.createElement("object");
			PluginObject.theObject.id     =  "NDSObj";
			//PluginObject.theObject.type =  "application/x-nds-extension-plugin";

			PluginObject.theObject.setAttribute('type','application/x-nds-extension-plugin');
			PluginObject.theObject.setAttribute('height','0');
			PluginObject.theObject.setAttribute('width','0');

			document.body.appendChild(PluginObject.theObject);
		}
	}

	catch(ex)
	{
		alert("Exception");
	}

	PluginObject.getAppmanObj = function() {
  		return PluginObject.theObject.getAppman();
	};

	return PluginObject;

}());

var ApplicationManager = (function(){

    var appMgrIns = {};
	
    appMgrIns.theObject = Plugin.getAppmanObj();
    
	appMgrIns.APPLICATION_STATE_ACTIVE_FOCUSSED = 0;
	    
	 
	appMgrIns.APPLICATION_STATE_ACTIVE_UNFOCUSSED = 1;
		
	    
	appMgrIns.APPLICATION_STATE_HIDDEN = 2;
		
	   
	appMgrIns.APPLICATION_STATE_STOPPED = 3;
	    
	    
	appMgrIns.onApplicationStateChange = null;
	    
    appMgrIns.appStateChange = function(){
        if (appMgrIns.onApplicationStateChange != null) {
			alert("appMgrIns.appStateChange");
            var appInstance = appMgrIns.theObject.getApplication();
            appMgrIns.theObject.onApplicationStateChange = appInstance.getState();
        }
    };
		
	     
    appMgrIns.onReceiveMessage = null;
    
    appMgrIns.appReceiveMessage = function(){
        if (appMgrIns.onReceiveMessage != null) {
			alert("appMgrIns.appReceiveMessage");
            appMgrIns.theObject.onReceiveMessage = appMgrIns.theObject.readApplicationMessageData();
        }
    };
		
	    
    appMgrIns.getMasterApp = function(){
		return appMgrIns.theObject.getMasterApp();
	};

    appMgrIns.getApplication = function(){
    	return appMgrIns.theObject.getApplication();     
    }; 

    appMgrIns.sendOfflineMessage = function(receiverProviderId, receiverAppId, messageId, message) {
        return appMgrIns.theObject.sendOfflineMessage(receiverProviderId, receiverAppId, messageId, message);        	
    };

    appMgrIns.readOfflineMessage = function(messageId) {
        return appMgrIns.theObject.readOfflineMessage(messageId);        	
    };

    appMgrIns.deleteOfflineMessage = function(messageId) {
        return appMgrIns.theObject.deleteOfflineMessage(messageId); 
    };
   
	/*
    this.getApplicationStateValues = function(){
        try {
            //var appManagerObj = getappManagerObj();
            appMgrIns.APPLICATION_STATE_ACTIVE_FOCUSSED = appMgrIns.theObject.APPLICATION_STATE_ACTIVE_FOCUSSED;
            appMgrIns.APPLICATION_STATE_ACTIVE_UNFOCUSSED = appMgrIns.theObject.APPLICATION_STATE_ACTIVE_UNFOCUSSED;
            appMgrIns.APPLICATION_STATE_HIDDEN = appMgrIns.theObject.APPLICATION_STATE_HIDDEN;
            appMgrIns.APPLICATION_STATE_STOPPED = appMgrIns.theObject.APPLICATION_STATE_STOPPED;
            
        } 
        catch (e) {
            //alert("Error in getApplicationStateValues function: " + e.message);
        }
    };
    this.getApplicationStateValues();
	*/
    return appMgrIns;
})();
