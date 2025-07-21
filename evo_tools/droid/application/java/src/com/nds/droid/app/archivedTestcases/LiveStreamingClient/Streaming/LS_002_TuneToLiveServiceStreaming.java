/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  LiveStreaming
 *  File Name               :  LS_002_TuneToLiveServiceStreaming.java
 *  Author                  :  Asif Kamal
 *	Date					:  01/16/2014
 *****************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingClient.Streaming;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientSuite;
import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientHelper.LiveStreamingClientHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.SACStatus;

/*
 *Create service list, take any service and tune to Live Streaming and after streaming started,
 *wait upto 1 min to check that streaming is happening properly
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get SAC status from LiveStreamingHelper
 *if SAC status is success, then create service list
 *tune to any service, wait for getting stream started notification
 *once stream started wait for 1 min to see that streaming is happening properly
 *pass the testcase if stream started successfully.
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class LS_002_TuneToLiveServiceStreaming extends TestCase 
	implements StreamStateListener, TimerListener {

	private String testCaseName = "LS_002_TuneToLiveServiceStreaming";
	private LiveStreamingClientHelper liveStreamingHelper = null;
	private SACStatus sacStatus = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList serviceList = null;
	private DVBService service = null;
	private StreamManager streamManager = null;
	private TimerManager timerManager = null;
	private boolean streamStarted;
	private boolean result;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + "  init() : start ");
		boolean status = false;
		try {
			liveStreamingHelper = new LiveStreamingClientHelper();
			sacStatus = liveStreamingHelper.getSacStatus();
			
			if(sacStatus != null) {
				if(sacStatus.getStatus() == SACStatus.SAC_STATUS_SUCCESS) {
					TestLog.info("SAC status : "+sacStatus.getStatus());
					status = true;
				} else {
					/*FAIL THE TEST CASE */
					TestLog.info("SAC status is other than SAC_STATUS_SUCCESS "+sacStatus.getStatus());
				}
			} else {
				/*FAIL THE TEST CASE */
				TestLog.info("SAC status is null");
			}		
		} catch (DiagnosticsException e) {
			TestLog.info("DiagnosticsException in init");
		} 
		TestLog.info(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog.info(testCaseName + "  execute() : start ");
		/*
		 *creating the DVB service list 
   	  	*/
   	 	try {
   	 		serviceListHelper = new ServiceListHelper();
			serviceList =  serviceListHelper
						.getServiceListWithAllServices();
			 if ((serviceList != null)
	    			 && (serviceList.size() > LiveStreamingClientSuite.ZERO_VALUE_MASK)) {
	    		 TestLog.info("Service list size : " + serviceList.size());
	    		 
	    		 service = (DVBService) serviceList
             				.get(LiveStreamingClientSuite.ONE_INDEX_MASK);
	    		 streamManager = StreamManager.getInstance();
	    		 streamManager
 					.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
	    		 TestLog.info("registering the streamStateListener");
	    		 if(service != null) {	
	    			 TestLog.info("service channel number : "+service.getServiceChannelNumber());
	    			 streamManager
	    			 	.tune(service.getServiceLocator()); 
	    			 TestLog.info("tuned for the normal service");
	    			 stall(LiveStreamingClientSuite.STALL_WAIT_TIME);
	    		 } else {
	    			 /*FAIL THE TEST CASE */
	    			 TestLog.info("Service null Testcase failed");
	    		 }
	    	 } else {
	    		 /*FAIL THE TEST CASE */
	    		 TestLog.info("Service lit is empty. Testcase failed");
	    	 }
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in execute");
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in execute");
		} catch (InvalidLocatorException e) {
			TestLog.info("InvalidLocatorException in execute");
		} catch (StreamException e) {
			TestLog.info("StreamException in execute");
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in execute");
		}
		TestLog.info(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog.info(testCaseName + "  unInit() : start");
		if(result)
			setResult(PASS);	
		else 
			setResult(FAIL);
		if(serviceList != null) {
			serviceList.destroy();
			serviceList = null;
		}	
		try {
			if(streamManager != null)
				streamManager.deRegisterListener(StreamStateListener.STREAM_STATE_LISTENER, this);
			if(timerManager != null)
				timerManager.deRegisterTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in uninit");
		} 
		liveStreamingHelper = null;
		sacStatus = null;
		serviceListHelper = null;
		service = null;
		streamManager = null;
		timerManager = null;
		TestLog.info(testCaseName + "  unInit() : end");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Inside streamStateChanged");
		if((streamType == StreamType.LIVE) 
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.info("Inside streamStateChanged : stream started");
			if(!streamStarted) {
				streamStarted = true;
				final int waitFor1Min = 1 * 60 * 1000;
				final int fiveSecForWaitTimeComplete = 5 * 1000;
				try {	
					/* 
					 *waiting for 1 min to see whether the streaming is happening properly.
					 */
						timerManager = TimerManager.getInstace();
						timerManager
							.registerTimerListener(this);
						stall(waitFor1Min+fiveSecForWaitTimeComplete);
						timerManager
							.setWaitTime(waitFor1Min);
				}catch (InvalidParameterException e) {
					TestLog.info("InvalidParameterException in streamStateChanged");
					stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
				} 
			}
		} 
		TestLog.info("Leaving streamStateChanged");	
	}

	public void waitTimeComplete() {
		/*
		 * callback after expiring timer
		 */
		TestLog.info("waitTimeComplete start");
		result = true;
		stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
		TestLog.info("waitTimeComplete end");
	}
}
