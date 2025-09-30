/**
 * Provides a set of interfaces for system utility information.
 * It provides interfaces like set mute, log application data to the AMS.
 * @class This is a static class (implicit object) that provides interface for system utility related information.
 * @name SysUtil
 * @return {object} 		SysUtil Object.
 */
 var SysUtil = (function(){

	var SysUtilIns = {};

	SysUtilIns.obj = document.getElementById('__$NDS$_SysUtil');
	try
	{
        if (SysUtilIns.obj == undefined)
        {
            SysUtilIns.obj    = document.createElement('object');
            SysUtilIns.obj.id = '__$NDS$_SysUtil';
            SysUtilIns.obj.setAttribute('type','Application/NDS-JS-EXT-SysUtil');
			SysUtilIns.obj.setAttribute('width','0');
            SysUtilIns.obj.setAttribute('height','0');
			document.body.appendChild(SysUtilIns.obj);
        }
	}catch(ex)
	{
	   alert("SysUtil object Creation Exception : " + ex.message);
	}

	/**
	 * The setMute is a static method of SysUtil class, used to set the Mute status.
	 *
	 * @static
	 * @function
	 * @memberOf SysUtil
	 * @name setMute
	 * @return
	 *
	 */
	SysUtilIns.setMute = function(mute, resetOnExit)
	{
		if (SysUtilIns.obj != undefined)
		{
			SysUtilIns.obj.setMute(mute, resetOnExit);
		}
		else
		{
			alert("SysUtil object Creation Failed ");
		}
	};

	/**
	 * The getMuteStatus is a static method of SysUtil class, used to get the Mute status.
	 * @static
	 * @function 
	 * @memberOf SysUtil
	 * @name getMuteStatus
	 * @return {boolean} Mute status as True if Mute is ON else False.
	 *
	 */
	SysUtilIns.getMuteStatus = function()
	{
		var muteStatus = 0;
		if (SysUtilIns.obj != undefined)
		{	
			muteStatus = SysUtilIns.obj.getMuteStatus();
		}
		else
		{
			alert("SysUtil object Creation Failed ");
		}
		return muteStatus;
	};

	/**
	 * The setVolumeLevel is a static method of SysUtil class, used to set the Volume level.
	 * Volume level is defined as percentage (value varying from 0 to 100)
	 * @static
	 * @function 
	 * @memberOf SysUtil
	 * @name setVolumeLevel
	 * @return
	 *
	 */
	SysUtilIns.setVolumeLevel = function(volumeLevel)
	{
		if (SysUtilIns.obj != undefined)
		{
			SysUtilIns.obj.setVolumeLevel(volumeLevel);
		}
		else
		{
			alert("SysUtil object Creation Failed ");
		}
	};

	/**
	 * The getVolumeLevel is a static method of SysUtil class, used to get the Volume level.
	 * Volume level is defined as percentage (value varying from 0 to 100)
	 * @static
	 * @function 
	 * @memberOf SysUtil
	 * @name getVolumeLevel
	 * @return {integer} The set volume level defined in percentage, integer value varying between 0 to 100.
	 *
	 */
	SysUtilIns.getVolumeLevel = function()
	{
		var volumeLevel = 0;
		if (SysUtilIns.obj != undefined)
		{
			volumeLevel = SysUtilIns.obj.getVolumeLevel();
		}
		else
		{
			alert("SysUtil object Creation Failed ");
		}
		return volumeLevel;
	};
	
	/**
	 * This method logs application data to AMS(Audience Measurement System).
	 * The format of the application data will be defined for a project and application should follow the exact format. 
	 * The maximum size of the data can be 16 bytes and minimum can be 1 byte.
	 * @static
	 * @function 
	 * @memberOf SysUtil
	 * @name logAMSData
	 * @param amsData - Data need to be logged in AMS.The maximum size of the data can be 16 bytes and minimum can be 1 byte.
	 * @return {boolean} Status of logging application data in AMS <br> <br>
	 *					<table border='1' cellspacing='0' cellpadding='3'>
	 *						<tr><td>true</td> <td>If logging of application data in AMS, is successful</td></tr>
	 *                    				<tr><td>false</td> <td>If logging of application data in AMS, is failed, </td></tr>
	 *						<tr><td>undefined</td> <td>If application data length is more than 16  bytes or less than 1 byte or parameter invalid </td></tr>
	 *					</table>
	 *
	 */
	SysUtilIns.logAMSData = function(amsData)
	{
		var ret = false;
		if (SysUtilIns.obj != undefined)
		{
			 ret = SysUtilIns.obj.logAMSData(amsData);
		}
		return ret;
	};

	/**
	 * This method returns the number of ticks since the box power on.
	 * @static
	 * @function 
	 * @memberOf SysUtil
	 * @name getTickCount
	 * @param none.
	 * @return the number of ticks since the box power on, return -1 if there is any error in getting the ticks.
	 *
	 */
	SysUtilIns.getTickCount = function()
	{
		var ret = -1;
		if (SysUtilIns.obj != undefined)
		{
			 ret = SysUtilIns.obj.getTickCount();
		}
		return ret;
	};

	/**
	 * This method controls the focus ring display. Application can maintain focus via the 
	 * Java Script/CSS in which case the browser focus ring should be disabled. By default, 
	 * the focus ring will follow the project configuration, application has the capability to 
	 * override it. This setting is transient i.e., it will be lost on browser exit. This setting is 
	 * global i.e., if disabled in a page will still in disabled state until application changes 
	 * (retained across page transitions)..
	 * Warning!
	 * Calling this API will not update the UI immediately, redrawing is required.
	 * @static
	 * @function 
	 * @memberOf SysUtil
	 * @name enableFocusRing
	 * @param if flag is true, enable the focus ring, otherwise disable the focus ring.
	 * @return None
	 *
	 */
	SysUtilIns.enableFocusRing = function(flag)
	{
		if (SysUtilIns.obj != undefined)
		{
			 SysUtilIns.obj.enableFocusRing(flag);
		}
	};
	
return SysUtilIns;

}());


