/* *  Created on Feb 9, 2009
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
 *  File Name           :  BookRecordingTestCase8.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.EventListHelper;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingCommitOptions;

/*TestCase Description - Book an event for Remind and change to booking type RECORD
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase8 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	boolean isRecordScheduled = false;
	Event event = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase8... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
			ServiceSelector serviceSelector = new ServiceSelector();			
			serList = serviceSelector.getServiceList();
			
			/* read the pseudo number or logical channel number of service from suite file */
			
			indexOfService = serList.findService(BookRecording_DVRLiteSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase8][init()] Service name = "
					+ service.getServiceName());
			
		}catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase8][init()] Exception Caught:ServiceNotFoundException"
							+e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase8][init()] Exception Caught:InvalidServiceException"
							+e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase8][init()] Exception Caught:InvalidParameterException "
							+e.getMessage());
		}catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase8][init()] Exception Caught:BookingException "
							+e.getMessage());
		}
		return true;
	}

	public void execute() {
		int bookedStatus = BookingType.NONE;
		
		try {

			TestLog.debug(" [BookRecordingTestCase8][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);/* SR: Event list max filter set to 5 as full event list of 24 hrs is not necessary  */
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase8][execute()] Size of Event List is = "
							+ eventList.size());
			/* Take a future event for remind */
			event = (Event) eventList.elementAt(EventListHelper.FUTURE_EVENT_POSITION);						
			
			TestLog.debug(" [BookRecordingTestCase8][execute()] Event name = "
					+ event.getEventName());
			ReminderOperartion.addXTVBooking(event, BookingType.REMIND);
			ReminderOperartion.commit();
			EventLocator evtLoc = event.getEventLocator();
			bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);

			if (bookedStatus == BookingType.REMIND) {
					TestLog
					.debug(" [BookRecordingTestCase8][execute()] Booked for Remind, now changing to Record ");
				
				XTVManager.getInstance().commitEventBooking(XTVManager.getInstance().addEventBooking(event, BookingOptions.getBookingOptions(BookingType.SCHEDULER_RECORD)),
											BookingCommitOptions.IGNORE_ALL_CONFLICT);
				
				evtLoc = event.getEventLocator();
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);

				if (bookedStatus == BookingType.SCHEDULER_RECORD){
			    			isRecordScheduled = true;
				}			
				else {
					TestLog.debug(" [BookRecordingTestCase8][execute()] Change from Remind to Record failed, booked type : " + bookedStatus);					
					}				
				}
			else {
				TestLog.debug(" [BookRecordingTestCase8][execute()] Book for remind failed ");
				
				}			

		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase8][execute()] Exception Caught:InvalidParameterException"
					+e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [BookRecordingTestCase8][execute()] Exception Caught:NoSuchElementException"
					+e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [BookRecordingTestCase8][execute()] Exception Caught:InvalidEventFilterException"
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase8][execute()] Exception Caught: BookingException "
					+ e.getMessage());
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase8][execute()] Exception Caught:" 
					+ e.getMessage());
		}
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase8... ");
		
		try {	
			
			/* Delete reminders if there are any */
			ReminderOperartion.deleteAllReminders();
			
			if(isRecordScheduled == true){
				TestLog.debug(" [BookRecordingTestCase8][unInit] record scheduled. Testcase PASS ");
				setResult(PASS);
            }
			else{
				TestLog.debug(" [BookRecordingTestCase8][unInit] record not scheduled. Testcase FAIL ");
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase8][unInit()] Exception Caught:InvalidParameterException"
							+e.getMessage());
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase8][unInit()] Exception Caught: BookingException "
							+ e.getMessage());
		}

		/* objects are initialised back to null */
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
		event = null;
		return;
	}
}

