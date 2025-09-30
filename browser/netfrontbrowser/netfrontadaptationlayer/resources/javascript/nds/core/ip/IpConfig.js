/**
 * Provides interfaces for IP related query and configurations.
 * @name IpConfig
 * @class This is a static class (implicit object) that provides interfaces to perform IP related query and configurations.
 *              <p><u>Sample Code:</u></p>
 *              
 *              <pre>
 *                  function appPingVODPortal()
 *                    {
 *                        
 *                        //Registering for ping request status
 *                        IpConfig.onPingStatus = AppPingStatusHandler;
 *                        IpConfig.ping("10.201.78.123", 3, 10); //max_retry of 3 times to attempt if failure occurs and timeout of 10 milliseconds to complete the ping request.
 *                    }
 *                    
 *                    function AppPingStatusHandler(pingId , pingStatus)
 *                    {
 *                        //pingId     :The handle of the PING request for which the status event is provided.
 *                        if(pingStatus == true)
 *                        {
 *                            //PING request was successfully completed, can continue to server requests ...
 *                        }
 *                        else
 *                        {
 *                            //PING request failed, cannot proceed with server requests ...
 *                        } 
 *                        return true;
 *                    }
 *                    
 *                    function appSetSRMServerAddress()
 *                    {
 *                        var SRMServerIP = "10.0.0.11";
 *                        var ret = IpConfig.setServerAddress(IpConfig.SERVER_TYPE_SRM, SRMServerIP);
 *                        if(ret == true)
 *                        {
 *                            //server address successfully set.
 *                        }
 *                        else
 *                        {
 *                            //unable to set server address.
 *                        }
 *                    }
 *                       
 *              </pre>
 */
 
 
 
 
