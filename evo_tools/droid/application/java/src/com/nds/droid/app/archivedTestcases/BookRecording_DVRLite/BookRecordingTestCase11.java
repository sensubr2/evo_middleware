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
 *  File Name           :  BookRecordingTestCase11.java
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



/*TestCase Description - Exceed Max no of Record booking
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase11 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase11... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();			
			ServiceSelector serviceSelector = new ServiceSelector();			
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase11][init()] Service name = "
					+ service.getServiceName());
			
		}catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][init()] Exception Caught:InvalidParameterException ");
		}catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][init()] Exception Caught:BookingException ");
		}
		return true;
	}

	public void execute() {
		int bookingType = BookingType.NONE;
		int i = 0;
		Event event = null;
		
		try {

			TestLog.debug(" [BookRecordingTestCase11][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterMaxEvent(ParameterExtractor
					.getIntParamValue(tcp, "Max_Event"));
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase11][execute()] Size of Event List is = "
							+ eventList.size());

			/* Exceed Max bookings */
			for (i = 0; i <= eventList.size(); i++) {
				event = (Event) eventList.elementAt(i);
				TestLog.debug("Event name" + event.getEventName());
				bookingType = BookingType.SCHEDULER_RECORD;
				recordHelper.addXTVBooking(event, bookingType);
				TestLog.debug("Booked event no" + i);
			}
			TestLog.debug(" [BookRecordingTestCase11][execute()] Booking more than max allowed, test case failed ");
			setResult(FAIL);					

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][execute()] Exception Caught: BookingException");
			if (e.getMessageId() == BookingException.EXCEEDS_MAX_BOOKINGS) {
				TestLog
						.debug(" [ReminderTestCase4][execute()] Testcase passed");
				setResult(PASS);
			} else {
				setResult(FAIL);
			}				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase11][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase11... ");
		
		try {				
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase11][unInit()] Exception Caught:BookingException ");
		}
		return;
	}
}

