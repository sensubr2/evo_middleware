// Create the "cisco" namespace in the global scope it it does not exist.
window.cisco = window.cisco || {};    
// Create the "cisco.prototype" namespace in the global scope it it does not exist.
window.cisco.prototype = window.cisco.prototype || {};
    
Object.defineProperty(window.cisco.prototype, 'MemoryProfile', {get:function() {
        return window.__ciscoBrowserMemoryProfile__;
    },
        configurable : false,
        writtable : false
});
