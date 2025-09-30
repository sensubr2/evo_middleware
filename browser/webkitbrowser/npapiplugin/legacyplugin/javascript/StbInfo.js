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

	PluginObject.getStbInfo = function() {
  		return PluginObject.theObject.getStbInfo();
	};

	return PluginObject;

}());

var StbInfo = (function(){
 	
	var StbInfoInstance = {};

	StbInfoInstance.theObject = Plugin.getStbInfo();
	
	StbInfoInstance.isHdBox = function() {
  		return StbInfoInstance.theObject.isHdBox();
	};

	StbInfoInstance.getActiveResolution = function() {
  		return StbInfoInstance.theObject.getActiveResolution();
	};

	StbInfoInstance.getStbIdentity = function() {
		return StbInfoInstance.theObject.getStbIdentity();
	};


	StbInfoInstance.getStbLang = function() {
		return StbInfoInstance.theObject.getStbLang();
	};


	try
	{
		if(StbInfoInstance.theObject == undefined)
		{
			alert("getStbInfo object undefined");
		}
	}

	catch(ex)
	{
		alert("Exception" + ex);
	}

	return StbInfoInstance;
}());
