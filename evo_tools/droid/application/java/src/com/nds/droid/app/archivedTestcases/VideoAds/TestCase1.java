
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
 *  File Name               :  TestCase3.java
 *  Description             :  acquire Video Ads from signal and play.
 *  Author                  :  Jerry Li
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.VideoAds;

/* Frame work classes */
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Helper Classes */
import com.nds.droid.app.helper.ServiceSelector;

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


/* This test case will:
 * 1.start Ads acquisition.
 * 2.when acquisitation finished, get Vdieo Ads asset URL. 
 * 3.Play the Video Ads asset. 
 */ 
public class TestCase1 extends TestCase implements AdAcquisitionStatusListener,SessionListener,StreamListener{

    private int testCaseResult = FAIL;

    private byte SessionStatus = VideoAdsSuite.SESSION_NONE;
    
    private String videoADURL = null;

    private AdAsset adAsset = null;

    private Session session;

    private Stream stream = null;
    
    private AdManager adManage = null;
    
    boolean isGetVideoURL = false;
        
    public boolean init(String sequenceId, TestCaseParam param) {

        String assetVideoURL = null;
        String assetName = null;

        TestLog.debug("Inside init");


        adManage = AdManager.getInstance();
        adManage.initializeAdManager();

        
        stall(VideoAdsSuite.INIT_WAIT_TIME);
		TestLog.debug("exit init");

        return true;
    }

    public void execute() {

        TestLog.debug("Inside execute");        

        try
        {
            adManage.startAdAcquisition(this);
            TestLog.debug("startAdAcquisition");
            
        }catch(AdException e){
            TestLog.debug("AdException, e.getExceptionId() = " + e.getExceptionId());
        }

        stall(VideoAdsSuite.VIDEO_TIMEOUT + VideoAdsSuite.RECEIVE_WAIT_IIME);
		TestLog.debug("exit execute");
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
            
            if (adAsset != null) { 
                adAsset.setDisplayStatus(AdAsset.DISPLAY_STATUS_FINISHED);
                
                adAsset = null;             
            }
        }catch (MediaException e) {
                
                TestLog.debug("AdException" + e.getCode());

            }
            

        setResult(testCaseResult);  
    
        TestLog.debug("exit unInit");     
    }

    
    public void acquisitionStatusChanged (byte status){
        
        TestLog.debug("acquisitionStatusChanged: " + status);  


        

        if(status == this.STATUS_UPDATED)
        {
            isGetVideoURL = isVideoADURLIntialized(); 
            
            if(isGetVideoURL)
            {
                try {

                        if (adAsset != null) {
                            
                            TestLog.debug("setDisplayStatus");
                            adAsset.setDisplayStatus(AdAsset.DISPLAY_STATUS_STARTED);                   
                        }
                        
                        setSessionState(VideoAdsSuite.SESSION_INIT);
                        Asset asset = new Asset();
                        asset.setURLString(videoADURL, Asset.URL_TYPE_HTTP);
                        TestLog.debug("videoADURL: " + videoADURL);                
                        
                        HTTPSessionParameters httpSessionParam = new HTTPSessionParameters();
                        
                        httpSessionParam.setSessionTimeOut(VideoAdsSuite.VIDEO_TIMEOUT);
                        
                        session = new Session();
                        session.addSessionListener(this);
                        session.startSession(asset, httpSessionParam);
                        setSessionState(VideoAdsSuite.SESSION_CREATION_IN_PROGRESS);

   
                    }catch(MediaException e){
                
                         TestLog.debug("MediaException:" + e.getCode());               
                    } 
            }
            else
            {
                TestLog.debug("Can not find the asset, video url is null!");  
            }
        }

        
    }
    
    private boolean isVideoADURLIntialized() {
        boolean isVideoADURLIntialized = false;

        String assetVideoURL = null;
        String assetName = null;

        TestLog.debug("Inside isVideoADURLIntialized");
        TestLog.debug("adZoneId = " +VideoAdsSuite.VIDEOAD_ZONE_ID );
        
     
        try {
            
            adAsset = AdManager.getInstance().getAdAsset(VideoAdsSuite.VIDEOAD_ZONE_ID);
            
            if (adAsset != null && adAsset.getAssetType() == AdAsset.TYPE_VIDEO) {
                
                assetVideoURL = adAsset.getVideoURL();
                TestLog.debug("assetVideoURL = " +assetVideoURL );
                
                if (assetVideoURL != null && assetVideoURL.length() > VideoAdsSuite.FFS_LENGTH) {
                    
					/* 
					*format: ffs://videoasset.ts, the length of "ffs:// is 6"
					*/
                    assetName = assetVideoURL.substring(VideoAdsSuite.FFS_LENGTH);

                    videoADURL = VideoAdsSuite.HTTPSERVER + assetName;
                    TestLog.debug("videoADURL = " +videoADURL );
                    
                    isVideoADURLIntialized = true;                      
                }
            }
           
        } catch (AdException e) {            

            TestLog.debug("AdException, e.getExceptionId() = " + e.getExceptionId());
        }

        TestLog.debug("VideoAdsSuite.VIDEOADS_URL = " +videoADURL );
        
        isVideoADURLIntialized = true;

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
        
    }

    public void sessionError(SessionEvent event){
        
        setSessionState(VideoAdsSuite.SESSION_FAILED);
        resetSession();
        stopPlayBack();
        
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
            
            TestLog.debug("end stop play and session");
            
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
        
            TestLog.debug("AdException" + e.getCode());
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
            
            TestLog.debug("MediaException error" + e.getCode());            
        }
    }

    public void streamError(StreamEvent event){   
        
        TestLog.debug("in streamError error code: " + event.getErrorCode());
        TestLog.debug("in streamError mode: " + event.getMode());       
        
    }

    public void bufferStatusChanged(PlayerBufferStatus status){   
    
    }
}



