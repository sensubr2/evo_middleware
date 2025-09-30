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

	PluginObject.getSysutilObj = function() {
  		return PluginObject.theObject.getSysUtil();
	};

	return PluginObject;

}());

var SysUtil = (function(){

    var SysUtilIns = {};


    SysUtilIns.theObject = Plugin.getSysutilObj();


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
		var setMute = false;
		if (SysUtilIns.theObject != undefined)
		{
			SysUtilIns.theObject.setMute(mute, resetOnExit);
			setMute = true;
		}
		else
		{
			alert("SysUtil object Creation Failed ");
		}
		return setMute;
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
		if (SysUtilIns.theObject != undefined)
		{	
			muteStatus = SysUtilIns.theObject.getMuteStatus();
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
		var setVolume = false;
		if (SysUtilIns.theObject != undefined)
		{
			SysUtilIns.theObject.setVolumeLevel(volumeLevel);
			setVolume = true;
		}
		else
		{
			alert("SysUtil object Creation Failed ");
		}
		return setVolume;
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
		if (SysUtilIns.theObject != undefined)
		{
			volumeLevel = SysUtilIns.theObject.getVolumeLevel();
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
		if (SysUtilIns.theObject != undefined)
		{
			 ret = SysUtilIns.theObject.logAMSData(amsData);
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
		if (SysUtilIns.theObject != undefined)
		{
			 ret = SysUtilIns.theObject.getTickCount();
		}
		return ret;
	};

	return SysUtilIns;
}());