var IpConfig = (function(){

	var IpConfigInstance = {};

	IpConfigInstance.theObject = document.getElementById('IpConfigInstance');
	try
	{
        if(IpConfigInstance.theObject == undefined)
        {
            IpConfigInstance.theObject    = document.createElement('object');
            IpConfigInstance.theObject.id = 'IpConfigInstance';
            IpConfigInstance.theObject.setAttribute('type','application/NDS-JS-EXT-IPConfig');

            IpConfigInstance.theObject.setAttribute('width','0');
            IpConfigInstance.theObject.setAttribute('height','0');
            IpConfigInstance.theObject.setAttribute('onPingStatus', 'IpConfig.defaultOnPingStatus();');
            IpConfigInstance.theObject.setAttribute('onNetworkStatus', 'IpConfig.defaultOnNetworkStatus();');
	    IpConfigInstance.theObject.setAttribute('onNameResolved', 'IpConfig.defaultOnNameResolved();');
			
            document.body.appendChild(IpConfigInstance.theObject);
        }
	}catch(ex)
	{
	   alert("IpConfig Object Creation Exception : " + ex.message);
	}






	/*Server Type, Currently only SRM server is supported */
   /**
	* The constant to identify the server type as SRM.
	* @constant
	* @memberOf IpConfig
	* @name SERVER_TYPE_SRM
	*/

	IpConfigInstance.SERVER_TYPE_SRM = IpConfigInstance.theObject.SERVER_TYPE_SRM;

     /* Comm Link Status */
   /**
    * A constant that gives the IP Network Link status for the type Network is in Not Connected state
    * @static
    * @constant
    * @memberOf IpConfig
    * @name LINK_NOT_CONNECTED 
    * @value 0
    */
	IpConfigInstance.LINK_NOT_CONNECTED = IpConfigInstance.theObject.LINK_NOT_CONNECTED;
   /**
    * A constant that gives the IP Network Link status for the type Network is in Connected state
    * @static
    * @constant
    * @memberOf IpConfig
    * @name LINK_CONNECTED 
    * @value 1
    */
	IpConfigInstance.LINK_CONNECTED = IpConfigInstance.theObject.LINK_CONNECTED;
   /**
    * A constant that gives the IP Network Link status for the type Network is in Error state
    * @static
    * @constant
    * @memberOf IpConfig
    * @name LINK_ERROR 
    * @value 2
    */
	IpConfigInstance.LINK_ERROR = IpConfigInstance.theObject.LINK_ERROR;

    
	/* IP status */
    
   /**
    * A constant that gives the IP status for the type IP is in unknown state
    * @static
    * @constant
    * @memberOf IpConfig
    * @name IP_UNKNOWN 
    * @value 0
    */
	IpConfigInstance.IP_UNKNOWN = IpConfigInstance.theObject.IP_UNKNOWN;
   /**
    * A constant that gives the IP status for the type IP is in acquiring state
    * @static
    * @constant
    * @memberOf IpConfig
    * @name IP_ACQUIRING 
    * @value 1
    */
	IpConfigInstance.IP_ACQUIRING = IpConfigInstance.theObject.IP_ACQUIRING;
    /**
     * A constant that gives the IP status for the type IP is in success (acquired) state
     * @static
     * @constant
     * @memberOf IpConfig
     * @name IP_SUCCESS 
     * @value 2
     */
    IpConfigInstance.IP_SUCCESS = IpConfigInstance.theObject.IP_SUCCESS;
   /**
    * A constant that gives the IP status for the type IP is in failed (not acquired) state
    * @static
    * @constant
    * @memberOf IpConfig
    * @name IP_FAILED 
    * @value 3
    */
	IpConfigInstance.IP_FAILED = IpConfigInstance.theObject.IP_FAILED;
   /**
    * A constant that gives the IP status for the type IP is in error (not acquired) state
    * @static
    * @constant
    * @memberOf IpConfig
    * @name IP_ERROR 
    * @value 4
    */
    IpConfigInstance.IP_ERROR = IpConfigInstance.theObject.IP_ERROR;


    /**
     * The callback function for receiving PING status.  
     * Application shall assign a JavaScript function as a handler for receiving PING status.
     * 
     * @event
     * @memberOf IpConfig
     * @name onPingStatus
     * @param pingId {Integer} The handle of the PING request for which the status event is provided.
     * @param status {Boolean} true, if the PING request was successfully completed.  In case of failure the status would be false.
     */
    IpConfigInstance.onPingStatus = null;
   /**
    * The event handler for receiving IP network status. An application 
    * needs to register their call-back function with this class to receive 
    * callback if there is any change in the  IP Network Status. 
    * 
    * @event
    * @memberOf IpConfig
    * @name onNetworkStatus
    * @param {Integer} Indicates the status of current IP Network state. 
    *        The values will one among the following -
    *                   <UL>
    *                       <LI>IpConfig.LINK_NOT_CONNECTED</LI>
    *                       <LI>IpConfig.LINK_CONNECTED</LI>
    *                       <LI>IpConfig.LINK_ERROR</LI>
    *                   </UL>
    */
    IpConfigInstance.onNetworkStatus = null;
	
    /**
     * The callback function for receiving get host name status.  
     * Application shall assign a JavaScript function as a handler for receiving get host name status.
     * 
     * @event
     * @memberOf IpConfig
     * @name onNameResolved
     * @param status {Integer} status of request.
     * @param status {String} if success  a valid IP address, undefined otherwise  
     */
    IpConfigInstance.onNameResolved  = null;


    /*return Type*/
   /**
	* The constant to indicate  status is OK.
	* @constant
	* @memberOf IpConfig
	* @name OK
	*/
    IpConfigInstance.OK     	 = 0;
	
   /**
	* The constant to indicate  status is NOT_OK.
	* @constant
	* @memberOf IpConfig
	* @name NOT_OK
	*/
    IpConfigInstance.NOT_OK 	 = !IpConfigInstance.OK;
	
   /**
	* The constant to indicate status PING_FAILED.
	* @constant
	* @memberOf IpConfig
	* @name PING_FAILED
	*/    
    IpConfigInstance.PING_FAILED = 0;
	
   /**
	* The constant to indicate status get host by name request is time out.
	* @constant
	* @memberOf IpConfig
	* @name NAME_RESOLVED_REQUEST_TIME_OUT
	*/  
    IpConfigInstance.NAME_RESOLVED_REQUEST_TIME_OUT = -1;
	
   /**
	* The constant to indicate status dns server is not reachable.
	* @constant
	* @memberOf IpConfig
	* @name NAME_RESOLVED_REQUEST_TIME_OUT
	*/  
    IpConfigInstance.NAME_RESOLVED_SERVER_NOT_REACHABLE = -2;
	
   /**
	* The constant to indicate status get host by name request is end up with error unknown.
	* @constant
	* @memberOf IpConfig
	* @name NAME_RESOLVED_UNKNOWN_ERROR
	*/  
    IpConfigInstance.NAME_RESOLVED_UNKNOWN_ERROR = -3;
    /**
     * The getHostByName is a static method that allows  to request do name resolove.
     *
     * @static
     * @function
     * @memberOf IpConfig
     * @name getHostByName
     * @param hostName {String} name to be resolved.
     * @return  {Boolean} true, if the  request is successful, otherwise returns false.
     */
	IpConfigInstance.getHostByName = function(hostName, ignore){
	    var ret = false;
		if( hostName != undefined &&  hostName != null)
		{
			if(IpConfigInstance.theObject != undefined)
			{
				ret = IpConfigInstance.theObject.getHostByName(hostName, ignore);
			}
		}
		return ret;
	};
    
    /**
     * The registerPingStatusHandler is a static method of IpConfig class used to register
     * the Ping Status Handler 
     *
     * @static
     * @function
     * @memberOf IpConfig
     * @name registerPingStatusHandler
     * @param handler - Handler Function for the Ping Status Notifications
     * @return {Integer} Status of registration
	 *					<table border='1' cellspacing='0' cellpadding='3'>
	 *						<tr><td>0</td><td>If success in registration </td></tr>
	 *						<tr><td>undefined</td> <td>If any error occur</td></tr>
	 *					</table>
     */
    IpConfigInstance.registerPingStatusHandler = function(handler)
    {
        IpConfigInstance.onPingStatus = handler;
        if (handler != null)
        {
           IpConfigInstance.theObject.registerPingStatusHandler(true);
        }
        else
        {
           IpConfigInstance.theObject.registerPingStatusHandler(false);
        }
    };
    
    /**
     * The registerNetworkStatusHandler is a static method of IpConfig class used to register
     * the Network Status Handler 
     *
     * @static
     * @function
     * @memberOf IpConfig
     * @name registerNetworkStatusHandler
     * @param handler - Handler Function for the Network Status Notifications
     * @return {Integer} Status of registration
	 *					<table border='1' cellspacing='0' cellpadding='3'>
	 *						<tr><td>0</td><td>If success in registration </td></tr>
	 *						<tr><td>undefined</td> <td>If any error occur</td></tr>
	 *					</table>
     */
    IpConfigInstance.registerNetworkStatusHandler = function(handler)
    {
        IpConfigInstance.onNetworkStatus = handler;
        if (handler != null)
        {
           IpConfigInstance.theObject.registerNetworkStatusHandler(true);
        }
        else
        {
           IpConfigInstance.theObject.registerNetworkStatusHandler(false);
        }
    };
    
    /**
     * The registerNameResolveHandler is a static method of IpConfig class used to register
     * the DNS Status Handler 
     *
     * @static
     * @function
     * @memberOf IpConfig
     * @name registerNameResolveHandler
     * @param handler - Handler Function for the DNS Status Notifications
     * @return {Integer} Status of registration
	 *					<table border='1' cellspacing='0' cellpadding='3'>
	 *						<tr><td>0</td><td>If success in registration </td></tr>
	 *						<tr><td>undefined</td> <td>If any error occur</td></tr>
	 *					</table>
     */
    IpConfigInstance.registerNameResolveHandler = function(handler)
    {
        IpConfigInstance.onNameResolved = handler;
        if (handler != null)
        {
           IpConfigInstance.theObject.registerNameResolveHandler(true);
        }
        else
        {
           IpConfigInstance.theObject.registerNameResolveHandler(false);
        }
    };
    
    /**
     * The setServerAddress is a static method that allows to set the IP address of a (functionally) specified server.
     *
     * @static
     * @function
     * @memberOf IpConfig
     * @name setServerAddress
     * @param server_type {Integer} Supports only SERVER_TYPE_SRM.
     * @param inetAddress {String} String representing the IP address optionally with a port number. 
     *                             The address should be formatted as "&lt;IP&gt;[:&lt;port_no&gt;]".
     *                             If port number is not specified the default will be assumed.
     *                             Example: setServerAddress(IPConfig.SERVER_TYPE_SRM, "10.100.99.99:8080");
     * @return  {Boolean} true, if the server address is successfully set, otherwise returns false.
     */
	IpConfigInstance.setServerAddress = function(server_type, inetAddress){
	var ret = IpConfigInstance.NOT_OK;
	if(IpConfigInstance.theObject != undefined)
	{
		if(server_type != IpConfigInstance.SERVER_TYPE_SRM || inetAddress == null)
		{
			alert("setServerAddress: wrong argument");
		}
		else
		{
			ret = IpConfigInstance.theObject.setServerAddress(server_type,inetAddress);
		}
	}
	else
	{
	 alert("IPConfig Object Not Yet Created ");
	}

	return ret;

	};


    /**
     * This is a static method for issueing PING requests. 
     * Ping is an asynchronous request and hence the application is expected to remember 
     * the request handle and register for receiving the status callback.
     * 
     * @static
     * @function
     * @memberOf IpConfig
     * @name ping
     * @param host_address  {String} The IP address of the host server.
     * @param max_retry  {Integer} The max number of retries to be attempted in case of failures.
     * @param timeout   {Integer} The timeout for the PING request to complete.
     * @return {Integer} The PING handle if the ping request is successfully issued (> Zero).  
     *                   In case of failure returns 0.
     * @see IpConfig#onPingStatus 
     */
	IpConfigInstance.ping = function(host_address, max_retry, timeout)
	{
		var ret = IpConfigInstance.PING_FAILED;
		if(IpConfigInstance.theObject != undefined)
		{
			 if(host_address == null || max_retry<=0 || timeout <=0)
			 {
				alert("setServerAddress: wrong argument");
			 }
			 else
			 {
				ret = IpConfigInstance.theObject.ping(host_address, max_retry, timeout);
			 }
		}
		else
		{
			alert("IPConfig Object Not Yet Created ");
		}

		return ret;

	};
    
   /**
    * Method to get the IP status. Application can query this any time to know
    * IP status of the STB. Application can use this method in accordance with 
    * getNetworkStatus() and if the netowork status is LINK_CONNECTED. 
    * 
    * @static
    * @function
    * @memberOf IpConfig
    * @name getIPStatus
    * @return {Integer} Returns the status of the IP in STB. Following are the
    *         possible return value:
    *                   <UL>
    *                       <LI>IpConfig.IP_UNKNOWN</LI>
    *                       <LI>IpConfig.IP_ACQUIRING</LI>
    *                       <LI>IpConfig.IP_SUCCESS</LI>
    *                       <LI>IpConfig.IP_FAILED</LI>
    *                       <LI>IpConfig.IP_ERROR</LI>
    *                   </UL>
    */
    IpConfigInstance.getIPStatus = function()
    {
        var ret;
         if(IpConfigInstance.theObject != undefined)
        {
            ret = IpConfigInstance.theObject.getIPStatus();
        }
        else
        {
            alert("IPConfig Object Not Yet Created ");
        }
        return ret;
    };
	
    /**
     * Method to get the IP Address of the STB. Address will be returned in the
     * string format.
     * 
     * @static
     * @function
     * @memberOf IpConfig
     * @name getSTBIPAddress
     * @return {String} Returns the IP address of the STB
     */
	IpConfigInstance.getSTBIPAddress = function()
    {
        var ret;
        if(IpConfigInstance.theObject != undefined)
        {
            ret = IpConfigInstance.theObject.getSTBIPAddress();
        }
        else
        {
            alert("IPConfig Object Not Yet Created ");
        }
        return ret;
    };
	
    /**
     * Method to get the DNS IP Address. Address will be returned in the 
     * string format. Multipe DNS IP address will be returned via this method.
     * Each IP address will be returned with comma separated string.
     * 
     * @static
     * @function
     * @memberOf IpConfig
     * @name getDNSIPAddress
     * @return {String} Returns the DNS IP address 
     */

	IpConfigInstance.getDNSIPAddress = function()
    {
        var ret;
        if(IpConfigInstance.theObject != undefined)
        {
            ret = IpConfigInstance.theObject.getDNSIPAddress();
        }
        else
        {
            alert("IPConfig Object Not Yet Created ");
        }
        return ret;
    };
    
    /**
     * Method to know if dhcp is enable
     * 
     * @static
     * @function
     * @memberOf IpConfig
     * @name isDHCPEnable
     * @return {booean} Returns true if enable, false otherwise 
     */
    IpConfigInstance.isDHCPEnable = function()
    {
        var ret = false;
        if(IpConfigInstance.theObject != undefined)
        {
            ret = IpConfigInstance.theObject.isDHCPEnable();
        }
        else
        {
            alert("IPConfig Object Not Yet Created ");
        }
        return ret;
    };
    
   /**
    * Method to get the Network status on STB. Application can query this any 
    * time to know the network status of the STB. LINK_CONNECTED value specifies
    * that the STB is connected to Network and application can proceed for 
    * further process.
    * 
    * @static
    * @function
    * @memberOf IpConfig
    * @name getNetworkStatus
    * @return {Integer} Returns the status of the Network in STB. Following are 
    *         the possible return value:
    *                   <UL>
    *                       <LI>IpConfig.LINK_NOT_CONNECTED</LI>
    *                       <LI>IpConfig.LINK_CONNECTED</LI>
    *                       <LI>IpConfig.LINK_ERROR</LI>
    *                   </UL>
    */
    IpConfigInstance.getNetworkStatus = function()
    {
        var ret;
         if(IpConfigInstance.theObject != undefined)
        {
            ret = IpConfigInstance.theObject.getNetworkStatus();
        }
        else
        {
            alert("IPConfig Object Not Yet Created ");
        }
        return ret;
    };
    
    /*
     * iApp should not use defaultOnPingStatus. This is internaly used for user script.
     */
	IpConfigInstance.defaultOnPingStatus = function(){
	     if(IpConfigInstance.theObject != undefined)
	     {
		if(IpConfigInstance.onPingStatus != null)
		{
		   var pingId     = IpConfigInstance.theObject.getPingID();
		   var pingStatus = IpConfigInstance.theObject.getPingStatus(pingId);
		   var ret        = IpConfigInstance.onPingStatus(pingId,pingStatus);
		   
		   /*
		    *  set return type of listner to plugin i.e. event is consumed or not
		    *  IpConfigInstance.theObject.setCallBackReturnValue(ret);
		    */
		}
	     }
	};
    
    /*
     * iApp should not use defaultOnNetworkStatus. This is internaly used for user script.
     */
    IpConfigInstance.defaultOnNetworkStatus = function(){
	     if(IpConfigInstance.theObject != undefined)
	    {
            if(IpConfigInstance.onNetworkStatus != null)
            {
               var networkStatus = IpConfigInstance.theObject.getNetworkStatus();
               alert("defaultOnNetworkStatus " + networkStatus);
               var ret = IpConfigInstance.onNetworkStatus(networkStatus);
               /*
                *  set return type of listner to plugin i.e. event is consumed or not
                *  IpConfigInstance.theObject.setCallBackReturnValue(ret);
                */
            }
	    }
	};
    
    /*
     * iApp should not use defaultOnNameResolved. This is internaly used for user script.
     */
    IpConfigInstance.defaultOnNameResolved = function(){
	    if(IpConfigInstance.theObject != undefined)
	    {
			if(IpConfigInstance.onNameResolved != null)
			{
				var IpAddress = IpConfigInstance.theObject.getHostAddress();
				var status    = IpConfigInstance.theObject.getHostAddressStatus();
				IpConfigInstance.onNameResolved(status, IpAddress);
			}
	    }
	};

return IpConfigInstance;

}()); /*end of IpConfig class*/

