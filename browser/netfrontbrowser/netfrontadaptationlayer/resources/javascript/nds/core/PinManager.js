/**
 * Provides a set of interfaces for verify pin and accessing related information of various pin in the STB.
 * <br><b>Usage:</b> Add a script tag in the body of the HTML page with the source path as "file:/NDS_EXT/PinManager.js"
 * @class This is a static class (implicit object) that provides interface for Pin Management of STB
 * @constructor
 * @name PinManager
 */
 var PinManager = (function(){

	var PinManagerInstance = {};

	PinManagerInstance.theObject = document.getElementById('__$NDS$_PinManager');
	try
	{
        if (PinManagerInstance.theObject == undefined)
        {
            PinManagerInstance.theObject    = document.createElement('object');
            PinManagerInstance.theObject.id = '__$NDS$_PinManager';
            PinManagerInstance.theObject.setAttribute('type','application/NDS-JS-EXT-PinManager');

            PinManagerInstance.theObject.setAttribute('width','0');
            PinManagerInstance.theObject.setAttribute('height','0');
            document.body.appendChild(PinManagerInstance.theObject);
        }
	}catch(ex)
	{
	   alert("PinManager Object Creation Exception : " + ex.message);
	}

	/**
     * Method used to validate the pin entered by user. STB can support multiple pins based on the project requirement. The pin type which is
	 * being validated should be given as the parameter along with the actual pin. The pin type value is purely project specific based on the
	 * requirement and the number of pins enabled
     *
     * @static
     * @function
     * @memberOf PinManager
     * @name verify
     * @param pin {String} User entered 4 digit Pin
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult. Project Specific
     * @return  {Integer} Status of the pin verification:<br> <br>
	 *							<table border='1' cellspacing='0' cellpadding='3'>
	 *								<tr><td>1</td> <td>If the pin is correct</td></tr>
     *                    			<tr><td>0</td> <td>If the pin is wrong</td></tr>
     *                    			<tr><td>-1</td> <td>If the pin is wrong and the number of retries exceeded the maximum limit, project specific requirement</td></tr>
     *                    			<tr><td>-2</td> <td>If the pin type parameter is not valid for this project </td></tr>
     *                    			<tr><td>-3</td> <td>If error occurs</td></tr>
	 *							</table>
     */
    PinManagerInstance.verify = function(pin, pinType)
	{
		if (PinManagerInstance.theObject != undefined)
		{
			return PinManagerInstance.theObject.verify(pin, pinType);
		}
	};

	/**
     * Method used to check the given pin type is locked or not. The pin entry will be locked if the number of retires has exceeded the maximum
	 * value configured for the project. NOTE: This is project specific requirement.
     *
     * @static
     * @function
     * @memberOf PinManager
     * @name isLocked
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult. Project Specific
     * @return  {boolean} Lock Status of the given pin type <br> <br>
	 *							<table border='1' cellspacing='0' cellpadding='3'>
	 *								<tr><td>true</td> <td>If the pin is locked</td></tr>
     *                    			<tr><td>false</td> <td>If the pin is not locked</td></tr>
	 *							</table>
     */
    PinManagerInstance.isLocked = function(pinType)
	{
		if (PinManagerInstance.theObject != undefined)
		{
			return PinManagerInstance.theObject.isLocked(pinType);
		}
	};

	/**
     * Method used to get the number of tries left for the given pin type. If the number of tries is 0, then the pin is locked for verify till
	 * the specified time (project specific). The remaining time left can be quried by using getTimeLeft() method. NOTE: This is project specific
	 * requirement.
     *
     * @static
     * @function
     * @memberOf PinManager
     * @name getTriesLeft
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult. Project Specific
     * @return  {Integer} returns no of tries left for the user for the given pin type [or] -1 in case of error
     */
    PinManagerInstance.getTriesLeft = function(pinType)
	{
		if (PinManagerInstance.theObject != undefined)
		{
			return PinManagerInstance.theObject.getTriesLeft(pinType);
		}
	};

    /**
     * Method used to get the time left for the given pin to remain in the locked state. If the number of tries is 0, then the pin is locked for
	 * verify till the specified time (project specific). Once the timer is expired, the pin entry will be unlocked. If the number of tries is
	 * non-zero, then the time left will always returned as default value. NOTE: This is project specific requirement.
     *
     * @static
     * @function
     * @memberOf PinManager
     * @name getTimeLeft
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult. Project Specific
     * @return  {Integer} remaining time in minutes [or] -1 in case of error
     */
    PinManagerInstance.getTimeLeft = function(pinType)
	{
		if (PinManagerInstance.theObject != undefined)
		{
			return PinManagerInstance.theObject.getTimeLeft(pinType);
		}
	};

    /**
     * Method to set the pin enable state for the given pin type. Using this user can disable the pin validation. This state can be queried
	 * back again by using the method getPinEnable(). To disable the pin, application has to give the valid pin.
     *
     * @static
     * @function
     * @memberOf PinManager
     * @name setPinEnable
	 * @param pin {String} User entered 4 digit Pin.
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult. Project Specific
     * @param enable {boolean} The state of the pin true (enable) or false (disable)
	 * @return {Integer} Status of the operation <br><br>
	 *							<table border='1' cellspacing='0' cellpadding='3'>
	 *								<tr><td>0</td> <td>If the state is changed successfully</td></tr>
     *                    			<tr><td>-1</td> <td>If error occurs</td></tr>
	 *							</table>
     */
    PinManagerInstance.setPinEnable = function(pin, pinType, enable)
	{
		if (PinManagerInstance.theObject != undefined)
		{
			return PinManagerInstance.theObject.setPinEnable(pin, pinType, enable);
		}
	};

    /**
     * Method to get the pin enable state for the given pin type.
     *
     * @static
     * @function
     * @memberOf PinManager
     * @name getPinEnable
     * @param pinType {Integer} The type of pin is used to distinguish between Purchase, Youth & Adult. Project Specific
	 * @return {boolean} Status of the pin <br><br>
	 *							<table border='1' cellspacing='0' cellpadding='3'>
	 *								<tr><td>true</td> <td>If pin is enabled</td></tr>
	 *								<tr><td>false</td> <td>If pin is disabled</td></tr>
	 *							</table>
     */
    PinManagerInstance.getPinEnable = function(pinType)
	{
		if (PinManagerInstance.theObject != undefined)
		{
			return PinManagerInstance.theObject.getPinEnable(pinType);
		}
	};


return PinManagerInstance;

}());

