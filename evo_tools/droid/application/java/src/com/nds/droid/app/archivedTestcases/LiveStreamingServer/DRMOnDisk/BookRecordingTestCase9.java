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
 *  File Name           :  BookRecordingTestCase15.java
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
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*TestCase Description - Event start time matches with Booked Event start time
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase9 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	boolean eventTimeMatch = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase15... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();			
			ServiceSelector serviceSelector = new ServiceSelector();			
			serList = serviceSelector.getServiceList();
			
			/* read the pseudo number or logical channel number of service from suite file */
			
			indexOfService = serList.findService(LiveStreamingServerSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase15][init()] Service name = "
					+ service.getServiceName());
			
		}catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase15][init()] Exception Caught:ServiceNotFoundException "
					+e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase15][init()] Exception Caught:InvalidServiceException "
					+e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase15][init()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		}catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase15][init()] Exception Caught:BookingException "
					+e.getMessage());
		}
		return true;
	}

	public void execute() {		
		Event event = null;
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		int eventStartTime = 0;
		int xtvEventStartTime = 0;
		DVBEventList eventList = null;
		
		try {

			TestLog.debug(" [BookRecordingTestCase15][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE); 
			eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase15][execute()] Size of Event List is = "
							+ eventList.size());		

			event = (Event) eventList.elementAt(EventListHelper.FUTURE_EVENT_POSITION);
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);				

			eventStartTime = event.getEventStartTime();

			TestLog.debug(" [BookRecordingTestCase15][execute()] Getting xtv Event List ");			

			/* get the xtv event list */
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);			

			if (null == xtvEventList){
				TestLog.debug(" [BookRecordingTestCase15][execute()] Getting xtv Event List returned NULL ");
				}
			else {
				TestLog.debug(" [BookRecordingTestCase15][execute()] Got xtv Event List size " + xtvEventList.size());
				}				

			/* Assuming list was empty and now only one element with our booked event */
			xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
			xtvEventStartTime = xtvEvent.getEventStartTime();
			
			if (xtvEventStartTime == eventStartTime) {
				/* check if same booked event is getting recorded or not */ 
		    	TestLog.debug("xtvEvent.getEventName() = " +xtvEvent.getEventName());
		    	TestLog.debug("event.getEventName() = " + event.getEventName());
		    	if(xtvEvent.getEventName()== event.getEventName()){
		    		eventTimeMatch = true;
		    	}
				}
			else {
				TestLog.debug(" [BookRecordingTestCase15][execute()]Mismatch of Start Time Event " + 
								eventStartTime+ "  xtv Time " + xtvEventStartTime);
				}
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase15][execute()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [BookRecordingTestCase15][execute()] Exception Caught:NoSuchElementException "
					+e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [BookRecordingTestCase15][execute()] Exception Caught:InvalidEventFilterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase15][execute()] Exception Caught: BookingException"
					+e.getMessage());
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase15][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase15... ");
		if( eventTimeMatch == true){
			TestLog.debug(" [BookRecordingTestCase15][unInit] Events start time matched. Testcase PASS ");
			setResult(PASS);
        }
		else{
			TestLog.debug(" [BookRecordingTestCase15][unInit] Events start time didnot match. Testcase FAIL ");
			setResult(FAIL);
		}
		
		/* SR: objects are initialised back to null */
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
		return;
	}
}

