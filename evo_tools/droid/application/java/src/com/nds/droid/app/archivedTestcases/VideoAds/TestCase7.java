/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Video Ads
 *  File Name               :  TestCase2.java
 *  Description             : Reboot then Play local video asset by HTTP player.
 *  Author                  :  Jerry Li
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.VideoAds;

/* Frame work classes */
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Helper Classes */
import com.nds.droid.app.helper.ParameterExtractor;

/* epg Package */
import com.nds.epg.epgads.AdAsset;
import com.nds.epg.epgads.AdException;
import com.nds.epg.epgads.AdManager;
import com.nds.epg.epgads.AdAcquisitionStatusListener;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamType;


/* core Package */
import com.nds.core.media.Asset;
import com.nds.core.media.HTTPSessionParameters;
import com.nds.core.media.MediaException;
import com.nds.core.media.Session;
import com.nds.core.media.SessionEvent;
import com.nds.core.media.SessionListener;
import com.nds.core.media.Stream;
import com.nds.core.media.StreamEvent;
import com.nds.core.media.StreamListener;
import com.nds.core.media.PlayerBufferStatus;




/* Test steps:
* 1. Reboot.
* 2.get local Vdieo asset URL. 
* 3.Play the Video Ads asset. 
*/ 
public class TestCase7 extends TestCaseEx implements SessionListener,StreamListener{

    public final int VIDEOAD_TIMER_OFFSET = VideoAdsSuite.VIDEO_TIMEOUT;

    TestCaseParam tcp = null;
    private int testCaseResult = FAIL;

    private byte SessionStatus = VideoAdsSuite.SESSION_NONE;
    
    private String videoADURL = null;

    private Session session;
 
    private Stream stream = null;
    
    private AdManager adManage = null;
    
    boolean isGetVideoURL = false;
        

    public boolean init(String sequenceId, TestCaseParam param) {

        
    	TestLog.debug("Inside init");
        setReboot();

        return true;
        
    }

    public void execute() {

        TestLog.debug("Inside execute");  

        
        isGetVideoURL = isVideoADURLIntialized(); 

        if(isGetVideoURL)
        {
            try {
                    
                    setSessionState(VideoAdsSuite.SESSION_INIT);
                    Asset asset = new Asset();
                    asset.setURLString(videoADURL, Asset.URL_TYPE_HTTP);
                    TestLog.debug("videoADURL" + videoADURL);                
                    
                    HTTPSessionParameters httpSessionParam = new HTTPSessionParameters();

                    httpSessionParam.setSessionTimeOut(VideoAdsSuite.VIDEO_TIMEOUT);
                    
                    session = new Session();
                    session.addSessionListener(this);
                    session.startSession(asset, httpSessionParam);
                    setSessionState(VideoAdsSuite.SESSION_CREATION_IN_PROGRESS);

                    
                    
                    
                }catch(MediaException e){
            
                    TestLog.debug("MediaException in execute:" +e.getCode());                
                } 
        }
        
        TestLog.debug("exit execute");
        stall(VideoAdsSuite.VIDEO_TIMEOUT);
    }

        public void resume(String sequenceId, TestCaseParam param) {
        /* After reboot this method will be triggered first
         * if any initialization or listener registrations
         * required needs to be done here
         */
        
        tcp = param;
        
        TestLog.debug("Inside resume");

        videoADURL = ParameterExtractor.getStringParamValue(tcp, "localurl");

        adManage = AdManager.getInstance();
        adManage.initializeAdManager();
  

        stall(VideoAdsSuite.INIT_WAIT_TIME);
    }
    
