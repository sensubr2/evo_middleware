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
 *  File Name               :  LS_004_DisplayServiceListInSortedOrder.java
 *  Author                  :  Asif Kamal
 *	Date					:  05/22/2014
 *****************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingClient.Streaming;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.util.ListIterator;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientSuite;
import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientHelper.LiveStreamingClientHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.videoguard.SACStatus;

/*
 *Display the service list in sorted order
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *1- get SAC status from LiveStreamingClientHelper
 *2- if SAC status is success, then create service list
 *3- iterate through service list and check if each channel number is less than of its next in terms of numeric value  
 *4- pass the testcase if above condition satisfies 
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class LS_004_DisplayServiceListInSortedOrder extends TestCase {

	private String testCaseName = "LS_004_DisplayServiceListInSortedOrder";
	private LiveStreamingClientHelper liveStreamingHelper = null;
	private SACStatus sacStatus = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList serviceList = null;
	private DVBService service = null;
	private ListIterator listIterator = null;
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
		int channelNumberFirst = -1;
		int channelNumberSecond = -1;
		int counter = 0;
   	 	try {
   	 		serviceListHelper = new ServiceListHelper();
			serviceList =  serviceListHelper
						.getServiceListWithAllServices();
			 if ((serviceList != null)
	    			 && (serviceList.size() > LiveStreamingClientSuite.ZERO_VALUE_MASK)) {
	    		 TestLog.info("Service list size : " + serviceList.size());
	    		 
	    		 listIterator = serviceList
	    		 			.listIterator();
	    		 service = (DVBService)listIterator.next();
	    		 channelNumberFirst = service.getServiceChannelNumber();
	    		 TestLog.info("Channel Name   :  "+service.getServiceName());
	    		 TestLog.info("Channel Number :  "+channelNumberFirst);
	    		 
	    		 /*iterating through list and certifying sorted order*/
	    		 while(listIterator.hasNext()) {
	    			 service = (DVBService) listIterator.next();
	    			 channelNumberSecond = service.getServiceChannelNumber();
	    			 TestLog.info("Channel Name   :  "+service.getServiceName());
	    			 TestLog.info("Channel Number :  "+channelNumberSecond);
	    		
	    			 if(channelNumberFirst < channelNumberSecond) {
	    				 counter++;
	    				 channelNumberFirst = channelNumberSecond;
	    			 } else
	    				 break;
	    		 }
	    	 } else {
	    		 /*FAIL THE TEST CASE */
	    		 TestLog.info("Service lit is empty. Testcase failed");
	    	 }
			 
			 /*certifying the counter*/
    		 if(counter == serviceList.size()-1) {
    			 TestLog.info("counter value is :: "+counter);
    			 result = true;
    		 }
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in execute");
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in execute");
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException in execute");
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
		liveStreamingHelper = null;
		sacStatus = null;
		serviceListHelper = null;
		service = null;
		TestLog.info(testCaseName + "  unInit() : end");
	}
}
