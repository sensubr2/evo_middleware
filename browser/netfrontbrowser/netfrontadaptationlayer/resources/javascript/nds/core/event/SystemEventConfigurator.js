var SystemEventConfigurator = (function(){

    var SysEventConfigInstance = {};
	SysEventConfigInstance.theObject = document.getElementById('SysEventConfigInstance');
	try
	{
        if(SysEventConfigInstance.theObject == undefined)
        {
            SysEventConfigInstance.theObject    = document.createElement('object');
            SysEventConfigInstance.theObject.id = '__$NDS$_SysEventConfigurator';
            SysEventConfigInstance.theObject.setAttribute('type','application/NDS-JS-EXT-SystemEventConfigurator');
            SysEventConfigInstance.theObject.setAttribute('width','0');
            SysEventConfigInstance.theObject.setAttribute('height','0');

            document.body.appendChild(SysEventConfigInstance.theObject);
        }
	}catch(ex)
	{
	   alert("SystemEventConfigurator Object Creation Exception : " + ex.message);
	}

    SysEventConfigInstance.SYS_EVENT_HDCP = SysEventConfigInstance.theObject.SYS_EVENT_HDCP;
    SysEventConfigInstance.SYS_EVENT_CA   = SysEventConfigInstance.theObject.SYS_EVENT_CA;
    SysEventConfigInstance.SYS_EVENT_PARENTAL_RATING = SysEventConfigInstance.theObject.SYS_EVENT_PARENTAL_RATING;
    SysEventConfigInstance.SYS_EVENT_BLOCKED_CHANNEL = SysEventConfigInstance.theObject.SYS_EVENT_BLOCKED_CHANNEL;
    SysEventConfigInstance.SYS_EVENT_HDMI = SysEventConfigInstance.theObject.SYS_EVENT_HDMI;
    SysEventConfigInstance.SYS_EVENT_SW_DOWNLOAD = SysEventConfigInstance.theObject.SYS_EVENT_SW_DOWNLOAD;
    SysEventConfigInstance.SYS_EVENT_STREAM_STATE = SysEventConfigInstance.theObject.SYS_EVENT_STREAM_STATE;
    SysEventConfigInstance.SYS_EVENT_RECORD = SysEventConfigInstance.theObject.SYS_EVENT_RECORD;
    SysEventConfigInstance.SYS_EVENT_SERVICE_STATUS = SysEventConfigInstance.theObject.SYS_EVENT_SERVICE_STATUS;


    SysEventConfigInstance.registerSystemEventList = function(eventList){
        var ret = false;
        if(SysEventConfigInstance.theObject != undefined)
        {
            ret = SysEventConfigInstance.theObject.registerSystemEventList(eventList) ;
        }
        return ret;
   };
    return SysEventConfigInstance;
}());