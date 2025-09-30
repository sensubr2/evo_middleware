/**
 *
 * Type        : USER SCRIPT
 * JS File     : TrackList.js
 * Discription : This is a implicit object that injects inbound audio and text track list into HTML5 video element.
 *
 **/

(function() {
    var audioTracks = [],
        textTracks  = [];

    function createPluginObject() {
        var thePlugin;
        if (undefined == document.getElementById("__$NDS$_TrackList")){
            thePlugin = document.createElement('object');
            thePlugin.id = '__$NDS$_TrackList';
            thePlugin.setAttribute('type','application/NDS-JS-EXT-TrackList');
            thePlugin.setAttribute('width', '0');
            thePlugin.setAttribute('height', '0');
            thePlugin.setAttribute('_onstatechange',
                'document.getElementById("__$NDS$_TrackList").childInstance.onStateEventHandler();');
            thePlugin.childInstance = new TrackListPrivateClass(thePlugin);
        }else{
            thePlugin = document.getElementById("__$NDS$_TrackList");
        }
        return thePlugin;
    }
    /*
    *  Private Class Definition
    */
    function TrackListPrivateClass(thePlugin) {
        /*constructor*/
        this.thePluginIns = thePlugin;
    };
    TrackListPrivateClass.prototype.initVideoElement = function() {
        var videoObj = undefined;
        var isTrackInitialized = false;
        tagList = document.getElementsByTagName("video");
        if(tagList.length > 0 ){
            videoObj = tagList[0];
            if( videoObj ){
                var pvtClassObj = this;
                videoObj.addEventListener("loadstart", resetTrackInfo, false);
                /* AudioTrack properties */
                videoObj.__defineGetter__("audioTracks", function() {
                    /* Add AudioTrack list in media element object */
                    pvtClassObj.addAudioTrackList(audioTracks);
                    /* Define getTrackById() method for AudioTrack*/
                    audioTracks.getTrackById = function(id) {
                        var trackObj = undefined;
                        for (var i=0; i<audioTracks.length; i++){
                            if(audioTracks[i].id==id){
                                trackObj = audioTracks[i];
                            }
                        }
                        return trackObj;
                    }
                    return audioTracks;
                });
                /* TextTrack properties */
                videoObj.__defineGetter__("textTracks", function() {
                    /* Add TextTrack list in media element object */
                    pvtClassObj.addTextTrackList(textTracks);
                    /* Define getTrackById() method for TextTrack*/
                    textTracks.getTrackById = function(id) {
                        var trackObj = undefined;
                        for (var i=0; i<textTracks.length; i++){
                            if(textTracks[i].id==id){
                                trackObj = textTracks[i];
                            }
                        }
                        return trackObj;
                    }
                    return textTracks;
                });
                isTrackInitialized = true;
            }
        }
        /* Notify the native tracklist updated */
        this.thePluginIns.trackListReady(isTrackInitialized);
    };

    TrackListPrivateClass.prototype.onStateEventHandler = function() {
        this.initVideoElement();
    };

    TrackListPrivateClass.prototype.addAudioTrackList = function(trackArray) {
        if (0 == trackArray.length) {
            var trackLength = this.thePluginIns.getAudioTrackLength();
            if (trackLength) {
                for (var i=0; i<trackLength; i++) {
                    trackArray[i] = this.thePluginIns.getAudioTrackObj(i);
                }
            }
        }
    };

    TrackListPrivateClass.prototype.addTextTrackList = function(trackArray) {
        if (0 == trackArray.length) {
            var trackLength = this.thePluginIns.getTextTrackLength();
            if (trackLength) {
                for (var i=0; i<trackLength; i++) {
                    trackArray[i] = this.thePluginIns.getTextTrackObj(i);
                }
            }
        }
    };

    function resetTrackInfo(event) {
        audioTracks = [];
        textTracks = [];
    }

    function trackListInit() {
        try{
            var trackListPlugin = createPluginObject();

            /* Attach Tracklist Plugin to the body element*/
            document.body.appendChild(trackListPlugin);

            /* Register for Native Event Notification */
            trackListPlugin.registerEventHandler(true);

            /* If video element object exists, initialize it */
            trackListPlugin.childInstance.initVideoElement();
        }catch(e){
            //TODO: just ignore and proceed
        }
    }
    /*
     *   Main Execution
     */
    try{
        if(document.body != null){
            trackListInit();
        }else{
            document.addEventListener("DOMContentLoaded", trackListInit, false);
        }
    }catch(e){
         //TODO: Needs atleast a Debug print reporting failure
    }
}());
