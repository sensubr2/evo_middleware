(function() {
    var pluginList = new Array();
    var pluginId   = 0;

    function WEBINTENT() {
        var thePlugin = document.createElement('object');

        thePlugin.setAttribute('id', '$WEBINTENT_' + pluginId);
        thePlugin.setAttribute('type', 'application/NDS-JS-EXT-WebIntent');
        thePlugin.setAttribute('width', '0');
        thePlugin.setAttribute('height', '0');
        thePlugin.setAttribute('onIntent_' + pluginId,
            'document.getElementById("$WEBINTENT_' + pluginId + '"' + ').private.onIntentEventHandler();');

        document.body.appendChild(thePlugin);

        thePlugin.private = new WEBINTENT_PVT(thePlugin);
        pluginList[this]  = thePlugin;
        ++pluginId;
    }

    function WEBINTENT_PVT(thePlugin) {
        this.thePlugin = thePlugin;
    };

    WEBINTENT_PVT.prototype.onIntentEventHandler = function() {
       var pluginJsObj = undefined;
       /* onIntent event will be delivered to the web intent handler exposed
          in jspa web intent API's placed in MH_VWS jspa javascript code
          as window.cisco.service package.
        */

       while (undefined != (pluginJsObj = this.thePlugin.getOnIntentData())) {
           if("service" === pluginJsObj.eventType) {
               if (undefined != window.cisco) {
                   if (undefined != window.cisco.service) {
                       if (undefined != window.cisco.service._onIntentPrivate) {
                           window.cisco.service._onIntentPrivate(pluginJsObj.eventData);
                       }
                   }
               }
           }
       }

       this.thePlugin.enableEventPost();
    };

    function webIntentInit() {
        var webIntentObj = new WEBINTENT();
    }

    if (document.body != null) {
        webIntentInit();
    } else {
        document.addEventListener("DOMContentLoaded", webIntentInit, false);
    }
}());
