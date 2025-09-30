
/**
 * This is the basic AudioStreaming class.
 * defined in CEA-2014-A section 5.7.1.f and OIPF 7.14.10 / Annex I "A/V Scripting Object"
 * @class This is a static class (implicit object) that provides A/V information and interfaces 
 * to setSource, play, stop, seek A/V content through HTTP.
 * @constructor
 * @name avcontrol
 */
 
 var avcontrol = (function(){

	var avcontrolInstance = {};

	avcontrolInstance.theObject = document.getElementById('avcontrolInstance');
	try
	{
        if(avcontrolInstance.theObject == undefined)
        {
            avcontrolInstance.theObject    = document.createElement('object');
            avcontrolInstance.theObject.id = 'avcontrolInstance';
            avcontrolInstance.theObject.setAttribute('type','video/mpeg');

            avcontrolInstance.theObject.setAttribute('width','0');
            avcontrolInstance.theObject.setAttribute('height','0');
            document.body.appendChild(avcontrolInstance.theObject);
        }
	}catch(ex)
	{
	   alert("avcontrol Object Creation Exception : " + ex.message);
	}


         
	/**
	* A property that gives current playState of the playback
	* <br>
	* Possible playState values are listed in below table
	* <table> 
	* 		<tr> <td> 0</td> <td> Stopped </td></tr>
	* 		<tr> <td> 1</td> <td> Playing</td></tr>
	* 		<tr> <td> 2</td> <td> Paused </td></tr>
	* 		<tr> <td> 3</td> <td> Connecting</td></tr>
	* 		<tr> <td> 4</td> <td> Buffering</td></tr>
	* 		<tr> <td> 5</td> <td> Finished </td></tr>
	* 		<tr> <td> 6</td> <td> Error </td></tr>
	* </table> 
	* @static
	* @property
	* @memberOf avcontrol
	* @name playState 
	*/				
	avcontrolInstance.playState = avcontrolInstance.theObject.playState;
	
	/**
	* A property that gives current error state of the playback
	*<br>	This is valid only if the current playState is error which is value 6
	* <br>
	* Possible error code values are listed in below table
	* <table> 
	* 		<tr> <td> 0</td> <td> A/V Format not supported </td></tr>
	* 		<tr> <td> 1</td> <td> Cannot connect to server or connection lost</td></tr>
	* 		<tr> <td> 2</td> <td> Unidentified error </td></tr>
	* 		<tr> <td> 3</td> <td> Insufficient resources</td></tr>
	* 		<tr> <td> 4</td> <td> Content corrupt or invalid</td></tr>
	* 		<tr> <td> 5</td> <td> Content not available </td></tr>
	* 		<tr> <td> 6</td> <td> Content not available at given position</td></tr>
	* </table> 
	* @static
	* @property
	* @memberOf avcontrol
	* @name error 
	*/				
	avcontrolInstance.error = avcontrolInstance.theObject.error;

	/**
	* A property that gives current play position in milli seconds
	* <br>
	* This is valid only when the play state is in playing or paused or buffering state
	* @static
	* @property
	* @memberOf avcontrol
	* @name playPosition 
	*/				
	avcontrolInstance.playPosition = avcontrolInstance.theObject.playPosition;
	
	/**
     * setSource is a static method of avcontrol class, this method sets the data source with A/V control object. 
     * Initializes the AV Control to point to a source specified by a URL.
     * Note: url should be a valid TS content.
     * @static
     * @function
     * @memberOf avcontrol
     * @name setSource
     * @param url {String} A/V data source.
     * @return {Boolean} If the A/V data source represented by url can be accepted by the A/V control object for playback,
     *                   the method returns true. The method returns false if the url cannot be accepted for playback. 
     */
    avcontrolInstance.setSource = function(url)
	{
		alert("setSource: " +url);
        if(avcontrolInstance.theObject != undefined)
		{
			if(url == null)
			{
				alert("url: " +url);
			}
			else
			{
				ret = avcontrolInstance.theObject.setSource(url);
			}
		}
		else
		{
			alert("avcontrol Object Not Yet Created ");
		}
		
		return ret;

	};
    
    /**
     * play is a static method of avcontrol class, this method plays the data source set with A/V control object.
     * Plays the media referenced by data, starting at the current play position denoted by playPosition, 
     * at a relative speed equal to the value of attribute speed. 
     * A play speed event indicating the actual playback speed will be generated when the operation has completed, 
     * regardless of the success of the operation. 
     * If the operation fails, the argument of the event will be set to the previous play speed.
     * @static
     * @function
     * @memberOf avcontrol
     * @name play
     * @param speed {Integer} A speed of 0 will pause playback. Negative speeds reverse playback
     * If no speed is specified, it defaults to 1.
     * @return {Boolean} If the current media can be played at the specified speed, true is returned. 
     * Otherwise, false is returned when neither the play state nor the speed is changed.
     */
    avcontrolInstance.play = function(speed)
	{
		var ret;
        alert("play: " +speed);
        if(avcontrolInstance.theObject != undefined)
		{
			if(speed < 0)
			{
                alert("play: " +speed);
                alert("play: wrong argument");
			}
			else
			{
                ret = avcontrolInstance.theObject.play(speed);
			}
		}
		else
		{
			alert("avcontrol Object Not Yet Created ");
		}
		
		return ret;

	};
    
    /**
     * seek is a static method of avcontrol class, this method plays the data from a set position.
     * sets the current play position (in milliseconds) to the value of position.
     * A play position event will be generated when the operation has completed, regardless of the success of the operation. 
     * If the operation fails, the argument of the event will be set to the previous play position.
     *
     * @static
     * @function
     * @memberOf avcontrol
     * @name seek
     * @param position {Integer} play position (in milliseconds).
     * @return  {Boolean} Returns true if the method succeeded, and false otherwise.
     *
     */
    avcontrolInstance.seek = function(position)
	{
		if(avcontrolInstance.theObject != undefined)
		{
			ret = avcontrolInstance.theObject.seek(position);
		}
		else
		{
			alert("avcontrol Object Not Yet Created ");
		}
		
		return ret;

	};
    
    /**
     * stop is a static method of avcontrol class, this method stops the playback of currently playing stream.
     * stops the playback of the current media referenced by data, and reverts the play position to 0.
     * @static
     * @function
     * @memberOf avcontrol
     * @name stop
     */
    avcontrolInstance.stop = function()
	{
		if(avcontrolInstance.theObject != undefined)
		{
            avcontrolInstance.theObject.stop();
		}
		else
		{
			alert("avcontrol Object Not Yet Created ");
		}

	};
     
    
    /**
     * Method to set the full screen for the video. Using this user can set video to full screen.
     *
     * @static
     * @function
     * @memberOf avcontrol
     * @name setFullScreen
     * @param boolval {boolean} true/false.     
     */
    avcontrolInstance.setFullScreen = function(boolval)
	{
		if (avcontrolInstance.theObject != undefined)
		{
			avcontrolInstance.theObject.setFullScreen(boolval);
		}
		else
		{
			alert("avcontrol Object Not Yet Created ");
		}
	};

    
    
    /**
     * onPlayPositionChanged is an event listener, triggered  as a result of seek.
     * This function is called when change occurs in the play position of the media due to the use of trick play functions.
     * @event
     * @memberOf avcontrol
     * @name onPlayPositionChanged
     * @param position - the playback position of the media at the time the event was dispatched, in milliseconds
     */
    avcontrolInstance.defaultOnPlayPositionChanged = function(event){
        if(avcontrolInstance.theObject != undefined)
        {
            if(avcontrolInstance.onPlayPositionChanged != null)
            {
                avcontrolInstance.onPlayPositionChanged(event.position);
            }
        }
	};
    
    /**
     * onPlaySpeedChanged is an event listener, triggered  as a result of FF/Rewind/pause.
     * This function is called when the playback speed of the media changes. 
     * @event
     * @memberOf avcontrol
     * @name onPlaySpeedChanged
     * @param speed - the playback speed of the media at the time the event was dispatched. 
     */
    avcontrolInstance.defaultOnPlaySpeedChanged = function(event){
        if(avcontrolInstance.theObject != undefined)
        {
            if(avcontrolInstance.onPlaySpeedChanged != null)
            {
                avcontrolInstance.onPlaySpeedChanged(event.speed);
            }
        }
	};

    /**
     * onPlayStateChange is an event listener, triggered  as a result of play/FF/Rewind/pause/stop.
     * This function is called when the play state of the A/V object changes. 
     * The specified function is called with the argument state.
     * @event
     * @memberOf avcontrol
     * @name onPlayStateChange
     * @param {Integer} state - the new state of the A/V object.
     *                  0 - stopped
     *                  1 - playing
     *                  2 - paused
     *                  3 - connecting
     *                  4 - buffering
     *                  5 - finished
     *                  6 - error
     */
    avcontrolInstance.defaultOnPlayStateChange = function(event){
	    if(avcontrolInstance.theObject != undefined)
	    {
	        if(avcontrolInstance.onPlayStateChange != null)
	        {
                avcontrolInstance.onPlayStateChange(event.state);
	        }
	    }
	};

    /**
     * onFullScreenChange is an event listener, triggered as a result of full screen change.
     * This function is called when the value of fullScreen changes.
     * @event
     * @memberOf avcontrol
     * @name onFullScreenChange
     * @param none
     */
    avcontrolInstance.defaultOnFullScreenChange = function(){
	    if(avcontrolInstance.theObject != undefined)
	    {
	        if(avcontrolInstance.onFullScreenChange != null)
	        {
	            avcontrolInstance.onFullScreenChange();
	        }
	    }
	};
    
return avcontrolInstance;

}()); /*end of avcontrol class*/

