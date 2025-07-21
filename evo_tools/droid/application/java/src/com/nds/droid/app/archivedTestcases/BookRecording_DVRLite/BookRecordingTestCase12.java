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
 *  File Name           :  BookRecordingTestCase12.java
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
import com.nds.epg.appbase.SortType;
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
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.BookingOptions;



/*TestCase Description - Recorded List sort by Name
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase12 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase12... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();			
			ServiceSelector serviceSelector = new ServiceSelector();			
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase12][init()] Service name = "
					+ service.getServiceName());
			
		}catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][init()] Exception Caught:InvalidParameterException ");
		}catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][init()] Exception Caught:BookingException ");
		}
		return true;
	}

	public void execute() {
		int i = 0;
		int cmpResult = 0;		
		boolean xtvEventListSorted = false;
		Event event1 = null;
		Event event2 = null;
		XTVEvent xtvEvent1 = null;
		XTVEvent xtvEvent2 = null;
		XTVEventFilter evFilter = null;
		XTVEventList xtvEventList = null;
		String firstEventName = null;
		String secondEventName = null;
		DVBEventList eventList = null;
		
		try {

			TestLog.debug(" [BookRecordingTestCase12][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(ParameterExtractor
					.getIntParamValue(tcp, "Max_Event"));			
			eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase12][execute()] Size of Event List is = "
							+ eventList.size());		

			event1 = (Event) eventList.elementAt(0);
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);				

			/* book all the events */
			for (i = 0; i < (eventList.size()-1); i++){				
				event1 = (Event) eventList.elementAt(i);
				event2 = (Event) eventList.elementAt(i+1);			
				
				firstEventName = event1.getEventName();
				secondEventName = event2.getEventName();
				
				recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);					
				}
					
			TestLog.debug(" [BookRecordingTestCase12][execute()] Getting xtv Event List ");			

			/* Check if xtv event list is sorted */
			evFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			evFilter.setXTVFilterType(XTVFilterType.RECORD);
			xtvEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(evFilter,
					SortType.EVENT_NAME);			

			if (null != xtvEventList){
				TestLog.debug(" [BookRecordingTestCase12][execute()] Getting xtv Event List returned NULL ");
				}
			else {
				TestLog.debug(" [BookRecordingTestCase12][execute()] Got xtv Event List size " + xtvEventList.size());
				}				

			xtvEventListSorted = true;
			
			for (i = 0; i < xtvEventList.size() - 1; i++) {
				xtvEvent1 = (XTVEvent) xtvEventList.elementAt(i);
				xtvEvent2 = (XTVEvent) xtvEventList.elementAt(i + 1);
				firstEventName = xtvEvent1.getEventName();
				secondEventName = xtvEvent2.getEventName();
				cmpResult = firstEventName.compareTo(secondEventName);
				TestLog
						.debug(" [ReminderTestCase12][execute()] cmpResult=" +cmpResult);
				if (cmpResult > 0) {
					xtvEventListSorted = false;
					break;
				}
			}			

			if (!xtvEventListSorted) {
				TestLog
						.debug(" [ReminderTestCase12][execute()] XTV events not sorted");
				setResult(FAIL);
			} else {
				TestLog
						.debug(" [ReminderTestCase12][execute()] XTV events sorted, passed");
				setResult(PASS);
			}

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][execute()] Exception Caught: BookingException");
			setResult(FAIL);
				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase12][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase12... ");
		
		try {				
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase12][unInit()] Exception Caught:BookingException ");
		}
		return;
	}
}

