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
 *  File Name               :  VideoAdsSuite.java
 *  Author                  :  Jerry Li
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.VideoAds;

/* Helper Classes */
import com.nds.droid.app.helper.ParameterExtractor;

/* Frame work classes */
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class VideoAdsSuite extends Suite{

    /** The session status. */
    public static final byte SESSION_NONE = 1;

    public static final byte SESSION_INIT = 2;
    
    public static final byte SESSION_CREATION_IN_PROGRESS = 3;
    
    public static final byte SESSION_CREATED = 4;
    
    /** Indicates that session creation failed **/
    public static final byte SESSION_FAILED = 5;
    
    /** Indicates that session stop in progress **/
    public static final byte SESSION_STOP_IN_PROGRESS = 6;

    public static String VIDEOADS_URL;
	public static int INIT_WAIT_TIME;
	public static int VIDEO_TIMEOUT;
	public static int RECEIVE_WAIT_IIME;
	public static int VIDEOAD_ZONE_ID;
	public static String HTTPSERVER;
	public static int FFS_LENGTH;
	

    public void init(TestCaseParam param) {
        initializeParameters(param);

    }

    public void unInit() {

    }


    private void initializeParameters(TestCaseParam param) {
    
		TestLog.debug("enter VideoAds initializeParameters");
               
		VIDEOADS_URL=ParameterExtractor.getStringParamValue(
                param, "receivedurl");
		INIT_WAIT_TIME = ParameterExtractor.getIntParamValue(
                param, "init_wait_time");
		VIDEO_TIMEOUT = ParameterExtractor.getIntParamValue(
                param, "video_time_out");
		RECEIVE_WAIT_IIME = ParameterExtractor.getIntParamValue(
                param, "receive_time_out");
		VIDEOAD_ZONE_ID = ParameterExtractor.getIntParamValue(
                param, "zone_id");
		HTTPSERVER = ParameterExtractor.getStringParamValue(
                param, "httpserver");
		FFS_LENGTH = ParameterExtractor.getIntParamValue(
                param, "ffs_length");
		
		
            
    }
}


