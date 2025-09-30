/**
 * Provides a set of interfaces for accesing the service and event information
 * @class This is a static class (implicit object) that provides interface for service & event related informations.
 * @constructor
 * @name ServiceEnquiry
 */

var ServiceEnquiry = (function(){
    var ServiceEnquiryInstance = {};
    ServiceEnquiryInstance.theObject = document.getElementById('ServiceEnquiryInstance');
    try
    {
        if(ServiceEnquiryInstance.theObject == null)
        {
            ServiceEnquiryInstance.theObject    = document.createElement('object');
            ServiceEnquiryInstance.theObject.id = '__$NDS$_ServiceEnquiry';
            ServiceEnquiryInstance.theObject.setAttribute('type', 'application/NDS-JS-EXT-ServiceEnquiry');

            ServiceEnquiryInstance.theObject.setAttribute('width', '0');
            ServiceEnquiryInstance.theObject.setAttribute('height','0');
            document.body.appendChild(ServiceEnquiryInstance.theObject);
        }
    }
    catch(ex)
    {
        //TODO: Needs atleast a Debug print reporting failure
    }
	
	/**
    * A constant that gives the type for all NDS type.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_NDS_ALL_TYPES 
    * @value 0
    */
	ServiceEnquiryInstance.SRVC_TYPE_NDS_ALL_TYPES = ServiceEnquiryInstance.theObject.SRVC_TYPE_NDS_ALL_TYPES;

	/**
    * A constant that gives the type for Digital TV.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_DIGITAL_TV
    * @value 1
    */
	ServiceEnquiryInstance.SRVC_TYPE_DIGITAL_TV = ServiceEnquiryInstance.theObject.SRVC_TYPE_DIGITAL_TV;

	/**
    * A constant that gives the type for Digital Radio.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_DIGITAL_RADIO 
    * @value 2
    */
	ServiceEnquiryInstance.SRVC_TYPE_DIGITAL_RADIO = ServiceEnquiryInstance.theObject.SRVC_TYPE_DIGITAL_RADIO;

	/**
    * A constant that gives the type for Teletext.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_TELETEXT 
    * @value 3
    */
	ServiceEnquiryInstance.SRVC_TYPE_TELETEXT = ServiceEnquiryInstance.theObject.SRVC_TYPE_TELETEXT;

	/**
    * A constant that gives the type for NVOD reference.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_NVOD_REFERENCE 
    * @value 4
    */
	ServiceEnquiryInstance.SRVC_TYPE_NVOD_REFERENCE = ServiceEnquiryInstance.theObject.SRVC_TYPE_NVOD_REFERENCE;

	/**
    * A constant that gives the type for NVOD time shift.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_NVOD_TIME_SHIFT 
    * @value 5
    */
	ServiceEnquiryInstance.SRVC_TYPE_NVOD_TIME_SHIFT = ServiceEnquiryInstance.theObject.SRVC_TYPE_NVOD_TIME_SHIFT;

	/**
    * A constant that gives the type for mosaic.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_MOSAIC 
    * @value 6
    */
	ServiceEnquiryInstance.SRVC_TYPE_MOSAIC = ServiceEnquiryInstance.theObject.SRVC_TYPE_MOSAIC;

	/**
    * A constant that gives the type for PAL.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_PAL_CODED 
    * @value 7
    */
	ServiceEnquiryInstance.SRVC_TYPE_PAL_CODED = ServiceEnquiryInstance.theObject.SRVC_TYPE_PAL_CODED;

	/**
    * A constant that gives the type for SECAM.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_SECAM_CODED 
    * @value 8
    */
	ServiceEnquiryInstance.SRVC_TYPE_SECAM_CODED = ServiceEnquiryInstance.theObject.SRVC_TYPE_SECAM_CODED;

	/**
    * A constant that gives the type for D D2 MAC code.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_D_D2_MAC_CODED 
    * @value 9
    */
	ServiceEnquiryInstance.SRVC_TYPE_D_D2_MAC_CODED = ServiceEnquiryInstance.theObject.SRVC_TYPE_D_D2_MAC_CODED;

	/**
    * A constant that gives the type for FM radio.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_FM_RADIO 
    * @value 10
    */
	ServiceEnquiryInstance.SRVC_TYPE_FM_RADIO = ServiceEnquiryInstance.theObject.SRVC_TYPE_FM_RADIO;

	/**
    * A constant that gives the type for NTSC code.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_NTSC_CODED 
    * @value 11
    */
	ServiceEnquiryInstance.SRVC_TYPE_NTSC_CODED = ServiceEnquiryInstance.theObject.SRVC_TYPE_NTSC_CODED;

	/**
    * A constant that gives the type for data broadcast.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_DATA_BROADCAST 
    * @value 12
    */
	ServiceEnquiryInstance.SRVC_TYPE_DATA_BROADCAST = ServiceEnquiryInstance.theObject.SRVC_TYPE_DATA_BROADCAST;

	/**
    * A constant that gives the type for pure interactive.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name SRVC_TYPE_PURE_INTERACTIVE 
    * @value 130
    */
	ServiceEnquiryInstance.SRVC_TYPE_PURE_INTERACTIVE = ServiceEnquiryInstance.theObject.SRVC_TYPE_PURE_INTERACTIVE;

	/**
    * A constant that gives the type for CT_VIDEO.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name CT_VIDEO 
    * @value 0
    */
	ServiceEnquiryInstance.CT_VIDEO = ServiceEnquiryInstance.theObject.CT_VIDEO;

	/**
    * A constant that gives the type for CT_AUDIO.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name CT_AUDIO 
    * @value 2
    */
	ServiceEnquiryInstance.CT_AUDIO = ServiceEnquiryInstance.theObject.CT_AUDIO;

	/**
    * A constant that gives the type for CT_DATA.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name CT_DATA 
    * @value 3
    */
	ServiceEnquiryInstance.CT_DATA = ServiceEnquiryInstance.theObject.CT_DATA;

	/**
    * A constant that gives the type for CT_SUBTITLES.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name CT_SUBTITLES 
    * @value 4
    */
	ServiceEnquiryInstance.CT_SUBTITLES = ServiceEnquiryInstance.theObject.CT_SUBTITLES;

	/**
    * A constant that gives the type for CT_TELETEXT.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name CT_TELETEXT 
    * @value 5
    */
	ServiceEnquiryInstance.CT_TELETEXT = ServiceEnquiryInstance.theObject.CT_TELETEXT;

	/**
    * A constant that gives the type for CT_DSMCC.
    * @static
    * @constant
    * @memberOf ServiceEnquiry
    * @name CT_DSMCC 
    * @value 6
    */
	ServiceEnquiryInstance.CT_DSMCC = ServiceEnquiryInstance.theObject.CT_DSMCC;

	/**
    * Method to get the get the ServiceInformation object. 
    * 
    * @static
    * @function
    * @memberOf ServiceEnquiry
    * @name getCurrentServiceInformation
    * @class getCurrentServiceInformation
    * @return {object} 		Service information object.
       
    
        *      <p><u>Usage:</u></p>
        *      <pre>
        *      var lastViewedServiceUrl = null;
        *      function init()
        *      {
        *           if (ServiceEnquiry)
        *           {
        *               var serv = ServiceEnquiry.getCurrentServiceInformation();
        *               if (serv)
        *               {        
        *                   lastViewedServiceUrl = serv.url;
        *               }    
        *           }
        *      }
        *      </pre>
        */
    


	ServiceEnquiryInstance.getCurrentServiceInformation = function(){
		var ServiceInformationInstance;
		var ServiceInformationObject = ServiceEnquiryInstance.theObject.getCurrentServiceInformation();

		if (ServiceInformationObject != undefined)
    		{
    			ServiceInformationInstance = {};
			ServiceInformationInstance.theObject = ServiceInformationObject;
				
			/**
		    * A property that gives name of the service for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name serviceName 
		    */   
			ServiceInformationInstance.serviceName = ServiceInformationObject.serviceName;
			/**
		    * A property that gives name of the service provider for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name provider 
		    */
			ServiceInformationInstance.provider = ServiceInformationObject.provider;
			/**
		    * A property that gives type of the service for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name type 
		    */			
			ServiceInformationInstance.type = ServiceInformationObject.type;
			/**
		    * A property that gives EITPF Flag of the service for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name eitPfFlag 
		    */				
			ServiceInformationInstance.eitPfFlag = ServiceInformationObject.eitPfFlag;
			/**
		    * A property that gives EITSCH Flag of the service for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name eitSchFlag 
		    */							
			ServiceInformationInstance.eitSchFlag = ServiceInformationObject.eitSchFlag;
			/**
		    * A property that gives free CA Mode of the service for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name freeCAMode 
		    */				
			ServiceInformationInstance.freeCAMode = ServiceInformationObject.freeCAMode;
			/**
		    * A property that gives URL of the service for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name url 
		    */				
			ServiceInformationInstance.url = ServiceInformationObject.url;
			/**
		    * A property that gives pseudo channel number of the service for which the object has created.
		    * @static
		    * @property
		    * @memberOf ServiceEnquiry.getCurrentServiceInformation
		    * @name pseudoChannel 
		    */		

           
			ServiceInformationInstance.pseudoChannel = ServiceInformationObject.pseudoChannel;
			
            /**
		    * Method to get the get the EventInformation object. 
		    * 
		    * @static
		    * @function 
                      * @name getEventInformation
                      * @class getEventInformation                      
		    * @memberOf ServiceEnquiry
			*
			* @param {Boolean} 		next:
			*							true - creates the event object of next event
			*							false - creates the object for current event
			*
		    * @return {Object} 		The Event information object.
            
                          *      <p><u>Usage:</u></p>
                          *      <pre>
                          *     function getCurrentEventName()
                          *     {
                          *         var evtName = null;
                          *         if (ServiceEnquiry)
                          *         {
                          *             var serv = ServiceEnquiry.getCurrentServiceInformation();
                          *             if (serv)
                          *            {
                          *                 var evt = serv. getEventInformation(false);
                          *                 if (evt)
                          *                 {
                          *                     evtName = evt.name;
                          *                 }
                          *             }
                          *         }
                          *       return evtName;
                          *  }
                          *      </pre>
                          */

			ServiceInformationInstance.getEventInformation = function(next){
					var ServiceEventInstance;
					/* This will be implemented by passing URL and next for schedule info in future */
					var ServiceEventObject = ServiceInformationObject.getEventInformation(next);

					if (ServiceEventObject != undefined)
					{
						ServiceEventInstance = {};
						ServiceEventInstance.theObject = ServiceEventObject;
						
						/**
					    * A property that gives name of the event for which the object is created.
					    * @static
					    * @property
					    * @memberOf ServiceEnquiry.getEventInformation
					    * @name name 
					    */			
						ServiceEventInstance.name 		= ServiceEventObject.name;
						/**
					    * A property that gives Date object for the event for which the object is created.
					    * @static
					    * @property
					    * @memberOf ServiceEnquiry.getEventInformation
					    * @name date
					    */			
					    
						ServiceEventInstance.date 		= new Date(ServiceEventObject.startTime * 1000);
						/**
					    * A property that gives duration of the event for which the object is created.
					    * @static
					    * @property
					    * @memberOf ServiceEnquiry.getEventInformation
					    * @name duration 
					    */							
						ServiceEventInstance.duration	= ServiceEventObject.duration;
						/**
					    * A property that gives id of the event for which the object is created
					    * @static
					    * @property
					    * @memberOf ServiceEnquiry.getEventInformation
					    * @name id 
					    */							
						ServiceEventInstance.id 		= ServiceEventObject.id;
						/**
					    * A property that gives genre of the event for which the object is created
					    * @static
					    * @property
					    * @memberOf ServiceEnquiry.getEventInformation
					    * @name genre 
					    */							
						ServiceEventInstance.genre 		= ServiceEventObject.genre;
						/**
					    * A property that gives content of the event for which the object is created
					    * @static
					    * @property
					    * @memberOf ServiceEnquiry.getEventInformation
					    * @name content
					    */							
						ServiceEventInstance.content 	= ServiceEventObject.content;
						/**
					    * A property that gives rating of the event for which the object is created
					    * @static
					    * @property
					    * @memberOf ServiceEnquiry.getEventInformation
					    * @name rating 
					    */							
						ServiceEventInstance.rating 	= ServiceEventObject.rating;
					}
					return ServiceEventInstance;
			};
		}
		return ServiceInformationInstance;
	};

  /**
    * Method to get the status of the currently tuned service. 
    * 
    * @static
    * @function
    * @memberOf ServiceEnquiry
    * @name getServiceStatus
    *
    * @return {Int} 		0 - service is running
    *						1 - at start up or waiting for signal lock or waiting for service information.  
    *                   	-1 - Service not selected or Service unavailable or signal lock is not happened. 	
    */

	ServiceEnquiryInstance.getServiceStatus = function(){
		return ServiceEnquiryInstance.theObject.getServiceStatus();
		};
		
	return ServiceEnquiryInstance;
	
}());