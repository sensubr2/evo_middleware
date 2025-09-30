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

	PluginObject.getCaInfo = function() {
	    return PluginObject.theObject.getCaInfo();
	};

	return PluginObject;

}());

var CaInfo = (function(){

    var CaInfoInstance = {};


    CaInfoInstance.theObject = Plugin.getCaInfo();


   /**
    * A constant to indicates that card status is card removed.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_REMOVED
    *
    */
    CaInfoInstance.CARD_REMOVED       = 0;

   /**
    * A constant to indicates that card status is card insterted.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_INSERTED
    *
    */
     CaInfoInstance.CARD_INSERTED      = 6;

   /**
    * A constant to indicates that card status is card ready.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_READY
    *
    */
   CaInfoInstance.CARD_READY         = 1;

   /**
    * A constant to indicates that card status is card failure.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_FAILURE
    *
    */
   CaInfoInstance.CARD_FAILURE       = 2;

   /**
    * A constant to indicates that card status is card invalid.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_INVALID
    *
    */
    CaInfoInstance.CARD_INVALID       = 3;

   /**
    * A constant to indicates that card status is card close.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_CLOSED
    *
    */
   CaInfoInstance.CARD_CLOSED        = 4;

   /**
    * A constant to indicates that card status is card in transition.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_IN_TRANSITION
    *
    */
   CaInfoInstance.CARD_IN_TRANSITION = 5;

   /**
    * A constant to indicates that card status is card error unkonwn.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_ERROR_UNKNOWN
    *
    */
   CaInfoInstance.CARD_ERROR_UNKNOWN = 7;

	    /**
     * The getCardStatus is a method of CaInfo class used to query the card status.
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name getCardStatus
     * @return  {String} provides the physical status of the smart card.
     */
    CaInfoInstance.getCardStatus = function()
    {
        return CaInfoInstance.theObject.getCardStatus();
    };

    CaInfoInstance.getSmartCardID = function()
    {
        return CaInfoInstance.theObject.getSmartCardID();
    };

	CaInfoInstance.getCardCheckDigit = function()
    {
        return CaInfoInstance.theObject.getCardCheckDigit();
    };

	CaInfoInstance.getParentalRating = function()
    {
        return CaInfoInstance.theObject.getParentalRating();
    };

	CaInfoInstance.getCurrentCAStatus = function()
    {
        return CaInfoInstance.theObject.getCurrentCAStatus();
    };

	CaInfoInstance.getRegionBitStatus = function(bitPos)
    {
        return CaInfoInstance.theObject.getRegionBitStatus(bitPos);
    };

	CaInfoInstance.registerCaStatusHandler = function(handler)
    {
        CaInfoInstance.theObject.registerCAStatusHandler=handler;

    };

	CaInfoInstance.registerCardStatusHandler = function(handler)
    {
        CaInfoInstance.theObject.registerCardStatusHandler=handler;

    };

 	try
	{
		if(CaInfoInstance.theObject == undefined)
		{
   	        alert("CaInfo object undefined" );
		}
	}

	catch(ex)
	{
		alert("Exception" + ex);
	}

	return CaInfoInstance;
}());
