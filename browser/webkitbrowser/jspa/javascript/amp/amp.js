(function(){
//CODE INJECTION, DONT REMOVE THESE LINES
//include "AMP.js"
//END OF CODE INJECTION

    var STBAmp = function(video_tag_id) {
        this.nativeObject = undefined;
        this.amp_src = undefined;
        this.amp_textTracks = undefined;
        this.amp_audioTracks = undefined;

        this.videoElement = document.getElementById(video_tag_id);

        if (this.videoElement !== undefined) {
            var bind = this.videoElement.getAttribute('data-bindToMain');
            if (bind === null || bind === "true") {
                this.nativeObject = window.__cisco_AMP__.main;
            } else {
                this.nativeObject = window.__cisco_AMP__.pip;
            }
        } else {
            console.log("Could not find video_tag_id called " + video_tag_id + " in DOM.  You can only create AMP wrapper objects on valid video tags.");
            throw new Error("Could not find video_tag_id called " + video_tag_id + " in DOM.  You can only create AMP wrapper objects on valid video tags.");
        }
    };

    //STBAmp.prototype = new AMP();

    STBAmp.prototype.checkVideoTag = function() {
        if (!this.videoElement) {
            throw new Error("AMP's internal video_tag id not set properly/corrupted");
        }
    }

     function defineWritableProperties(obj, fields) {
        fields.forEach(function(fieldName){
            var value = null
            Object.defineProperty(obj, fieldName, {
                get: function(){
                    this.checkVideoTag();
                    return this.videoElement[fieldName];
                },
                set: function(newValue) {
                    this.checkVideoTag();
                    this.videoElement[fieldName] = newValue;
                }
            });
        })
    }

    function defineReadOnlyProperties(obj, fields){
        fields.forEach(function(fieldName){
            var value = null
            Object.defineProperty(obj, fieldName, {
                get: function(){
                    this.checkVideoTag();
                    return this.videoElement[fieldName];
                }
            });
        })
    }

    var writableFields = ["accessKey", "contentEditable", "dir", "draggable", "hidden",
        "id", "lang", "spellcheck", "style", "tabIndex", "title", "translate", "height",
        "poster", "prefix", "textContent", "width", "crossOrigin", "preload", "currentTime",
        "defaultPlaybackRate", "playbackRate", "autoplay", "loop", "mediaGroup", "controller",
        "controls", "volume", "muted", "defaultMuted"];
    var readOnlyFields = ["initialTime",  "localName", "namespaceURI", "videoHeight",
        "videoWidth", "error", "currentSrc", "NETWORK_EMPTY", "NETWORK_IDLE",
        "NETWORK_LOADING", "NETWORK_NO_SOURCE", "networkState", "buffered", "HAVE_NOTHING",
        "HAVE_METADATA", "HAVE_CURRENT_DATA", "HAVE_FUTURE_DATA", "HAVE_ENOUGH_DATA",
        "readyState", "seeking", "duration", "startDate", "paused", "played", "seekable",
        "ended", ];

    defineWritableProperties(STBAmp.prototype, writableFields);
    defineReadOnlyProperties(STBAmp.prototype, readOnlyFields);

    // [LK] - Add this line???
    //STBAmp.prototype.constructor = STBAmp();

    Object.defineProperty(STBAmp.prototype, "src", {
        get: function(){
            return this.amp_src;
        },
        set: function(newSource) {
            if (this.nativeObject !== undefined) {
                this.nativeObject.sourceChanged();
                this.amp_src = newSource;
                if (this.nativeObject === __cisco_AMP__.main) {

	            /*
                 *
                 * As of now this part is commented because, if URL is
                 * dvb://AB.BC.AB?bindToMain=true then service id is
                 * getting passed to lower layers as "AB?bindToMain=true"
                 * which is invalid. This will be taken care of while
                 * doing the full implementation
                 *
                 *
                 *  if (-1 == newSource.indexOf("?")) {
                 *      newSource += "?bindToMain=true";
                 *  } else {
                 *      newSource += "&bindToMain=true";
                 *  }
                 *
                 */
                }
                this.videoElement.src = newSource;
            } else {
                console.log("Undefined nativeObject used in src Setter. If video tag was valid, nativeObject would be too.");
                console.log("If not, STBAmp constructor itself would have fired off an error. So should not be here");
                throw new Error("Undefined nativeObject used in src Setter. See console.");
            }
        }
    });

    STBAmp.prototype.canPlayType = function(type) {
        this.checkVideoTag();
        return this.videoElement.canPlayType(type);
    };

    STBAmp.prototype.fastSeek = function(time) {
        console.warn("AMP: When last tested, fastSeek() was not supported by webkit-CMC");
        this.checkVideoTag();
        return this.videoElement.fastSeek(time);
    };

    Object.defineProperty(STBAmp.prototype, "textTracks", {
        get: function(){
            if (this.nativeObject !== undefined) {
                return this.nativeObject.textTracks;
            } else {
	            console.log("textTracks attribute getter not implemented!!!");
	            throw new Error("textTracks attribute getter not implemented!!!");
            }
        },
        set: function(newSource) {
            console.log("textTracks attribute settter not implemented!!!");
            throw new Error("textTracks attribute setter not implemented!!!");
        }
    });

    Object.defineProperty(STBAmp.prototype, "audioTracks", {
        get: function(){
            if (this.nativeObject !== undefined) {
                return this.nativeObject.audioTracks;
            } else {
	            console.log("audioTracks attribute getter not implemented!!!");
	            throw new Error("audioTracks attribute getter not implemented!!!");
            }
        },
        set: function(newSource) {
            console.log("audioTracks attribute settter not implemented!!!");
            throw new Error("audioTracks attribute setter not implemented!!!");
        }
    });

    STBAmp.prototype.addEventListener = function(type, listener, useCapture) {
        // If useCapture === undefined, then it is treated as false. Do we need to do that? Don't think so
        this.checkVideoTag();
        return this.videoElement.addEventListener(type, listener, useCapture);
    };

    STBAmp.prototype.removeEventListener = function(type, listener, useCapture) {
        // If useCapture === undefined, then it is treated as false. Do we need to do that? Don't think so
        this.checkVideoTag();
        return this.videoElement.removeEventListener (type, listener, useCapture);
    };

    STBAmp.prototype.play = function() {
        this.checkVideoTag();
        this.videoElement.play();
    };

    STBAmp.prototype.pause = function() {
        this.checkVideoTag();
        this.videoElement.pause();
    };

    STBAmp.prototype.load = function() {
        this.checkVideoTag();
        this.videoElement.load();
    };

    // Create the "cisco" namespace in the global scope it it does not exist.
    window.cisco = window.cisco || {};
    // EPG should use "window.cisco.amp" to call methods on the "STBAmp"
    window.cisco.amp = STBAmp;

}());
