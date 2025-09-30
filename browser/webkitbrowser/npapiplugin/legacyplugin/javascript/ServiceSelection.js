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

	PluginObject.getServiceSelectionObject = function() {
  		return PluginObject.theObject.getServiceSelectionObject();
	};

	return PluginObject;

}());

var ServiceSelection = (function(){

	var ServiceSelectionInstance = {};

	ServiceSelectionInstance.theObject = Plugin.getServiceSelectionObject();

   /**
    * A constant that indicates that the service is not selected (failure of tune request).
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_NOT_SELECTED
    * @value 0
    */
    ServiceSelectionInstance.SERVICE_NOT_SELECTED = 0;
 
   /**
    * A constant that indicates that the service is selected (successful tune request).
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_SELECTED
    * @value 1
    */
    ServiceSelectionInstance.SERVICE_SELECTED = 1;

   /**
    * A constant that indicates that the service is selected and it has an applicaion associated with it (successful tune request).
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_SELECTED_WITH_URL
    * @value 2
    */
    ServiceSelectionInstance.SERVICE_SELECTED_WITH_URL = 2;

   /**
    * A constant that indicates that the service is selected but due to timeout could not get the information about associated applicaion data.
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_SELECTED_URL_TIMEOUT
    * @value 3
    */
    ServiceSelectionInstance.SERVICE_SELECTED_URL_TIMEOUT = 3;

	/**
    * A constant that indicates that the signal is not present to STB this may be due to removal of cable or due to no stream.
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name NO_SIGNAL
    * @value 4
    */
    ServiceSelectionInstance.NO_SIGNAL = 4;

	/**
    * A constant that indicates that the signal is locked and services are running.
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_RUNNING
    * @value 5
    */
    ServiceSelectionInstance.SERVICE_RUNNING = 5;


   /**
    * Method for issueing a DVB service tune request.
    * Tune is an asynchronous request and hence the application is expected to
    * register its handler for receiving the status callback.
    * The application shall wait for the completion of a tune request before initiating a new request.
    *
    * @static
    * @function
    * @memberOf ServiceSelection
    * @name tune
    * @param dvbURL   {String} The DVB URL of target service.
    *                          The DVB URL should be formated as
    *                          protocol://network_id.trasnport_stream_id.service_id[.component_tag_1 & component_tag_2]
    *                          protocol: dvb<br/>
    *                          As of now maximum of two component tag is supported.<br/>
    *                          Example: <br/>
    *                          1.  dvb url with service id 1001 and network id 161 is "dvb://A1.0.3E9"<br/>
    *                          2.  dvb url with service id 1001 and network id 161 with two component tag 6 & 45 is "dvb://A1.0.3E9.6&45"
    * @param timeout   {Integer} The timeout for the tune request to complete.
    * @return {Boolean} true if the tune request is successfully issued.
    *                   In case of failure, returns false.
    * @see ServiceSelection#onServiceSelection
    */
    ServiceSelectionInstance.tune = function(dvbURL, timeout){
        return ServiceSelectionInstance.theObject.tune(dvbURL,timeout);
    };

	ServiceSelectionInstance.registerServiceStatusHandler =function(eventHandler){
  		return ServiceSelectionInstance.theObject.registerServiceStatusHandler = eventHandler;
	}
	
	return ServiceSelectionInstance;

}());
