/* ***************************************************************************
 *  Created on May 28, 2025
 *  Copyright (c) 2025  : SYNAMEDIA Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SYNAMEDIA Core EPG Engine
 *  Task/Module Name    :  recording
 *  File Name           :  S4_T31_CurrentEventBookRecordForNonTunedService.java
 *  Author              :  krkishor
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.CFGDataHelper;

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


/*TestCase Description - Book a current event of tuned FTA service for booking type RECORD */

public class S4_T31_CurrentEventBookRecordForFtaTunedService extends TestCase implements  RecordListener, XTVEventListener{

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
	private int actTsSdClrSevice = 0;


	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init S4_T31_CurrentEventBookRecordForFtaTunedService... ");

		try {

			/* read the logical channel number of SD fta service service from droid.cfg file */
			CFGDataHelper cfgHelper = new CFGDataHelper();
			actTsSdClrSevice = cfgHelper.getActTS_SD_CLR_Service();

			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(actTsSdClrSevice);
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(actTsSdClrSevice);
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Service name = "
					+ service.getServiceName());
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] actTsSdClrSevice = "
					+ actTsSdClrSevice);
			stall(EventListHelper.WAIT_FOR_CHANGE);

		} catch (InvalidLocatorException e) {
		    TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Exception Caught:InvalidLocatorException"
		    		+ e.getMessage());
		} catch (StreamException e) {
		    TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Exception Caught:StreamException"
		    		+ e.getMessage());
		} catch (IllegalArgumentException e){
		    TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Exception Caught:IllegalArgumentException"
		    		+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Exception Caught:ServiceNotFoundException"
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Exception Caught:InvalidServiceException"
					+ e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Exception Caught:InvalidParameterException"
					+ e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][init()] Exception Caught:BookingException"
					+ e.getMessage());
		}
		return true;
	}

	public void execute() {

		DVBEventFilter eventFilter = null;
		DVBEventList eventList = null;
		try {

			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] called ");
			/* set the event filter */
			eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			/* set event filter to get max 5 events from current time */
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);

			/* get the event list of the selected service */
			eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] Size of Event List is = "
							+ eventList.size());

			/* get the current event from the event list */
			event = (Event) recordHelper.getCurrentEvent(eventList);
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] Event name = "
						+ event.getEventName());

			recordNotificationRecieved = false;

			/* book the event for recording */
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);

			if (null != xtvEvent){
				TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] XTV Event for booked program"
						+xtvEvent);
			}
			stall(EventListHelper.WAIT_FOR_NOTIFICATION);
		} catch (InvalidParameterException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] Exception Caught:InvalidParameterException "
					+ e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] Exception Caught:NoSuchElementException "
					+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] Exception Caught:InvalidEventFilterException "
					+ e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] Exception Caught: BookingException"
					+ e.getMessage());
		} catch (Exception e) {
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){

		/* This notification happens when an event is booked for recording either current or future*/

		TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][xtvEventNotification] Received notification type " + type);

		/* Need not consider this callback in this testcase scenario*/
		}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason){


		/* This notification happens when a current event is booked for recording */
	    TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][recordNotification] Received notification type " + type);

	    recordNotificationRecieved = true;

	    if (type == RecordNotificationType.RECORD_STARTED){
	    	/* check if same booked event is getting recorded or not */
	    	TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][recordNotification] xtvEvent.getEventName() = " +xtvEvent.getEventName());
	    	TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][recordNotification] event.getEventName() = " + event.getEventName());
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
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][unInit()] Exception Caught:InvalidParameterException "
							+ e.getMessage());
		}

		/* Set result PASS or FAIL */
		if ((recordNotificationRecieved == true) && (isRecordStarted == true) ){
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][unInit()] record Notification Recieved and record started. Testcase PASS ");
			setResult(PASS);
			}
		else{
			TestLog.debug(" [S4_T31_CurrentEventBookRecordForFtaTunedService][unInit()] record Notification not Recieved or record not started. Testcase FAIL ");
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

