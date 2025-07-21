/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Recording
 *  File Name           :  BookRecordingSuite.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.LiveStreamingServer;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

public class LiveStreamingServerSuite extends Suite {

	public static int WAIT_FOR_STREAM_CHANGE = 15000;
	public static int EVENT_FILTER_MAX_EVENT_SIZE = 5;
	public static int FUTURE_EVENT_LIST_SIZE = 3;
	public static int FUTURE_EVENT_POSITION = 2;
	public static int WAIT_FOR_NOTIFICATION_60_SECONDS = 60000;

	public static int pseudoNumberService1 = 0;
	public static int pseudoNumberService2 = 0;
	public static int pseudoNumberService3 = 0;
	public static int THOUSAND_VALUE_MASK = 1000;

	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	
	public void init(TestCaseParam param) {
		try {
			/* Get the pseudo channel number or logical channel number from suite param*/
			pseudoNumberService1 = ParameterExtractor.getIntParamValue(param, "Service1");
			pseudoNumberService2 = ParameterExtractor.getIntParamValue(param, "Service2");
			pseudoNumberService3 = ParameterExtractor.getIntParamValue(param, "Service3");
			
			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService1 = "
					+pseudoNumberService1);
			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService2 = "
					+pseudoNumberService2);
			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService3 = "
					+pseudoNumberService3);
			
		} catch (IllegalArgumentException e) {
			TestLog.debug("[BookRecordingSuite][init()] Exception Caught:IllegalArgumentException "
					+e.getMessage());
		}
		
		/* tune to a service to ensure EIT is acquired */
		
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		try {
			serviceSelector.tuneToChannel(pseudoNumberService1);
			
			indexOfService = serList.findService(LiveStreamingServerSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingSuite][init()] Service name = "
					+ service.getServiceName()); 
		} catch (IllegalArgumentException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:IllegalArgumentException"
			    		+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:ServiceNotFoundException"
			    		+ e.getMessage());
		} catch (InvalidLocatorException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:InvalidLocatorException"
			    		+ e.getMessage());
		} catch (StreamException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:StreamException"
			    		+ e.getMessage());
		} catch (InvalidServiceException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:InvalidServiceException"
			    		+ e.getMessage());
		}
		
		// TODO Auto-generated method stub
		stall(120000);

	}
	public void unInit() {
		// TODO Auto-generated method stub

	}

	/**
	 * 
	 * @param EventToBeBooked
	 *            Event which is being booked
	 * @return wait time(in milliseconds)
	 */
	public static int getEventStartWaitTime(Event EventToBeBooked) {
		int currentTime = EPGTime.getLocalCurrentTime();
		TestLog.info("current time : "+currentTime);
		int eventStartTime = EPGTime.convertUTCTimeToLocalTime(EventToBeBooked
				.getEventStartTime());
		TestLog.info("eventStartTime time : "+eventStartTime);
		int waitDuration = eventStartTime - currentTime;
		TestLog.info("waitDuration time : "+waitDuration);
		return (THOUSAND_VALUE_MASK * waitDuration);
	}

}