    public void unInit() {

		TestLog.debug("Inside unInit");
        try{
            if (session != null) {
                session.stopSession();
                session.removeSessionListener(this);
                session = null;
            }

            if (adManage != null) {
                
                adManage = null;        
            }

            if (stream != null) { 
                
                stream.removeStreamListener(this);
                stream.stop(); 
                stream = null;          
            }

            
        }catch (MediaException e) {
                
                TestLog.debug("MediaException in uninit:" + e.getCode());

            }
        

        setResult(testCaseResult);  
        TestLog.debug("exit unInit");     
    }


    
    private boolean isVideoADURLIntialized() {
        boolean isVideoADURLIntialized = false;

        TestLog.debug("Inside isVideoADURLIntialized");

        if(videoADURL != null)
        {
            TestLog.debug("VideoAdsSuite.VIDEOADS_URL = " +videoADURL);
            
            isVideoADURLIntialized = true;
        }

        return isVideoADURLIntialized;
    }


    public void sessionCreated(SessionEvent event){
        
        TestLog.debug("sessionCreated");
        startPlayBack();

    }
    public void sessionEnded(SessionEvent event){

        TestLog.debug("sessionEnded");
        
        resetSession();
        stopPlayBack();
        
        TestLog.debug("sessionEnded");
    }

    public void sessionError(SessionEvent event){
        
        setSessionState(VideoAdsSuite.SESSION_FAILED);
        
        TestLog.debug("sessionError");
    }

    public void stopSession() {
        
        int curSessionState = SessionStatus;

        TestLog.debug("stopSession");

        switch (curSessionState) {
            
        case VideoAdsSuite.SESSION_CREATED:
            try {
                
                setSessionState(VideoAdsSuite.SESSION_STOP_IN_PROGRESS);
                if (session != null) {
                    session.removeSessionListener(this);
                    session.stopSession();
                    session = null;
                }
                
            } catch (MediaException e) {
                
                TestLog.debug("AdException" + e.getCode());

                resetSession();
            }
            break;
        }
    }

    private void resetSession() {

        TestLog.debug("in resetSession");

        if (session != null) {
            session.removeSessionListener(this);
            session = null;
        }
        
        setSessionState(VideoAdsSuite.SESSION_NONE);
    }

    public void setSessionState(byte Status){
        TestLog.debug("in setSessionState");
        
        SessionStatus = Status;     
    }
    
    public void speedChanged(StreamEvent event){
        
        TestLog.debug("in speedChanged");
    }

    public void positionChanged(StreamEvent event){
        
        TestLog.debug("in positionChanged");
    }

    public void modeChanged(StreamEvent event)
    {
        TestLog.debug("event.getMode()" + event.getMode());
        
        if (event.getMode() == Stream.STREAM_MODE_STOPPED_AT_END) {

            testCaseResult = PASS;  
            stopPlayBack();
            stopSession();
            
        }
        else if(event.getMode() == Stream.STREAM_MODE_PLAYING){
            
            TestLog.debug("Stream.STREAM_MODE_PLAYING");
        }
    }
    
    public void stopPlayBack(){

        TestLog.debug("stopPlayBack");
        
        try {
        
            if (stream != null) {
                
                stream.removeStreamListener(this);
                stream.stop();
                stream = null;
            }
            
        } catch (MediaException e) {
        
            TestLog.debug("stopPlayBack MediaException" + e.getCode());
        }   
        
    }
    
    public void startPlayBack() {

        TestLog.debug("startPlayBack");
            
        try{
            
            setSessionState(VideoAdsSuite.SESSION_CREATED);
 
            
            stream = session.tune(false);

            stream.addStreamListener(this);
			/*
			* play in normal speed, use play(1,1) the same as EPG.
			*/
            stream.play(1, 1);                
        }catch(MediaException e){
            
            TestLog.debug("startPlayBack MediaException" + e.getCode());         
        }
    }

    public void streamError(StreamEvent event){   
        
        TestLog.debug("in streamError error code: " + event.getErrorCode());
        TestLog.debug("in streamError mode: " + event.getMode());
        
    }

    public void bufferStatusChanged(PlayerBufferStatus status){ 
        TestLog.debug("bufferStatusChanged " +status);
    
    }
}

