(function() {
    var requestId = 0;
    var privSuccessCallbacks = {};
    var privFailureCallbacks = {};
    var signalSlotsConnected = false;
    
    function getNewRequestId() {
        if(requestId+1 == requestId) {
            requestId = 0; // Reached JS limit. Reset to 0.
        } else {
            requestId = requestId+1;
        }
        return requestId;
    }
        
    function validateRequestId(reqId) {
        if ((Object.keys(privSuccessCallbacks)).indexOf(reqId) > -1) {
            console.log("requestId is similar to previous requestId");                    
            throw new Error("requestId is similar to previous requestId");
        } 
    }    
    
    function errorCallbackSlot(reqId, json) {
        privFailureCallbacks[reqId].execute(json);
    }    

    function successCallbackSlot(reqId, json) {
        privSuccessCallbacks[reqId].execute(json);
    }    

    function connectSignalSlots() { // Call this only when window.__cisco_FileSystem__ is ready
        if(!signalSlotsConnected) {
            window.__cisco_FileSystem__.sigErrorJson.connect(errorCallbackSlot);     
            window.__cisco_FileSystem__.sigSuccessJson.connect(successCallbackSlot);            
            window.__cisco_FileSystem__.sigSuccessJsonArray.connect(successCallbackSlot);         

            signalSlotsConnected = true;
        }
    }    

    function PrivCallbackInfo(id, callbackFunction) {
        this.id = id;
        this.callback = callbackFunction;
        var activeInstance = this;
        this.execute = function execute(object) {
            activeInstance.callback(object);
            delete privSuccessCallbacks[activeInstance.id];
            delete privFailureCallbacks[activeInstance.id];
        }
    };
   
    function STBFileSystem() {
        this.FileType = {};
        this.FileType.FOLDER = 1;
        this.FileType.FILE = 2;
    };

    STBFileSystem.prototype.getFileCount  = function(options, successCallback, errorCallback) {
        // validate the passed input options object and throw TypeError in case of error
        // Check to see if we need validate input or just pass on to lower layers
        if (typeof options === "undefined" || typeof successCallback !== "function" || typeof errorCallback  !== "function" 
            || typeof options.path !== "string") {
            console.log("argument missing/improper");
            throw new TypeError("argument missing/improper");    
            return;          
        }

        var reqId = getNewRequestId();
        validateRequestId(reqId.toString());        

        privSuccessCallbacks[reqId.toString()] = new PrivCallbackInfo(reqId.toString(), successCallback);
        privFailureCallbacks[reqId.toString()] = new PrivCallbackInfo(reqId.toString(), errorCallback);
        // Call the intermediate javascript injected by the QT bindings  
        connectSignalSlots();        
        window.__cisco_FileSystem__.getFileCount({ path : options.path,
            requestId : reqId.toString()
        });
    };
    
    STBFileSystem.prototype.getFiles  = function(options, successCallback, errorCallback) {
        // validate the passed input options object and throw TypeError in case of error
        // Check to see if we need validate input or just pass on to lower layers
        if (typeof options === "undefined" || typeof successCallback !== "function" || typeof errorCallback  !== "function" 
            || typeof options.path !== "string") {
            console.log("argument missing/improper");
            throw new TypeError("argument missing/improper");  
            return;            
        }
        
        var strtIndx = null;
        var cnt = null;
        
        // Check optional inputs
        if (typeof options.startIndex !== "undefined") {
            if (typeof options.startIndex !== "number") {
                console.log("argument missing/improper");
                throw new TypeError("argument missing/improper");  
                return;                
            } else {
                strtIndx = options.startIndex;
            }
        }
        if (typeof options.count !== "undefined") {
            if (typeof options.count !== "number") {
                console.log("argument missing/improper");
                throw new TypeError("argument missing/improper");  
                return;                
            } else {
                cnt = options.count;
            }
        }        

        var reqId = getNewRequestId();
        validateRequestId(reqId.toString());        

        privSuccessCallbacks[reqId.toString()] = new PrivCallbackInfo(reqId.toString(), successCallback);
        privFailureCallbacks[reqId.toString()] = new PrivCallbackInfo(reqId.toString(), errorCallback);
        // Call the intermediate javascript injected by the QT bindings
        connectSignalSlots();
        window.__cisco_FileSystem__.getFiles({ path : options.path, startIndex : strtIndx, count : cnt,
            requestId : reqId.toString()
        });
    };
  
    // Create the "cisco" namespace in the global scope it it does not exist
    window.cisco = window.cisco || {};
    window.cisco.fileSystem = new STBFileSystem();
}());
