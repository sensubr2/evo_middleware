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
 *  File Name           :  BookRecordingTestCase9.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingCommitOptions;




/*TestCase Description - Book an event for Record and change to booking type Remind
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase9 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase9... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();			
			ServiceSelector serviceSelector = new ServiceSelector();			
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase9][init()] Service name = "
					+ service.getServiceName());
			
		}catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][init()] Exception Caught:InvalidParameterException ");
		}catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][init()] Exception Caught:BookingException "+ e.getMessage());
		}
		return true;
	}

	public void execute() {
		int bookedStatus = BookingType.NONE;
		
		try {

			TestLog.debug(" [BookRecordingTestCase9][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase9][execute()] Size of Event List is = "
							+ eventList.size());
			/* Take a future event for remind */
			Event event = (Event) eventList.elementAt(1);						
			
			TestLog.debug(" [BookRecordingTestCase9][execute()] Event name = "
					+ event.getEventName());
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
			
			EventLocator evtLoc = event.getEventLocator();
			bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);

			if (bookedStatus == BookingType.SCHEDULER_RECORD) {
					TestLog
					.debug(" [BookRecordingTestCase9][execute()] Booked for Record, now changing to Remind ");
				
				XTVManager.getInstance().commitEventBooking(XTVManager.getInstance().addEventBooking(event, BookingOptions.getBookingOptions(BookingType.REMIND)),
											BookingCommitOptions.IGNORE_ALL_CONFLICT);
	
				evtLoc = event.getEventLocator();
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);

				if (bookedStatus == BookingType.REMIND){					
					setResult(PASS);
					}
				else {
					TestLog
					.debug(" [BookRecordingTestCase9][execute()] Change from Record to Remind failed, booked type : " + bookedStatus);					
					setResult(FAIL);
					}				
				}
			else {
				TestLog
					.debug(" [BookRecordingTestCase9][execute()] Book for remind failed ");
				
				}			

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][execute()] Exception Caught: BookingException");
			setResult(FAIL);
				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase9][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase9... ");
		
		try {				
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase9][unInit()] Exception Caught:BookingException ");
		}
		return;
	}
}

