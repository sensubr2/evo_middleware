/*  Created on Feb 9, 2009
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
 *  Task/Module Name    :  recording
 *  File Name           :  BookRecordingTestCase3.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.LiveStreamingServer.DRMOnDisk;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.LiveStreamingServer.LiveStreamingServerSuite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;


/*TestCase Description - Book a future event for booking type RECORD
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase3 extends TestCase implements RecordListener, XTVEventListener{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	boolean bookingNotificationRecieved = false;
	boolean isEventBooked = false;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	Event event = null; 

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase3... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			
			/* read the pseudo number or logical channel number of service from suite file */
			indexOfService = serList.findService(LiveStreamingServerSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(LiveStreamingServerSuite.pseudoNumberService2);
			TestLog.debug(" [BookRecordingTestCase3][init()] Service name = "
					+ service.getServiceName());
			stall(EventListHelper.WAIT_FOR_CHANGE);
		} catch (InvalidLocatorException e) {
		    TestLog.debug(" [BookRecordingTestCase3][init()] Exception Caught: InvalidLocatorException"
		    		+e.getMessage());
		} catch (StreamException e) {
		    TestLog.debug(" [BookRecordingTestCase3][init()] Exception Caught: StreamException"
		    		+e.getMessage());
		} catch (IllegalArgumentException e){
		    TestLog.debug(" [BookRecordingTestCase3][init()] Exception Caught: IllegalArgumentException"
		    		+e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase3][init()] Exception Caught:ServiceNotFoundException"
					+e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase3][init()] Exception Caught:InvalidServiceException"
					+e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase3][init()] Exception Caught:InvalidParameterException"
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase3][init()] Exception Caught:BookingException"
					+e.getMessage());
		}
		return true;
	}

	public void execute() {

		try {
			recordHelper.registerRecordListener(this, this);
			TestLog.debug(" [BookRecordingTestCase3][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			
			/*
			 *  checking for future event.
			 *  event list should be minimum 3 as future event is booked 
			 */
			if (eventList != null && eventList.size() >= EventListHelper.FUTURE_EVENT_LIST_SIZE) {
				TestLog
						.debug(" [BookRecordingTestCase3][execute()] Size of Event List is = "
								+ eventList.size());
				/* Future Event */
				event = (Event) eventList.elementAt(EventListHelper.FUTURE_EVENT_POSITION);

				TestLog
						.debug(" [BookRecordingTestCase3][execute()] Event name = "
								+ event.getEventName());
				bookingNotificationRecieved = false;
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				if (null != xtvEvent) {
					TestLog.debug(" [BookRecordingTestCase3][execute()] XTV Event for booked program");
				}

				/* Max wait time for notification 30 seconds */
				stall(EventListHelper.WAIT_FOR_NOTIFICATION);
			} else {
				TestLog.debug("Not enough events to perform bookings");

			}
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase3][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase3][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase3][execute()] Exception Caught:InvalidEventFilterException "
							+ e.getMessage());
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase3][execute()] Exception Caught: BookingException"
							+ e.getMessage());
				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase3][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		 /* This notification happens when an event is booked for recording */
		 
		bookingNotificationRecieved = true;

		TestLog.debug(" [BookRecordingTestCase3][xtvEventNotification] Received notification type "
						+ type);

		if (type == XTVEventNotificationType.BOOKED) {
			/* check if same booked event is booked for recording */ 
	    	TestLog.debug("xtvEvent.getEventName() = " +xtvEvent.getEventName());
	    	TestLog.debug("event.getEventName() = " + event.getEventName());
	    	if(xtvEvent.getEventName()== event.getEventName()){
	    		isEventBooked = true;
	    	}	
		}
	}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/* This notification happens when an event is booked for recording either current or future*/
		TestLog
				.debug(" [BookRecordingTestCase3][recordNotification] Received notification type "
						+ type);

		/* Need not consider this callback in this testcase scenario */

	}

	public void unInit() {
			TestLog.debug(" Inside uninit BookRecordingTestCase2... ");
			
			try {
				/* de-register record listener */ 
				recordHelper.deRegisterRecordListener(this, this);
			} catch (InvalidParameterException e) {
				TestLog.debug(" [BookRecordingTestCase3][unInit()] Exception Caught:InvalidParameterException "
								+ e.getMessage());
			} 
			
			/* Set result PASS or FAIL */
			if ((bookingNotificationRecieved == true) && (isEventBooked == true) ){
				TestLog.debug(" [BookRecordingTestCase3][unInit()] XTV booking Notification Recieved and Event booked for recording. Testcase PASS ");
				setResult(PASS);
				}
			else{
				TestLog.debug(" [BookRecordingTestCase3][unInit()] record Notification not Recieved or record not started. Testcase FAIL ");
				setResult(FAIL);
			}
			/* SR: objects are initialised back to null */
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
		event = null;
	}	

}
