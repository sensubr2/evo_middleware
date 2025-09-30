/**
 * Provides a set of interfaces for creating the media e.g. audio clip.
 * @class This is a static class (implicit object) that provides interface for geting  the audio clip and callback.
 * @constructor
 * @name MediaFactory
 */

var MediaFactory = (function(){

	var MediaFactoryIns = {};
    MediaFactoryIns.theObject = document.getElementById('MediaFactoryIns');
    try
    {
        if(MediaFactoryIns.theObject == undefined)
        {
            MediaFactoryIns.theObject    = document.createElement('object');
            MediaFactoryIns.theObject.id = '__$NDS$_MediaFactory';
            MediaFactoryIns.theObject.setAttribute('type', 'application/NDS-JS-EXT-MediaFactory');

            MediaFactoryIns.theObject.setAttribute('width', '0');
            MediaFactoryIns.theObject.setAttribute('height','0');
            MediaFactoryIns.theObject.setAttribute('onMediaClipState', 'MediaFactory.defaultOnMediaClipState();');
            document.body.appendChild(MediaFactoryIns.theObject);
        }
    }
    catch(ex)
    {
        
		alert("MediaFactory : not created " );
    }
	
	
	MediaFactoryIns.MEDIA_STATE_DATA_AQCUISITION_FAILED = -3;
	MediaFactoryIns.MEDIA_STATE_INVALID_REFERENCE = -2;
	MediaFactoryIns.MEDIA_STATE_ERROR = -1;
	MediaFactoryIns.MEDIA_STATE_OK = 0;
	MediaFactoryIns.MEDIA_STATE_DATA_ACQUIRING = 1;
	MediaFactoryIns.MEDIA_STATE_DATA_ACQUIRED = 2;
	
		
	
	MediaFactoryIns.MEDIA_AUDIO = 0;
	
	
	/**
	* Provides a set of interfaces for creating the Audio Clip.
	* @function This is a function  that provides audio clip object.
	* @function
	* @name getAudioClip	
	*/
	MediaFactoryIns.getAudioClip = function(src, autoPlay, loop)
	{
		var audioClip = MediaFactoryIns.theObject.getAudioClip(src, autoPlay, loop);
		return audioClip;
	};
	MediaFactoryIns.handler = null; 
	MediaFactoryIns.registerMediaStateHandler = function(handler)
	{
		
		if(handler != null || handler != undefined)
		{
			MediaFactoryIns.handler = handler;
			MediaFactoryIns.theObject.registerMediaStateHandler(true);
		}
		else
		{
			MediaFactoryIns.handler = null;
			MediaFactoryIns.theObject.registerMediaStateHandler(false);
		}
	};
	MediaFactoryIns.defaultOnMediaClipState = function(){
		do{
			var obj = MediaFactoryIns.theObject.getAudioClipObj();
			if(MediaFactoryIns.handler != null && obj != undefined)
			{
				MediaFactoryIns.handler(obj);
			}
		}while(obj != undefined);
		MediaFactoryIns.theObject.enableEventPost();
	};
	return MediaFactoryIns;
}());