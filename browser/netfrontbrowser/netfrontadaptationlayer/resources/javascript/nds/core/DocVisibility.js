(function(){
    var pluginList = new Array();
    var pluginId  = 0;
    var States = {
        hidden: 0,
        visible: 1
    };
    var visibilityState = States.visible;
    var eventObj = document.createEvent("Event");
    eventObj.initEvent("visibilitychange", true, true);

    function DOCVISIBILITY() {
        var thePlugin = document.createElement('object');

        thePlugin.setAttribute('id','$DOCVISIBILITY_' + pluginId);
        thePlugin.setAttribute('type','application/NDS-JS-EXT-DocVisibility');
        thePlugin.setAttribute('width', '0');
        thePlugin.setAttribute('height', '0');
        thePlugin.setAttribute('visibilitychange_' + pluginId,
                'document.getElementById("$DOCVISIBILITY_' + pluginId + '"' + ').private.visibilityChangeEventHandler();');

        document.body.appendChild(thePlugin);

        thePlugin.private = new DOCVISIBILITY_PVT(thePlugin);
        pluginList[this]  = thePlugin;
        ++pluginId;
    }

    /*
    *  Private Class Definition
    */
    function DOCVISIBILITY_PVT(thePlugin) {
        /*constructor*/
        this.thePlugin = thePlugin;
    }

    DOCVISIBILITY_PVT.prototype.visibilityChangeEventHandler = function() {
        visibilityState = this.thePlugin.GetVisibilityState();
        document.dispatchEvent(eventObj);
    };

    function defineVisibilityAttr() {
        document.__defineGetter__('visibilityState', function() {
                                        if(visibilityState == States.visible)
                                            return "visible";
                                        else
                                            return "hidden";
                                        });
        document.__defineGetter__('hidden', function() {
                                            if(visibilityState == States.visible)
                                            return false;
                                        else
                                            return true;
                                            });
    };

    function docVisibilityPluginInit() {
        defineVisibilityAttr();
        var docVisibilityPlugin = new DOCVISIBILITY();
    }

    if (null != document.body){
        docVisibilityPluginInit();
    }else{
        document.addEventListener("DOMContentLoaded", docVisibilityPluginInit, false);
    }

}());
