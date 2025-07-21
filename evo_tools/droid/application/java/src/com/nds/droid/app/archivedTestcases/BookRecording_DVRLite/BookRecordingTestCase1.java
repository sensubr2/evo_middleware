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
 *  Task/Module Name    :  recording
 *  File Name           :  BookRecordingTestCase1.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;

import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;


/*TestCase Description - Book a current event of tuned service for booking type RECORD
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase1 extends TestCase implements  RecordListener, XTVEventListener{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	boolean recordNotificationRecieved = false;
	boolean isRecordStarted = false;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	int boundaryTime = 0;
	Event event = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase1... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			/* read the pseudo number or logical channel number of service from suite file */
			indexOfService = serList.findService(BookRecording_DVRLiteSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(BookRecording_DVRLiteSuite.pseudoNumberService1);
			TestLog.debug(" [BookRecordingTestCase1][init()] Service name = "
					+ service.getServiceName()); 
			TestLog.debug(" [BookRecordingTestCase1][init()] pseudoNumberService1 = "
					+ BookRecording_DVRLiteSuite.pseudoNumberService1); 
			stall(EventListHelper.WAIT_FOR_CHANGE);
			
		} catch (InvalidLocatorException e) {
		    TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:InvalidLocatorException"
		    		+ e.getMessage());
		} catch (StreamException e) {
		    TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:StreamException"
		    		+ e.getMessage());
		} catch (IllegalArgumentException e){
		    TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:IllegalArgumentException"
		    		+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:ServiceNotFoundException"
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:InvalidServiceException"
					+ e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:InvalidParameterException"
					+ e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:BookingException"
					+ e.getMessage());
		}
		return true;
	}

	public void execute() {	
		
		DVBEventFilter eventFilter = null;
		DVBEventList eventList = null;
		try {

			TestLog.debug(" [BookRecordingTestCase1][execute()] called ");
			/* set the event filter */
			eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			/* set event filter to get max 5 events from current time */
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			
			/* get the event list of the selected service */
			eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.debug(" [BookRecordingTestCase1][execute()] Size of Event List is = "
							+ eventList.size());
			
			/* get the current event from the event list */
			event = (Event) recordHelper.getCurrentEvent(eventList); 
			TestLog.debug(" [BookRecordingTestCase1][execute()] Event name = "
						+ event.getEventName());
				
			recordNotificationRecieved = false;
				
			/* book the event for recording */
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);				
	
			if (null != xtvEvent){
				TestLog.debug(" [BookRecordingTestCase1][execute()] XTV Event for booked program"
						+xtvEvent);	
			}
			stall(EventListHelper.WAIT_FOR_NOTIFICATION);	
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase1][execute()] Exception Caught:InvalidParameterException "
					+ e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [BookRecordingTestCase1][execute()] Exception Caught:NoSuchElementException "
					+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [BookRecordingTestCase1][execute()] Exception Caught:InvalidEventFilterException "
					+ e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase1][execute()] Exception Caught: BookingException"
					+ e.getMessage());
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase1][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
		/* This notification happens when an event is booked for recording either current or future*/
		
		TestLog.debug(" [BookRecordingTestCase1][xtvEventNotification] Received notification type " + type);
		TestLog.debug(" [BookRecordingTestCase1][xtvEventNotification] Received eventPropertyType  " + eventPropertyType);
		/* Need not consider this callback in this testcase scenario*/	    
		}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
		
		
		/* This notification happens when a current event is booked for recording */	
	    TestLog.debug(" [BookRecordingTestCase1][recordNotification] Received notification type " + type);		
	    TestLog.debug(" [BookRecordingTestCase1][recordNotification] Received notification reason " + reason);	
	    recordNotificationRecieved = true;
	    
	    if (type == RecordNotificationType.RECORD_STARTED){
	    	/* check if same booked event is getting recorded or not */ 
	    	TestLog.debug("xtvEvent.getEventName() = " +xtvEvent.getEventName());
	    	TestLog.debug("event.getEventName() = " + event.getEventName());
	    	if(xtvEvent.getEventName()== event.getEventName()){
	    		isRecordStarted = true;	
	    	}	
	    }
	}

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase1... ");
		
		try {
			/* de-register record listener */ 
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase1][unInit()] Exception Caught:InvalidParameterException "
							+ e.getMessage());
		} 
		
		/* Set result PASS or FAIL */
		if ((recordNotificationRecieved == true) && (isRecordStarted == true) ){
			TestLog.debug(" [BookRecordingTestCase1][unInit()] record Notification Recieved and record started. Testcase PASS ");
			setResult(PASS);
			}
		else{
			TestLog.debug(" [BookRecordingTestCase1][unInit()] record Notification not Recieved or record not started. Testcase FAIL ");
			setResult(FAIL);
		}
		
		/* objects are initialised back to null */
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
		event = null;
	}
	
}


