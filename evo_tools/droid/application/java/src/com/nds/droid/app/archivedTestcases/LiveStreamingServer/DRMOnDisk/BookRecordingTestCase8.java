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
 *  File Name           :  BookRecordingTestCase14.java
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
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;


/*TestCase Description - Event name matches with Booked Event Name
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase8 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	boolean eventMatch = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase14... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();			
			ServiceSelector serviceSelector = new ServiceSelector();			
			serList = serviceSelector.getServiceList();
			
			/* read the pseudo number or logical channel number of service from suite file */
			
			indexOfService = serList.findService(LiveStreamingServerSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase14][init()] Service name = "
					+ service.getServiceName());
			serviceSelector.tuneToChannel(LiveStreamingServerSuite.pseudoNumberService1);
			stall(EventListHelper.WAIT_FOR_CHANGE);
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase14][init()] Exception Caught:ServiceNotFoundException "
					+e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase14][init()] Exception Caught:InvalidServiceException "
					+e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase14][init()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		}catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase14][init()] Exception Caught:BookingException "
					+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.debug(" [BookRecordingTestCase14][init()] Exception Caught:IllegalArgumentException "
					+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [BookRecordingTestCase14][init()] Exception Caught:InvalidLocatorException "
					+e.getMessage());
		} catch (StreamException e) {
			TestLog.debug(" [BookRecordingTestCase14][init()] Exception Caught:StreamException "
					+e.getMessage());
		}
		return true;
	}

	public void execute() {		
		int cmpResult = 0;
		Event event = null;
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		String eventName = null;
		String xtvEventName = null;
		DVBEventList eventList = null;
		
		try {

			TestLog.debug(" [BookRecordingTestCase14][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
			if (eventList != null && eventList.size() > EventListHelper.FUTURE_EVENT_LIST_SIZE) {
				TestLog
						.debug(" [BookRecordingTestCase14][execute()] Size of Event List is = "
								+ eventList.size());
				event = (Event) eventList.elementAt(EventListHelper.FUTURE_EVENT_POSITION);
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				eventName = event.getEventName();
				TestLog
						.debug(" [BookRecordingTestCase14][execute()] Getting xtv Event List ");
				/* get the xtv event list */
				xtvEventList = recordHelper
						.getXTVEventListForType(XTVFilterType.RECORD);

				if (null == xtvEventList) {
					TestLog
							.debug(" [BookRecordingTestCase14][execute()] Getting xtv Event List returned NULL ");
				} else {
					TestLog
							.debug(" [BookRecordingTestCase14][execute()] Got xtv Event List size "
									+ xtvEventList.size());
				}

				/*
				 * Assuming list was empty and now only one element with our
				 * booked event
				 */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				xtvEventName = xtvEvent.getEventName();

				cmpResult = eventName.compareTo(xtvEventName);

				if (cmpResult == 0) {
					eventMatch = true;
				} else {
					TestLog
							.debug(" [BookRecordingTestCase14][execute()]Mismatch of names Event Name "
									+ eventName
									+ "  xtvEventName "
									+ xtvEventName);
				}
			} else {
				TestLog
						.debug("[BookRecordingTestCase14][execute()] There are no future events to perform booking");
			}
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase14][execute()] Exception Caught:InvalidParameterException"
					+e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [BookRecordingTestCase14][execute()] Exception Caught:NoSuchElementException "
					+e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [BookRecordingTestCase14][execute()] Exception Caught:InvalidEventFilterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase14][execute()] Exception Caught: BookingException"
					+e.getMessage());
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase14][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase14... ");
		
		if(eventMatch == true){
			TestLog.debug(" [BookRecordingTestCase14][unInit] Events matched. Testcase PASS ");
			setResult(PASS);
        }
		else{
			TestLog.debug(" [BookRecordingTestCase14][unInit] Events didnot match. Testcase FAIL ");
			setResult(FAIL);
		}

		/* SR: objects are initialised back to null */
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;	
	}
}

