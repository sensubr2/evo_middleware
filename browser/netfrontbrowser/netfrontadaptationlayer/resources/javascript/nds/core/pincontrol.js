

/*
 *
 * Type        : USER SCRIPT
 * JSClass     : PinControl
 * Discription : This is the static class that provides Pin Control
 *		 information and interfaces to validate purchase, youth & adult pins.
 *
 */
 
 
 
 
var PinControl = (function(){

	var PinControlInstance = {};

	PinControlInstance.theObject = document.getElementById('PinControlInstance');
	try
	{
        if(PinControlInstance.theObject == undefined)
        {
            PinControlInstance.theObject    = document.createElement('object');
            PinControlInstance.theObject.id = 'PinControlInstance';
            PinControlInstance.theObject.setAttribute('type','application/NDS-JS-EXT-PinControl');

            PinControlInstance.theObject.setAttribute('width','0');
            PinControlInstance.theObject.setAttribute('height','0');
            PinControlInstance.theObject.setAttribute('onCardPINTimerExpired', 'PinControl.defaultOnCardPINTimerExpired();');
            PinControlInstance.theObject.setAttribute('onAdultPINTimerExpired', 'PinControl.defaultOnAdultPINTimerExpired();');
            document.body.appendChild(PinControlInstance.theObject);
        }
	}catch(ex)
	{
	   alert("PinControl Object Creation Exception : " + ex.message);
	}

	/**
     * The enterPin is a static method of PinControl class and used to validate the pin entered by user .
     * 
     *
     * @static
     * @function
     * @memberOf PinControl
     * @name enterPin
     * @param pin {String} User entered 4 digit Pin.
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult.
     *  PIN_TYPE_CARD(1). This is common for Purchase & Youth.
     *  PIN_TYPE_ADULT(2). This is used for Adult.
     * @return  {Integer} If the user enters the correct pin returns 1
     *                    In case of wrong pin returns 0.
     *                    In case of wrong pin entry thrice returns -1.
     *                    In case of System error returns 65535
     */
    PinControlInstance.enterPin = function(pin, pinType)
	{
		if(PinControlInstance.theObject != undefined)
		{
			if(pin == null || (pinType < 0 || pinType > 2))
			{
				alert("pin: " +pin);
                alert("pinType: " +pinType);
                alert("enterPin: wrong argument");
			}
			else
			{
				ret = PinControlInstance.theObject.enterPin(pin, pinType);
			}
		}
		else
		{
			alert("PinControl Object Not Yet Created ");
		}
		
		return ret;

	};
    
    /**
     * The getRetriesLeft is a static method of PinControl class and used to get the no of retries left for the user incase of wrong pin entry.
     * 
     *
     * @static
     * @function
     * @memberOf PinControl
     * @name getRetriesLeft
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult.
     * PIN_TYPE_CARD(1). This is common for Purchase & Youth.
     * PIN_TYPE_ADULT(2). This is used for Adult.
     * @return  {Integer} returns no of retries left for the user
     */
    PinControlInstance.getRetriesLeft = function(pinType)
	{
		var ret;
        if(PinControlInstance.theObject != undefined)
		{
			if(pinType < 0 || pinType > 2)
			{
                alert("pinType: " +pinType);
                alert("enterPin: wrong argument");
			}
			else
			{
                ret = PinControlInstance.theObject.getRetriesLeft(pinType);
			}
		}
		else
		{
			alert("PinControl Object Not Yet Created ");
		}
		
		return ret;

	};
    
    /**
     * The getTimeLeft is a static method of PinControl class, used to get the remaining time when the pin entry gets blocked.
     * User has to wait for this time to resume the pin entry again.
     *
     * @static
     * @function
     * @memberOf PinControl
     * @name getTimeLeft
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult.
     * PIN_TYPE_CARD(1). This is common for Purchase & Youth.
     * PIN_TYPE_ADULT(2). This is used for Adult.
     *
     * @return  {Integer} remaining time in minutes
     *
     */
    PinControlInstance.getTimeLeft = function(pinType)
	{
		if(PinControlInstance.theObject != undefined)
		{
			if(pinType < 0 || pinType > 2)
			{
                alert("pinType: " +pinType);
                alert("enterPin: wrong argument");
			}
			else
			{
				ret = PinControlInstance.theObject.getTimeLeft(pinType);
			}
		}
		else
		{
			alert("PinControl Object Not Yet Created ");
		}
		
		return ret;

	};
    
     /**
     * The getShouldCheckPin is a static method of PinControl class, used to get the user preference before Purchase an asset.
     *
     * @static
     * @function
     * @memberOf PinControl
     * @name getShouldCheckPin
     * @return  {Integer} if pin should be checked before purchase returns 1 else returns 0
     *
     */
    PinControlInstance.getShouldCheckPin = function()
	{
		if(PinControlInstance.theObject != undefined)
		{
			ret = PinControlInstance.theObject.getShouldCheckPin();
		}
		else
		{
			alert("PinControl Object Not Yet Created ");
		}
		
		return ret;

	};
    
    /**
     * The setShouldCheckPin is a static method of PinControl class, used to set the user preference before Purchase an asset.
     *
     * @static
     * @function
     * @memberOf PinControl
     * @name setShouldCheckPin
     *
     */
    PinControlInstance.setShouldCheckPin = function(passwordStatus)
	{
		if(PinControlInstance.theObject != undefined)
		{
            PinControlInstance.theObject.setShouldCheckPin(passwordStatus);
		}
		else
		{
			alert("PinControl Object Not Yet Created ");
		}

	};
    
    PinControlInstance.defaultOnCardPINTimerExpired = function(){
        if(PinControlInstance.theObject != undefined)
        {
            if(PinControlInstance.onCardPINTimerExpired != null)
            {
                var remaining_time = PinControlInstance.theObject.getTimeLeft('1');
                var ret = PinControlInstance.onCardPINTimerExpired(remaining_time);
            }
        }
	};
    
    PinControlInstance.defaultOnAdultPINTimerExpired = function(){
        if(PinControlInstance.theObject != undefined)
        {
            if(PinControlInstance.onAdultPINTimerExpired != null)
            {
                var remaining_time = PinControlInstance.theObject.getTimeLeft('2');
                var ret = PinControlInstance.onAdultPINTimerExpired(remaining_time);
            }
        }
	};
    
return PinControlInstance;

}()); /*end of PinControl class*/

