/**
 * Provides a set of interfaces for tuning to DVB service.
 * @class This is a static class (implicit object) that provides interface for DVB service tuning requests and callbacks.
 * @constructor
 * @name ServiceSelection
 */
var ServiceSelection = (function(){

    var ServiceSelectionInstance = {};
    ServiceSelectionInstance.theObject = document.getElementById('ServiceSelectionInstance');
    try
    {
        if(ServiceSelectionInstance.theObject == undefined)
        {
            ServiceSelectionInstance.theObject    = document.createElement('object');
            ServiceSelectionInstance.theObject.id = '__$NDS$_ServiceSelection';
            ServiceSelectionInstance.theObject.setAttribute('type', 'application/NDS-JS-EXT-ServiceSelection');

            ServiceSelectionInstance.theObject.setAttribute('width', '0');
            ServiceSelectionInstance.theObject.setAttribute('height','0');
            ServiceSelectionInstance.theObject.setAttribute('onServiceSelection', 'ServiceSelection.defaultOnServiceSelection(event);');
            document.body.appendChild(ServiceSelectionInstance.theObject);
        }
    }
    catch(ex)
    {
        //TODO: Needs atleast a Debug print reporting failure
    }
      
   /**
    * A constant that indicates that the service is not selected (failure of tune request).
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_NOT_SELECTED
    * @value 0
    */   
    ServiceSelectionInstance.SERVICE_NOT_SELECTED = ServiceSelectionInstance.theObject.SERVICE_NOT_SELECTED;
      
   /**
    * A constant that indicates that the service is selected (successful tune request).
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_SELECTED
    * @value 1
    */   
    ServiceSelectionInstance.SERVICE_SELECTED = ServiceSelectionInstance.theObject.SERVICE_SELECTED;
      
   /**
    * A constant that indicates that the service is selected and it has an applicaion associated with it (successful tune request).
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_SELECTED_WITH_URL
    * @value 2
    */
    ServiceSelectionInstance.SERVICE_SELECTED_WITH_URL = ServiceSelectionInstance.theObject.SERVICE_SELECTED_WITH_URL;
      
   /**
    * A constant that indicates that the service is selected but due to timeout could not get the information about associated applicaion data.
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_SELECTED_URL_TIMEOUT
    * @value 3
    */
    ServiceSelectionInstance.SERVICE_SELECTED_URL_TIMEOUT = ServiceSelectionInstance.theObject.SERVICE_SELECTED_URL_TIMEOUT;
    
	/**
    * A constant that indicates that the signal is not present to STB this may be due to removal of cable or due to no stream.
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name NO_SIGNAL
    * @value 4
    */
    ServiceSelectionInstance.NO_SIGNAL = ServiceSelectionInstance.theObject.NO_SIGNAL;
    
	/**
    * A constant that indicates that the signal is locked and services are running.
    * @static
    * @constant
    * @memberOf ServiceSelection
    * @name SERVICE_RUNNING
    * @value 5
    */
    ServiceSelectionInstance.SERVICE_RUNNING = ServiceSelectionInstance.theObject.SERVICE_RUNNING;
    
	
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
	
	ServiceSelectionInstance.getDeliveryDescriptor = function(type){
        var disObj = undefined;
		
		if(type == ServiceSelectionInstance.DeliveryDescriptorType.CABLE)
		{
			disObj = new CableDescriptor();
		}
		else
		{
			disObj = undefined;
		}
		
		return disObj;
    };
	
	ServiceSelectionInstance.DeliveryDescriptorType = {"CABLE":1};
	DeliveryDescriptor = function(type)
	{
		this.type = type;
	};
	CableDescriptor = function()
	{
		this.frequency = undefined;
		this.symbolRate = undefined;
		this.modulation = undefined;
		this.FecInner   = undefined;
		this.FecOuter   = undefined;
	};
	CableDescriptor.prototype = new DeliveryDescriptor(ServiceSelectionInstance.DeliveryDescriptorType.CABLE);
	
	ServiceSelectionInstance.tuneByDelivery = function(disObj,serviceId){
		var ret = false;
        
		if(disObj.type == ServiceSelectionInstance.DeliveryDescriptorType.CABLE)
		{
			ret = ServiceSelectionInstance.theObject.tuneByDelivery(disObj.type, disObj.frequency, disObj.symbolRate,
				disObj.modulation, disObj.FecInner, disObj.FecOuter, serviceId);
		}
		else
		{
			//for future added delivery discriptor
		}
		return ret;
    };
   /**
    * Method to check whether the signal is locked or not 
    * 
    * @static
    * @function
    * @memberOf ServiceSelection
    * @name isSignalLocked
    * @return {Boolean} true if the signal is locked
    *                  false if the signal is not locked
    */
    ServiceSelectionInstance.isSignalLocked = function() {
        return ServiceSelectionInstance.theObject.isSignalLocked();
    };
   
   /**
    * The callback function for receiving tune status. An application needs to register their call-back function
    * with this class to receive the status of tuning request. 
    * 
    * @event
    * @memberOf ServiceSelection
    * @name onServiceSelection
    * @param {Integer} Indicates the status of the tune request. The values will one among the following -
    *                   <UL>
    *                       <LI>ServiceSelection.SERVICE_NOT_SELECTED</LI>
    *                       <LI>ServiceSelection.SERVICE_SELECTED</LI>
    *                       <LI>ServiceSelection.SERVICE_SELECTED_WITH_URL</LI>
    *                       <LI>ServiceSelection.SERVICE_SELECTED_URL_TIMEOUT</LI>
    *                   </UL>
    * @param startURL {String} The URL of the application present in the tuned service. In case if there is no service bound application, startURL will be null.
    * @return {Boolean} true indicates that the application is OK for the system to launch the new application found on the tuned service (if any). <br/>
    *                   false indicates that the application would like to continue to run and does not want the system to launch the new application (if any).
    */
    ServiceSelectionInstance.onServiceSelection = null;
    
       /**
     * The registerServiceStatusHandler is a static method of ServiceSelection class used to register
     * the Service Status Handler
     *
     * @static
     * @function
     * @memberOf ServiceSelection
     * @name registerServiceStatusHandler
     * @param handler - Handler Function for the Service Selection Status Notifications
     * @return {Integer} Status of registration
	 *					<table border='1' cellspacing='0' cellpadding='3'>
	 *						<tr><td>0</td><td>If success in registration </td></tr>
	 *						<tr><td>undefined</td> <td>If any error occur</td></tr>
	 *					</table>
     */
    ServiceSelectionInstance.registerServiceStatusHandler = function(handler)
    {
        ServiceSelectionInstance.onServiceSelection = handler;
        if (handler != null)
        {
           ServiceSelectionInstance.theObject.registerServiceStatusHandler(true);
        }
        else
        {
           ServiceSelectionInstance.theObject.registerServiceStatusHandler(false);
        }
    };
    
    /* default handler */ 
    ServiceSelectionInstance.defaultOnServiceSelection = function(event){
        
		
        if(ServiceSelectionInstance.onServiceSelection != null)
        {
            status = ServiceSelectionInstance.onServiceSelection(event.eventType, event.startURL);
			//Application has to send status as true if event not consumed
            ServiceSelectionInstance.theObject.eventConsumed(status);
        }
    };

	/* Audio/Video/Subtitle components */
	ServiceSelectionInstance.getComponents = function(compType){
		return ServiceSelectionInstance.theObject.getComponents(compType);
	};

	ServiceSelectionInstance.getCurrentActiveComponents = function(compType){
		return ServiceSelectionInstance.theObject.getCurrentActiveComponents(compType);
	};

	ServiceSelectionInstance.selectComponent = function(compID){
		return ServiceSelectionInstance.theObject.selectComponent(compID);
	};

	ServiceSelectionInstance.unselectComponent = function(compID){
		return ServiceSelectionInstance.theObject.unselectComponent(compID);
	};
		
    return ServiceSelectionInstance;
}());
