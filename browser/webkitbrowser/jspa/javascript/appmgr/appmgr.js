(function() {
    function STBAppManager(storeURL) {
        this.storeURL = storeURL;
        this.privSuccessCallbacks = {};
        this.privFailureCallbacks = {};

        this.PrivCallback = function(id, callbackFunction) {
            this.id = id;
            this.callback = callbackFunction;
            var activeInstance = this;
            this.execute = function execute(object) {
                activeInstance.callback(object);
                delete cisco.appManager.privSuccessCallbacks[activeInstance.id];
                delete cisco.appManager.privFailureCallbacks[activeInstance.id];
            }
        };
    };

    STBAppManager.prototype.install = function(options) {
        // validate the passed in options object and return error through status code. 
        // Check to see if we need validate input or just pass on to lower layers.
        if (typeof options === "undefined" || typeof options.successCallback !== "function" || typeof options.failureCallback  !== "function" 
            || typeof options.appBundleURL !== "string" || typeof options.requestId !== "number") {
            console.log("argument missing/improper");
            return false;
        }
        // Call the intermediate javascript injected by the QT bindings.
        this.privSuccessCallbacks[options.requestId.toString()] = new cisco.appManager.PrivCallback(options.requestId.toString(), options.successCallback);
        this.privFailureCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(),options.failureCallback);
        window.__cisco_AppManager__.install({ requestId : options.requestId,
            appBundleURL: options.appBundleURL,
            successCallback : 'cisco.appManager.privSuccessCallbacks['+options.requestId.toString()+'].execute',
            failureCallback: 'cisco.appManager.privFailureCallbacks['+options.requestId.toString()+'].execute'
        });
        return true;
    };

    STBAppManager.prototype.launch = function(options) {
        // validate the passed in options object and return error through status code. 
        // Check to see if we need validate input or just pass on to lower layers.
        if (typeof options === "undefined" || typeof options.successCallback !== "function" || typeof options.failureCallback  !== "function" 
            || typeof options.appId !== "number" || typeof options.requestId !== "number") {
            console.log("argument missing/improper");
            return false;
        }
        // Call the intermediate javascript injected by the QT bindings.
        this.privSuccessCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(), options.successCallback);
        this.privFailureCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(),options.failureCallback);
        window.__cisco_AppManager__.launch({ requestId : options.requestId,
            appId: options.appId,
            successCallback : 'cisco.appManager.privSuccessCallbacks['+options.requestId.toString()+'].execute',
            failureCallback: 'cisco.appManager.privFailureCallbacks['+options.requestId.toString()+'].execute'
        });
        return true;
    };

    STBAppManager.prototype.list = function(options) {
        // validate the passed in options object and return error through status code. 
        // Check to see if we need validate input or just pass on to lower layers.
        if (typeof options === "undefined" || typeof options.successCallback !== "function" || typeof options.failureCallback  !== "function" 
            || typeof options.requestId !== "number") {
            console.log("argument missing/improper");
            return false;
        }
        // Call the intermediate javascript injected by the QT bindings.
        this.privSuccessCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(), options.successCallback);
        this.privFailureCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(),options.failureCallback);
        window.__cisco_AppManager__.list({ requestId : options.requestId,
            successCallback : 'cisco.appManager.privSuccessCallbacks['+options.requestId.toString()+'].execute',
            failureCallback: 'cisco.appManager.privFailureCallbacks['+options.requestId.toString()+'].execute'
        });
        return true;
    };

    STBAppManager.prototype.destroy = function(options) {
        // validate the passed in options object and return error through status code. 
        // Check to see if we need validate input or just pass on to lower layers.
        if (typeof options === "undefined" || typeof options.successCallback !== "function" || typeof options.failureCallback  !== "function" 
            || typeof options.appId !== "number" || typeof options.requestId !== "number") {
            console.log("argument missing/improper");
            return false;
        }
        // Call the intermediate javascript injected by the QT bindings.
        this.privSuccessCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(), options.successCallback);
        this.privFailureCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(),options.failureCallback);
        window.__cisco_AppManager__.destroy({ requestId : options.requestId,
            appId: options.appId,
            successCallback : 'cisco.appManager.privSuccessCallbacks['+options.requestId.toString()+'].execute',
            failureCallback: 'cisco.appManager.privFailureCallbacks['+options.requestId.toString()+'].execute'
        });
        return true;
    };

    STBAppManager.prototype.uninstall = function(options) {
        // validate the passed in options object and return error through status code. 
        // Check to see if we need validate input or just pass on to lower layers.
        if (typeof options === "undefined" || typeof options.successCallback !== "function" || typeof options.failureCallback  !== "function" 
            || typeof options.appId !== "number" || typeof options.requestId !== "number") {
            console.log("argument missing/improper");
            return false;
        }
        // Call the intermediate javascript injected by the QT bindings.
        this.privSuccessCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(), options.successCallback);
        this.privFailureCallbacks[options.requestId.toString()] = new this.PrivCallback(options.requestId.toString(),options.failureCallback);

        window.__cisco_AppManager__.uninstall({ requestId : options.requestId,
            appId: options.appId,
            successCallback : 'cisco.appManager.privSuccessCallbacks['+options.requestId.toString()+'].execute',
            failureCallback: 'cisco.appManager.privFailureCallbacks['+options.requestId.toString()+'].execute'
        });
        return true;
    };

    // Create the "cisco" namespace in the global scope it it does not exist.
    window.cisco = window.cisco || {};
    window.cisco.appManager = new STBAppManager();
}());
