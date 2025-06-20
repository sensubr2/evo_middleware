
if (navigator.userAgent.indexOf("Windows") != -1) {
    console.log(navigator.userAgent);
    window.cisco = window.cisco || {};
    window.cisco.amp = window.cisco.amp || function(video_tag_id) {return document.getElementById(video_tag_id);}
    
    window.cisco.system = window.cisco.system || {};
    window.cisco.system.get = function(type, success, error) {
        setTimeout(function() {
            var stbInfo = function() {
                this.spdifAudioDelay = 2;
            };
            error(new stbInfo());
        }, 1000);
    }
}
