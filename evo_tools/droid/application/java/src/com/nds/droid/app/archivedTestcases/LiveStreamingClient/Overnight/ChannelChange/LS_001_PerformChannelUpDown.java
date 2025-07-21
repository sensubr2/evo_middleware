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
 *  File Name               :  LS_001_PerformChannelUpDown.java (Overnight scenario)
 *  Author                  :  Babu Gowda
 *	Date					:  10/11/2014
 *****************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingClient.Overnight.ChannelChange;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.SACStatus;
import com.nds.epg.videoguard.VideoGuardException;

/*
 *Create service list, and perform channel Up/Down operation
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *1- get SAC status from LiveStreamingHelper
 *2- if SAC status is success, then create service list
 *3- tune to any service, wait for getting stream started notification
 *4- receive stream started notification
 *5- start timer for Channel Up/Down operation 
 *6- receive waitTimeComplete notification
 *7- repeat steps from 3 to 6 upto desired values 
 *8- pass the testcase if channelUp and ChannelDown operation are success.
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class LS_001_PerformChannelUpDown extends TestCase 
	implements StreamStateListener, TimerListener {

	private String testCaseName = "LS_001_PerformChannelUpDown";
	private TestCaseParam testCaseParam = null;
	private LiveStreamingClientHelper liveStreamingHelper = null;
	private SACStatus sacStatus = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList serviceList = null;
	private StreamManager streamManager = null;
	private TimerManager timerManager = null;
	private static int channelUpCounter;
	private static int channelDownCounter;
	private static final int waitForStreamStop = 10 * 1000;
	private static final int waitForChannelUpDown = 2 * 1000;
	private static final int tenSecForWaitTimeComplete = 10 * 1000;
	
	private int channelNumberForFirstService;
	private int channelNumberForSecondService;
	private static int channelUpValue;
	private static int channelDownValue;
	private static int streamStartedCount;
	private boolean channelZapStatus = true;
	private boolean streamStarted;
	private static int streamStopedCount;
	private boolean isStreamStoped;
	private DVBService serviceFirst = null;
	private DVBService serviceSecond = null;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + "  init() : start ");
		
		testCaseParam = param;
		boolean status = false;
	
		try {
			timerManager = TimerManager.getInstace();
			timerManager
				.registerTimerListener(this);
			TestLog.info("TimerListener is registered");
			
			liveStreamingHelper = new LiveStreamingClientHelper();
			sacStatus = liveStreamingHelper.getSacStatus();
			
			if(sacStatus != null) {
				if(sacStatus.getStatus() == SACStatus.SAC_STATUS_SUCCESS) {
					TestLog.info("SAC status and text are "+sacStatus.getStatus()+" "+sacStatus.getText());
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
		} catch (VideoGuardException e) {
			TestLog.info("VideoGuardException in init");
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in init");
		}
		TestLog.info(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog.info(testCaseName + "  execute() : start ");
   	 	try {
   	 		channelUpValue = ParameterExtractor
   	 								.getIntParamValue(testCaseParam, "channelUpValue");
   	 		TestLog.info("channelUpValue is : "+channelUpValue);
   	 		
   	 		channelDownValue = ParameterExtractor
									.getIntParamValue(testCaseParam, "channelDownValue");
   	 		TestLog.info("channelDownValue is : "+channelDownValue);
   	 		
   	 		streamManager = StreamManager.getInstance();
   	 		streamManager
   	 			.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
   	 		TestLog.info("registering the streamStateListener");
   	 		
   	 		serviceListHelper = new ServiceListHelper();
			serviceList =  serviceListHelper
						.getServiceListWithAllServices();
			 if ((serviceList != null)
	    			 && (serviceList.size() > LiveStreamingClientSuite.ZERO_VALUE_MASK)) {
	    		 TestLog.info("Service list size : " + serviceList.size());
	    		 
	    		 //For channelNumberForFirstService
	    		 channelNumberForFirstService = ParameterExtractor
						.getIntParamValue(testCaseParam, "channelNumberForFirstService");
	    		 TestLog.info("channelNumberForFirstService is : "+channelNumberForFirstService);
	    		 int channelIndex = -1;
	    		 channelIndex = serviceList
							.findService(channelNumberForFirstService);
	    		 serviceFirst = (DVBService) serviceList
		 					.get(channelIndex);		 
	    		 
	    		//For channelNumberForSecondService
	    		 channelNumberForSecondService = ParameterExtractor
					.getIntParamValue(testCaseParam, "channelNumberForSecondService");
	    		 TestLog.info("channelNumberForSecondService is : "+channelNumberForSecondService);
	    		 channelIndex = serviceList
						.findService(channelNumberForSecondService);
	    		 serviceSecond = (DVBService) serviceList
						.get(channelIndex);
	   
	    		 tune(serviceFirst);
	    		 stall(LiveStreamingClientSuite.STALL_WAIT_TIME);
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
		}
		TestLog.info(testCaseName + "  execute() : end ");
	}
	
	public void unInit() {
		TestLog.info(testCaseName + "  unInit() : start");
		TestLog.info("channelUpCounter final vlaue : "+channelUpCounter);
		TestLog.info("channelDownCounter final vlaue : "+channelDownCounter);
		if((serviceList.size() > LiveStreamingClientSuite.ZERO_VALUE_MASK)
				&& (streamStartedCount == (channelUpCounter + channelDownCounter))
				&& (channelUpCounter == channelUpValue)
				&& (channelDownCounter == (channelDownValue - 1))
				&& (streamStopedCount == (channelUpCounter + channelDownCounter)))
			setResult(PASS);	
		else 
			setResult(FAIL);
		if(serviceList != null) {
			serviceList.destroy();
			serviceList = null;
		}	
		try {
			if(streamManager != null)
				streamManager
					.deRegisterListener(StreamStateListener.STREAM_STATE_LISTENER, this);
			if(timerManager != null)
				timerManager.deRegisterTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in uninit");
		} 
		liveStreamingHelper = null;
		sacStatus = null;
		serviceListHelper = null;
		streamManager = null;
		timerManager = null;
		TestLog.info(testCaseName + "  unInit() : end");
	}
	
	private boolean tune(final DVBService dvbService) 
		throws InvalidLocatorException, StreamException {
		int tuneStatus = -1;
		boolean tuneMask = false;
		if(dvbService != null) {	
			tuneStatus = streamManager
					.tune(dvbService.getServiceLocator()); 
			tuneMask = true;
			TestLog.info("Tuned to channel number and tuneStatus  : "+dvbService.getServiceChannelNumber()+" "+tuneStatus);
		} else {
			/*FAIL THE TEST CASE */
			TestLog.info("Service null Testcase failed");
			stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
		}
		return tuneMask;
	}

	public void waitTimeComplete() {
		TestLog.info("waitTimeComplete start");
		if(isStreamStoped) {
			if(channelZapStatus) {
				channelZapStatus = false;
				
				if(++channelUpCounter != channelUpValue) {
					TestLog.info("Now channelUpCounterrrrrrrrr : "+channelUpCounter);
					try {
						tune(serviceSecond);
						stall(LiveStreamingClientSuite.STALL_WAIT_TIME);
						streamStarted = false;
					} catch (InvalidLocatorException e) {
						TestLog.info("InvalidLocatorException in waitTimeComplete");
						stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
					} catch (StreamException e) {
						TestLog.info("StreamException in waitTimeComplete");
						stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
					}
				} else {
					stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
				}
			} else if(!channelZapStatus) {
				channelZapStatus = true;
			
				if(++channelDownCounter != channelDownValue) {
					TestLog.info("Now channelDownCounterrrrrrrr : "+channelDownCounter);
					try {
						tune(serviceFirst);
						stall(LiveStreamingClientSuite.STALL_WAIT_TIME);
						streamStarted = false;
					} catch (InvalidLocatorException e) {
						TestLog.info("InvalidLocatorException in waitTimeComplete");
						stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
					} catch (StreamException e) {
						TestLog.info("StreamException in waitTimeComplete");
						stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
					}
				}
			}
		} else if(!isStreamStoped) {
			Stream stream = null;
			try {
				stream = streamManager.getStream();
				stream.stop();
				stall(LiveStreamingClientSuite.STALL_WAIT_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in waitTimeComplete");
				stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);
			}
		}
		
		TestLog.info("waitTimeComplete end");
	}
	
	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Inside streamStateChanged and streamType :::::::::::"+streamType);
		if((streamType == StreamType.LIVE) 
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			if(!streamStarted) {
				isStreamStoped = false;
				streamStarted = true;
				streamStartedCount++;
				TestLog.info("streamStartedCount ***** "+streamStartedCount);
				//starting timer for seeing AV
				stall(waitForStreamStop + tenSecForWaitTimeComplete);
	    		timerManager
	    			.setWaitTime(waitForStreamStop);
			}
		} else if((streamType == StreamType.LIVE) 
				&& (newState == StreamStateListener.STREAM_START_FAILED)) {
			TestLog.info("STREAM_START_FAILED");
			stall(LiveStreamingClientSuite.ZERO_WAIT_TIME);		
		} else if((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog.info("STREAM_STOPPED");
			isStreamStoped = true;
			streamStopedCount++;
			TestLog.info("streamStopedCount ***** "+streamStopedCount);
			stall(waitForChannelUpDown + tenSecForWaitTimeComplete);
    		timerManager
    			.setWaitTime(waitForChannelUpDown);
		}
		TestLog.info("Leaving streamStateChanged");	
	} 
}
