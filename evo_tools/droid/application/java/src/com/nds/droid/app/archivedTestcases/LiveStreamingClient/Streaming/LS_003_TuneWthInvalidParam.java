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
 *  File Name               :  LS_003_TuneWthInvalidParam.java
 *  Author                  :  Asif Kamal
 *	Date					:  01/17/2014
 *****************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingClient.Streaming;


import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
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
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.SACStatus;

/*
 *Tune with invalid service locator.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *1- get SAC status from LiveStreamingHelper
 *2- if SAC status is success, then create service list
 *3- create DVBServiceLocator
 *4- make this locator as null
 *5- tune with this null locator
 *6- pass the testcase if it throws InvalidLocatorException while tuning 
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class LS_003_TuneWthInvalidParam extends TestCase 
	implements StreamStateListener {

	private String testCaseName = "LS_003_TuneWthInvalidParam";
	private LiveStreamingClientHelper liveStreamingHelper = null;
	private SACStatus sacStatus = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList serviceList = null;
	private DVBService service = null;
	private DVBServiceLocator dvbServiceLocator = null;
	private StreamManager streamManager = null;
	private boolean result;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + "  init() : start ");
		boolean status = false;
		try {
			liveStreamingHelper = new LiveStreamingClientHelper();
			sacStatus = liveStreamingHelper.getSacStatus();
			
			if(sacStatus != null) {
				if(sacStatus.getStatus() == SACStatus.SAC_STATUS_SUCCESS) {
					TestLog.info("SAC status is :: "+sacStatus.getStatus());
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
             				.get(LiveStreamingClientSuite.ZERO_INDEX_MASK);
	    		 
	    		 dvbServiceLocator = (DVBServiceLocator) service.getServiceLocator();
	    		 dvbServiceLocator = null;
	   
	    		 streamManager = StreamManager.getInstance();
	    		 streamManager
 					.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
	    		 TestLog.info("registering the streamStateListener");
	    		 if(service != null) {	
	    			 TestLog.info("service channel number : "+service.getServiceChannelNumber());
	    			 streamManager
	    			 	.tune(dvbServiceLocator);
	    			 TestLog.info("tuned for the normal service with null locator");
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
			result = true;
		} catch (StreamException e) {
			TestLog.info("StreamException in execute");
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
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in uninit");
		} 
		liveStreamingHelper = null;
		sacStatus = null;
		serviceListHelper = null;
		service = null;
		streamManager = null;
		TestLog.info(testCaseName + "  unInit() : end");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Inside streamStateChanged");
		TestLog.info("leaving streamStateChanged");
	}
}
