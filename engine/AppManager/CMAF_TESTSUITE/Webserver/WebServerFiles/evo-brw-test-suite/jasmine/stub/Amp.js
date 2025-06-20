(function() {
        var STBAmp = function(video_tag_id) {
            this.amp_src = undefined;
            this.videoElement = document.getElementById(video_tag_id);

            if (this.videoElement !== undefined) {
                var bind = this.videoElement.getAttribute('data-bindToMain');
            } else {
                console.log("Could not find video_tag_id called " + video_tag_id + " in DOM.  You can only create AMP wrapper objects on valid video tags.");
            }
        };

        STBAmp.prototype.checkVideoTag = function() {
            if (!this.videoElement) {
                throw new Error("AMP's internal video_tag id not set properly/corrupted");
            }
        }

        function defineWritableProperties(obj, fields) {
            fields.forEach(function(fieldName) {
                var value = null
                Object.defineProperty(obj, fieldName, {
                    get: function() {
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

        function defineReadOnlyProperties(obj, fields) {
            fields.forEach(function(fieldName) {
                var value = null;
                Object.defineProperty(obj, fieldName, {
                    get: function() {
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
            "controls", "volume", "muted", "defaultMuted"
        ];
        var readOnlyFields = ["initialTime", "localName", "namespaceURI", "videoHeight",
            "videoWidth", "error", "currentSrc", "NETWORK_EMPTY", "NETWORK_IDLE",
            "NETWORK_LOADING", "NETWORK_NO_SOURCE", "networkState", "buffered", "HAVE_NOTHING",
            "HAVE_METADATA", "HAVE_CURRENT_DATA", "HAVE_FUTURE_DATA", "HAVE_ENOUGH_DATA",
            "readyState", "seeking", "duration", "startDate", "paused", "played", "seekable",
            "ended",
        ];

        defineWritableProperties(STBAmp.prototype, writableFields);
        defineReadOnlyProperties(STBAmp.prototype, readOnlyFields);

        Object.defineProperty(STBAmp.prototype, "src", {
                get: function() {
                    this.checkVideoTag();
                    return this.amp_src;
                },
                set: function(newSource) {
                    this.checkVideoTag();
                    this.amp_src = newSource;
                    this.videoElement.src = newSource;
                } //else {
                    //throw new Error("Undefined nativeObject used in src Setter. See console.");
               // }
            });

    STBAmp.prototype.canPlayType = function(playType) {
        if (typeof playType === "string") {
            this.checkVideoTag();
            return this.videoElement.canPlayType(type);
        } else {
            console.error("invalid argument");
        }
    };

    STBAmp.prototype.addEventListener = function(type, listener, useCapture) {
        // If useCapture === undefined, then it is treated as false. Do we need to do that? Don't think so
        this.checkVideoTag();
        return this.videoElement.addEventListener(type, listener, useCapture);
    };

    STBAmp.prototype.removeEventListener = function(type, listener, useCapture) {
        // If useCapture === undefined, then it is treated as false. Do we need to do that? Don't think so
        this.checkVideoTag();
        return this.videoElement.removeEventListener(type, listener, useCapture);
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
