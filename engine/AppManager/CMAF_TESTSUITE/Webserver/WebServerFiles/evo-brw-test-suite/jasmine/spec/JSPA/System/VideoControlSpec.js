describe("JSPA Video Control", function() {
    beforeEach(function() {
    });
    afterEach(function() {
    });

    it("validates videoResolution getter property", function(done) {
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toBeInRange(0, 7);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
    });

    it("validates videoAspectRatio getter property", function(done) {
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).toBeInRange(0, 3);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
    });

    it("validates videoOutputPrimary getter property", function(done) {
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).toBeInRange(0, 4);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
    });

    it("validates videoFormat getter property", function(done) {
        window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toBeInRange(0, 6);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
    });

    xit("validates videoResolution setter for RES_1080p", function(done) {
        // currently we are not supporting 1080p format, only 1080i is supported
        var videoResolution = 1;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(obj.RES_1080p);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoResolution setter for const integer value 1 (RES_1080p)", function(done) {
        // currently we are not supporting 1080p format, only 1080i is supported
        var videoResolution = 1;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(videoResolution);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution setter for RES_1080i", function(done) {
        var videoResolution = 2;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(obj.RES_1080i);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution setter for const integer value 2 (RES_1080i)", function(done) {
        var videoResolution = 2;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(videoResolution);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution setter for RES_720p", function(done) {
        var videoResolution = 3;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(obj.RES_720p);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution setter for const integer value 3 (RES_720p)", function(done) {
        var videoResolution = 3;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(videoResolution);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution setter for RES_576p", function(done) {
        var videoResolution = 4;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(obj.RES_576p);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution setter for const integer value 4 (RES_576p)", function(done) {
        var videoResolution = 4;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(videoResolution);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoResolution setter for videoResolution RES_AUTO", function(done) {
        var videoResolution = 5;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(obj.RES_AUTO);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoResolution setter for const integer value 5 (RES_AUTO)", function(done) {
        var videoResolution = 5;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(videoResolution);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoResolution setter for RES_TV_PREFERRED", function(done) {
        var videoResolution = 6;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(obj.RES_TV_PREFERRED);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoResolution setter for const integer value 6 (RES_TV_PREFERRED)", function(done) {
        var videoResolution = 6;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(videoResolution);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoOutputPrimary setter for OUTPUT_HDMI", function(done) {
        var videoOutputPrimary = 1;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).toEqual(obj.OUTPUT_HDMI);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoOutputPrimary setter for const integer value 1 (OUTPUT_HDMI)", function(done) {
        var videoOutputPrimary = 1;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).toEqual(videoOutputPrimary);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoAspectRatio setter for ASPECT_RATIO_16_9", function(done) {
        var videoAspectRatio = 1;
        var jsonObj = {"videoAspectRatio":videoAspectRatio,
                        "videoFormat":1
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).toEqual(obj.ASPECT_RATIO_16_9);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoAspectRatio setter for const integer value 1 (ASPECT_RATIO_16_9)", function(done) {
        var videoAspectRatio = 1;
        var jsonObj = {"videoAspectRatio":videoAspectRatio,
                        "videoFormat":1
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).toEqual(videoAspectRatio);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoAspectRatio setter for ASPECT_RATIO_4_3", function(done) {
        var videoAspectRatio = 2;
        // video_format should not be pillar_box for this, hence setting to pan_scan
        var jsonObj = {"videoAspectRatio":videoAspectRatio,
                        "videoFormat":1
                    };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).toEqual(obj.ASPECT_RATIO_4_3);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoAspectRatio setter const integer value 2 (ASPECT_RATIO_4_3)", function(done) {
        var videoAspectRatio = 2;
        // video_format should not be pillar_box for this, hence setting to pan_scan
        var jsonObj = {"videoAspectRatio":videoAspectRatio,
                        "videoFormat":1
                    };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).toEqual(videoAspectRatio);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter for TV_FORMAT_PAN_SCAN", function(done) {
        var videoFormat = 1;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(obj.TV_FORMAT_PAN_SCAN);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter for const integer value 1 (TV_FORMAT_PAN_SCAN)", function(done) {
        var videoFormat = 1;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(videoFormat);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter for TV_FORMAT_LETTER_BOX", function(done) {
        var videoFormat = 2;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(obj.TV_FORMAT_LETTER_BOX);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter for const integer value 2 (TV_FORMAT_LETTER_BOX)", function(done) {
        var videoFormat = 2;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(videoFormat);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter for TV_FORMAT_PILLER_BOX", function(done) {
        var videoFormat = 3;
        // aspect_ratio should not be 4_9 for this, hence setting 16_9
        var jsonObj = {"videoFormat":videoFormat,
                        "videoAspectRatio":1
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(obj.TV_FORMAT_PILLER_BOX);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter for const integer value 3 (TV_FORMAT_PILLER_BOX)", function(done) {
        var videoFormat = 3;
        // aspect_ratio should not be 4_9 for this, hence setting 16_9
        var jsonObj = {"videoFormat":videoFormat,
                        "videoAspectRatio":1
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(videoFormat);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoFormat setter for TV_FORMAT_ZOOM", function(done) {
        //currently not supported
        var videoFormat = 4;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(obj.TV_FORMAT_ZOOM);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoFormat setter for const integer value 4 (TV_FORMAT_ZOOM)", function(done) {
        //currently not supported
        var videoFormat = 4;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(videoFormat);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter TV_FORMAT_FULL_SCREEN", function(done) {
        var videoFormat = 5;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(obj.TV_FORMAT_FULL_SCREEN);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat setter for const integer value 5 (TV_FORMAT_FULL_SCREEN)", function(done) {
        var videoFormat = 5;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(videoFormat);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates Video Control setter for more than one attribute", function(done) {
        var videoAspectRatio = 1;
        var videoFormat = 1;

        var jsonObj = { "videoAspectRatio": videoAspectRatio,
                        "videoFormat":videoFormat
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toEqual(videoFormat);
                expect(obj.videoAspectRatio).toEqual(videoAspectRatio);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio", "videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates Video Control setter for All attributes", function(done) {
        var videoAspectRatio = 1;
        var videoOutputPrimary = 1;
        var videoResolution = 3;
        var videoFormat = 5;
        
        var jsonObj =   {   "videoAspectRatio": videoAspectRatio, 
                            "videoOutputPrimary":videoOutputPrimary,
                            "videoResolution":videoResolution,
                            "videoFormat":videoFormat
                        };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toEqual(videoResolution);
                expect(obj.videoOutputPrimary).toEqual(videoOutputPrimary);
                expect(obj.videoAspectRatio).toEqual(videoAspectRatio);
                expect(obj.videoFormat).toEqual(videoFormat);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            });
        }
        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoResolution-RES_1080p to be const integer", function(done) {
        // currently we are not supporting 1080p format, only 1080i is supported
        var videoResolution = 1;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution-RES_1080i to be const integer", function(done) {
        var videoResolution = 2;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution-RES_720p to be const integer", function(done) {
        var videoResolution = 3;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution-RES_576p to be const integer", function(done) {
        var videoResolution = 4;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });
   
    xit("validates videoResolution-RES_TV_PREFERRED to be const integer", function(done) {
        var videoResolution = 6;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoAspectRatio-ASPECT_RATIO_16_9 to be const integer", function(done) {
        var videoAspectRatio = 1;
        var jsonObj = {"videoAspectRatio":videoAspectRatio,
                        "videoFormat":1
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoOutputPrimary-OUTPUT_HDMI to be const integer", function(done) {
        var videoOutputPrimary = 1;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoAspectRatio-ASPECT_RATIO_4_3 to be const integer", function(done) {
        var videoAspectRatio = 2;
        // video_format should not be pillar_box for this, hence setting to pan_scan
        var jsonObj = {"videoAspectRatio":videoAspectRatio,
                        "videoFormat":1
                    };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat-TV_FORMAT_PAN_SCAN to be const integer", function(done) {
        var videoFormat = 1;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat-TV_FORMAT_LETTER_BOX to be const integer", function(done) {
        var videoFormat = 2;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat-TV_FORMAT_PILLER_BOX to be const integer", function(done) {
        var videoFormat = 3;
        // aspect_ratio should not be 4_9 for this, hence setting 16_9
        var jsonObj = {"videoFormat":videoFormat,
                        "videoAspectRatio":1
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat-TV_FORMAT_FULL_SCREEN to be const integer", function(done) {
        var videoFormat = 5;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoOutputPrimary setter for OUTPUT_COMPOSITE", function(done) {
        // uncomment and run , output will be visible on SD port not on HD port
        var videoOutputPrimary = 2;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).toEqual(obj.OUTPUT_COMPOSITE);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoOutputPrimary setter for const integer value 2 (OUTPUT_COMPOSITE)", function(done) {
        // uncomment and run , output will be visible on SD port not on HD port
        var videoOutputPrimary = 2;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).toEqual(videoOutputPrimary);
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    xit("validates videoOutputPrimary-OUTPUT_COMPOSITE to be const integer", function(done) {
        // uncomment and run , output will be visible on SD port not on HD port
        var videoOutputPrimary = 2;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).toBeNumber();
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates in case of set/get of videoResolution-RES_1080i, other Attr to be undefined", function(done) {
        var videoResolution = 2;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoOutputPrimary).not.toBeDefined(); 
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoResolution"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates in case of set/get of videoOutputPrimary-OUTPUT_COMPOSITE, other Attr to be undefined", function(done) {
        var videoOutputPrimary = 1;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoResolution).not.toBeDefined(); 
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoOutputPrimary"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates in case of set/get of videoAspectRatio-ASPECT_RATIO_16_9, other Attr to be undefined", function(done) {
        var videoAspectRatio = 1;
        var jsonObj = {"videoAspectRatio":videoAspectRatio,
                        "videoFormat":1
                      };
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoFormat).not.toBeDefined(); 
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoAspectRatio"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates in case of set/get of videoFormat-TV_FORMAT_PAN_SCAN, other Attr to be undefined", function(done) {
        var videoFormat = 1;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(100).toEqual(1);
            done();
        }

        function setterSuccessCB() {
            window.cisco.device.get("VideoControl", function(obj) {
                //Success Callback
                expect(obj.videoAspectRatio).not.toBeDefined(); 
                done();
            }, 
            function(err) {
                //Error Callback
                expect("errorCallback").notToCall("error code " + err.code);
                done();
            }, ["videoFormat"]);
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoFormat set, for out of range [1-5] values", function(done) {
        var videoFormat = 6;
        var jsonObj = {"videoFormat":videoFormat};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }

        function setterSuccessCB() {
            expect(100).toEqual(1);
            done();
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoResolution set, for out of range [1-6] values", function(done) {
        var videoResolution = 7;
        var jsonObj = {"videoResolution":videoResolution};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }

        function setterSuccessCB() {
            expect(100).toEqual(1);
            done();
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoOutputPrimary set, for out of range [1-3] values", function(done) {
        var videoOutputPrimary = 4;
        var jsonObj = {"videoOutputPrimary":videoOutputPrimary};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }

        function setterSuccessCB() {
            expect(100).toEqual(1);
            done();
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });

    it("validates videoAspectRatio set, for out of range [1-2] values", function(done) {
        var videoAspectRatio = 3;
        var jsonObj = {"videoAspectRatio":videoAspectRatio};
        
        function setterErrorCB(err) {
            expect(err.code).toEqual(err.INVALID_VALUE);
            done();
        }

        function setterSuccessCB() {
            expect(100).toEqual(1);
            done();
        }

        window.cisco.device.set("VideoControl", jsonObj, setterSuccessCB, setterErrorCB);
    });
});
