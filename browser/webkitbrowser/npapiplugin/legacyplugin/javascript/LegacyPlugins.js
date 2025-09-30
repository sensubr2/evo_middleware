// Using an anonymous function avoids exposing our internal variables to the external namespace
(function() {
    var createFactoryObject = function(){

        if (window.__ciscoBrowserPlugin !== undefined)
            return window.__ciscoBrowserPlugin;

        var __ciscoBrowserPlugin = document.getElementById("NDSObj");
        if (__ciscoBrowserPlugin === null) {
        	try {
            	__ciscoBrowserPlugin = document.createElement("object");
            	__ciscoBrowserPlugin.setAttribute('type','application/x-nds-extension-plugin');
            	__ciscoBrowserPlugin.setAttribute('height','0');
            	__ciscoBrowserPlugin.setAttribute('width','0');
                __ciscoBrowserPlugin.setAttribute('id', "NDSObj");
            	document.body.appendChild(__ciscoBrowserPlugin);
        	} catch(e) {
            	alert("Exception while creating factory object:"+e);
        	}
        }

        window.__ciscoBrowserPlugin = __ciscoBrowserPlugin;
        return __ciscoBrowserPlugin;
    };

    // for CaInfo
    Object.defineProperty(window, 'CaInfo', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.CaInfo !== undefined)
            return window.__ciscoBrowserPlugin.CaInfo;

        var caInfoObj = window.__ciscoBrowserPlugin.getCaInfo();
        window.__ciscoBrowserPlugin.CaInfo = caInfoObj;
        return caInfoObj;
    },
        configurable : false,
        writtable : false
    });

    // for ApplicationManager
    Object.defineProperty(window, 'ApplicationManager', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.ApplicationManager !== undefined)
            return window.__ciscoBrowserPlugin.ApplicationManager;

        var appManObj = window.__ciscoBrowserPlugin.getAppman();
        window.__ciscoBrowserPlugin.ApplicationManager = appManObj;
        return appManObj;
    },
        configurable : false,
        writtable : false
    });

    // for StbInfo
    Object.defineProperty(window, 'StbInfo', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.StbInfo !== undefined)
            return window.__ciscoBrowserPlugin.StbInfo;

        var stbInfoObj = window.__ciscoBrowserPlugin.getStbInfo();
        window.__ciscoBrowserPlugin.StbInfo = stbInfoObj;
        return stbInfoObj;
    },
        configurable : false,
        writtable : false
    });

    // for SysUtil
    Object.defineProperty(window, 'SysUtil', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.SysUtil !== undefined)
            return window.__ciscoBrowserPlugin.SysUtil;

        var sysUtilObj = window.__ciscoBrowserPlugin.getSysUtil();
        window.__ciscoBrowserPlugin.SysUtil = sysUtilObj;
        return sysUtilObj;
    },
        configurable : false,
        writtable : false
    });

    // for Service Selection
    Object.defineProperty(window, 'ServiceSelection', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.ServiceSelection !== undefined)
            return window.__ciscoBrowserPlugin.ServiceSelection;

        var srvSelectionObj = window.__ciscoBrowserPlugin.getServiceSelectionObject();
        window.__ciscoBrowserPlugin.ServiceSelection = srvSelectionObj;
        return srvSelectionObj;
    },
        configurable : false,
        writtable : false
    });

    Object.defineProperty(window, 'DTVBank', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.DTVBank !== undefined)
            return window.__ciscoBrowserPlugin.DTVBank;

        var dtvBankobj = window.__ciscoBrowserPlugin.getDTVBank();
        window.__ciscoBrowserPlugin.DTVBank = dtvBankobj;
        return dtvBankobj;
    },
        configurable : false,
        writtable : false
    });

    Object.defineProperty(window, 'KeyEventConfigurator', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.KeyEventConfigurator !== undefined)
            return window.__ciscoBrowserPlugin.KeyEventConfigurator;

        var keyConfigObj = window.__ciscoBrowserPlugin.getKeyConfig();
        window.__ciscoBrowserPlugin.KeyEventConfigurator = keyConfigObj;
        return keyConfigObj;
    },
        configurable : false,
        writtable : false
    });

    Object.defineProperty(window, 'IpConfig', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.IpConfig !== undefined)
            return window.__ciscoBrowserPlugin.IpConfig;

        var ipConfigObj = window.__ciscoBrowserPlugin.getIPConfig();
        window.__ciscoBrowserPlugin.IpConfig = ipConfigObj;
        return ipConfigObj;
    },
        configurable : false,
        writtable : false
    });

    Object.defineProperty(window, 'ServiceEnquiry', {get:function() {
        createFactoryObject();

        if (window.__ciscoBrowserPlugin.ServiceEnquiry !== undefined)
            return window.__ciscoBrowserPlugin.ServiceEnquiry;

        var svcEnqObj = window.__ciscoBrowserPlugin.getSvcEnq();
        window.__ciscoBrowserPlugin.ServiceEnquiry = svcEnqObj;
        return svcEnqObj;
    },
        configurable : false,
        writtable : false
    });
})();
