/**
 * Provides a set of static interfaces for CA Information
 * @class This is the static class for providing CA Information.
 * @constructor
 * @name CaInfo
 */

var CaInfo = (function(){

    var CaInfoInstance = {};

    CaInfoInstance.theObject = document.getElementById('CaInfoInstance');
    try
    {
        if (CaInfoInstance.theObject == undefined)
        {
            CaInfoInstance.theObject = document.createElement('object');
            CaInfoInstance.theObject.id = '__$NDS$_CAInfo';
            CaInfoInstance.theObject.setAttribute('type','application/NDS-JS-EXT-CaInfo');
            
            CaInfoInstance.theObject.setAttribute('width', '0');
            CaInfoInstance.theObject.setAttribute('height', '0');
            CaInfoInstance.theObject.setAttribute('onCaStatus', 'CaInfo.defaultHandlerOnCaStatus();');
            CaInfoInstance.theObject.setAttribute('onCardStatus', 'CaInfo.defaultHandleronCardStatus();');
            document.body.appendChild(CaInfoInstance.theObject);

         }
    }
    catch(e)
    {
        alert("error: " +e.message);
    }

    /** The below two methods are registered thro java script apis which may be called 
     * from applicaiton
     */
    CaInfoInstance.onCaStatus = null;
    CaInfoInstance.onCardStatus = null;
   
   /**
    * A constant to indicates that card status is card removed.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_REMOVED 
    *
    */
    CaInfoInstance.CARD_REMOVED       = CaInfoInstance.theObject.CARD_REMOVED;

   /**
    * A constant to indicates that card status is card insterted.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_INSERTED 
    *
    */
    CaInfoInstance.CARD_INSERTED      = CaInfoInstance.theObject.CARD_INSERTED;

   /**
    * A constant to indicates that card status is card ready.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_READY 
    *
    */
    CaInfoInstance.CARD_READY         = CaInfoInstance.theObject.CARD_READY;
   /**
    * A constant to indicates that card status is card failure.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_FAILURE 
    *
    */
    CaInfoInstance.CARD_FAILURE       = CaInfoInstance.theObject.CARD_FAILURE;

   /**
    * A constant to indicates that card status is card invalid.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_INVALID 
    *
    */
    CaInfoInstance.CARD_INVALID       = CaInfoInstance.theObject.CARD_INVALID;

   /**
    * A constant to indicates that card status is card close.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_CLOSED 
    *
    */
    CaInfoInstance.CARD_CLOSED        = CaInfoInstance.theObject.CARD_CLOSED;

   /**
    * A constant to indicates that card status is card in transition.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_IN_TRANSITION 
    *
    */
    CaInfoInstance.CARD_IN_TRANSITION = CaInfoInstance.theObject.CARD_IN_TRANSITION;

   /**
    * A constant to indicates that card status is card error unkonwn.
    * @static
    * @constant
    * @memberOf CaInfo
    * @name CARD_ERROR_UNKNOWN 
    *
    */
    CaInfoInstance.CARD_ERROR_UNKNOWN = CaInfoInstance.theObject.CARD_ERROR_UNKNOWN;
    
    
    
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
        if(CaInfoInstance.theObject != undefined)
        {
            return CaInfoInstance.theObject.getCardStatus();
        }
        else {
            alert("CaInfoPluginObj: NULL");
        }
    };
    
    /**
     * The getSmartCardID is a static method of CaInfo class used to get the smart card ID.
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name getSmartCardID
     * @return  {String} a string value denoting the card ID of the smart card.
     */
    CaInfoInstance.getSmartCardID = function()
    {
        if(CaInfoInstance.theObject != undefined)
        {
            return CaInfoInstance.theObject.getSmartCardID();
        }
        else 
        {
            alert("CaInfoPluginObj: NULL");
        }
    };
    /**
     * The getCardCheckDigit is a static method of CaInfo class used to get the smart card ID check digit.
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name getCardCheckDigit
     * @return  {Integer}if succes a valid value between 0 to 9, else -1 .
     */
    CaInfoInstance.getCardCheckDigit = function()
    {
        if(CaInfoInstance.theObject != undefined)
        {
            return CaInfoInstance.theObject.getCardCheckDigit();
        }
        else 
        {
            alert("CaInfoPluginObj: NULL");
        }
    };
	
    /**     
     * The getCaStbId is a static method of CaInfo class used to get the STB CA Id.     
     * The CA STB Id is returned as variable length string with each 2 bytes separated by a space.      
     * For example, the CA STB Id can be like "4321 5632 3ABC 4325".     
     * @static     
     * @function     
     * @memberOf CaInfo     
     * @name getCaStbId     
     * @return  {string} a valid string, undefined otherwise .     
     */
    CaInfoInstance.getCaStbId = function()
    {
        if(CaInfoInstance.theObject != undefined)
        {
            return CaInfoInstance.theObject.getCaStbId();
        }
        else 
        {
            alert("CaInfoPluginObj: NULL");
        }
    };

    /**
     * The getCurrentCAStatus is a static method of CaInfo class used to get the CA status.
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name getCurrentCAStatus
     * @return  {String} a string value representing the card, viewing and purchase information.
     */
    CaInfoInstance.getCurrentCAStatus = function()
    {
         if(CaInfoInstance.theObject != undefined)
         {
            return CaInfoInstance.theObject.getCurrentCAStatus();
         }
         else 
         {
            alert("CaInfoPluginObj: NULL");
         }
    };

    /**
     * The getRegionBitStatus is a static method of CaInfo class used to get status of the given region bit
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name getRegionBitStatus
     * @param bitPos - Bit posistion on which the region bit status needs to be checked
     * @return  {Integer} 
     */
    CaInfoInstance.getRegionBitStatus = function(bitPos)
    {
         if(CaInfoInstance.theObject != undefined)
         {
            return CaInfoInstance.theObject.getRegionBitStatus(bitPos);
         }
         else 
         {
            alert("CaInfoPluginObj: NULL");
         }
    };
    /**
     * The getParentalRating is a static method of CaInfo class used to get the CA status.
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name getParentalRating
     * @return  {int} a int value representing the parental rating information.
     */
    CaInfoInstance.getParentalRating = function()
    {
         if(CaInfoInstance.theObject != undefined)
         {
            return CaInfoInstance.theObject.getParentalRating();
         }
         else 
         {
            alert("CaInfoPluginObj: NULL");
         }
    };

    /**
     * The registerCaStatusHandler is a static method of CaInfo class used to register
     * the CA Status Handler
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name registerCaStatusHandler
     * @param handler - Handler function to be registered to get the callbacks when
     *   there is a CA Status Change.  
     * @return {Integer} Status of registration
	 *					<table border='1' cellspacing='0' cellpadding='3'>
	 *						<tr><td>0</td><td>If success in registration </td></tr>
	 *						<tr><td>undefined</td> <td>If any error occur</td></tr>
	 *					</table>
     */
   CaInfoInstance.registerCaStatusHandler = function(handler)
    {
        CaInfoInstance.onCaStatus = handler;
        if (handler != null)
        {
           CaInfoInstance.theObject.RegisterCAStatusHandler(true);
        }
        else
        {
           CaInfoInstance.theObject.RegisterCAStatusHandler(false);
        }        
    };

    /**
     * The registerCardStatusHandler is a static method of CaInfo class used to register
     * the Card Status Handler 
     *
     * @static
     * @function
     * @memberOf CaInfo
     * @name registerCardStatusHandler
     * @param handler - Handler function to be registered to get the callbacks when
     *   there is a Card Status Change.
     * @return {Integer} Status of registration
	 *					<table border='1' cellspacing='0' cellpadding='3'>
	 *						<tr><td>0</td><td>If success in registration </td></tr>
	 *						<tr><td>undefined</td> <td>If any error occur</td></tr>
	 *					</table>
     */
   CaInfoInstance.registerCardStatusHandler = function(handler)
    {
        CaInfoInstance.onCardStatus = handler;
        if (handler != null)
        {
           CaInfoInstance.theObject.RegisterCardStatusHandler(true);
        }
        else
        {
           CaInfoInstance.theObject.RegisterCardStatusHandler(false);
        }
    };

    /* Internal CARD status handler that is registered with the Plugin object */
    CaInfoInstance.defaultHandleronCardStatus = function()
    {
        if(CaInfoInstance.theObject != undefined)
        {
            if(CaInfoInstance.onCardStatus != null)
            {
               var cardStatus = CaInfoInstance.theObject.getCardStatus();
                CaInfoInstance.onCardStatus(cardStatus);
            }
            else
            {
                alert("undefined");
            }
        }
   };

    /* Internal CA status handler that is registered with the Plugin object */
   CaInfoInstance.defaultHandlerOnCaStatus = function()
    {
        if(CaInfoInstance.theObject != undefined)
        {
            if(CaInfoInstance.onCaStatus != null)
            {
                var caStatus = CaInfoInstance.theObject.getCurrentCAStatus();
                CaInfoInstance.onCaStatus(caStatus);
            }
            else
            {
                alert("undefined");
            }
        }
   };
    return CaInfoInstance;
}());
