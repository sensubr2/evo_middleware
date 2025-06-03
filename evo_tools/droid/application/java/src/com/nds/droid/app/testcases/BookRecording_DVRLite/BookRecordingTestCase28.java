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
 *  File Name           :  BookRecordingTestCase28.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;
import java.util.Timer;
import java.util.TimerTask;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;

import com.nds.droid.app.helper.ServiceSelector;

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
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVSortType;


/*TestCase Description - Check if the other series event is also listed in the list of series recorded events */

public class BookRecordingTestCase28 extends TestCase implements RecordListener, XTVEventListener{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	private WaitTimerTask28 waitTimerTask28;
	private Timer timer = null;
	Event event = null;
	EventLocator evtLoc = null;
	Event seriesEvent = null;
	Event seriesEventOther = null;	
	RecordHelper recordHelper = null;
	String eventNameOfSeries1;
	String eventNameOfSeries2;	
	boolean notificationReceived = false;
	boolean otherSeriesEventBooked = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase28... ");
		
		try {
			recordHelper = new RecordHelper();
		 recordHelper.registerRecordListener(this, this);
			waitTimerTask28 = new WaitTimerTask28(this);	
			timer = new Timer();	
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(BookRecording_DVRLiteSuite.pseudoNumberService3);
			service = (Service) serList.elementAt(indexOfService);			
			TestLog.debug(" [BookRecordingTestCase28][init()] Service name = "
					+ service.getServiceName());
			
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase28][init()] Exception Caught:ServiceNotFoundException "
					+e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase28][init()] Exception Caught:InvalidServiceException "
					+e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase28][init()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase28][init()] Exception Caught:BookingException "
					+e.getMessage());
		}
		return true;
	}

	public void waitTimeDone() {	
		XTVEventList xtvEventList = null;
		int xtvEventListSize = 0;
		
		/* get xtvlist for all series linked events*/
		try{
				xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.SERIES_LINK_ALL);
		}catch (InvalidParameterException e) {
			TestLog	.debug(" [BookRecordingTestCase28][waitTimeDone()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		}catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase28][waitTimeDone()] Exception Caught: BookingException"
					+e.getMessage());
		} 
		xtvEventListSize = xtvEventList.size();
		TestLog.debug(" [BookRecordingTestCase28][waitTimeDone()] Size of series booked list " + xtvEventListSize);
		/* xtv list size > 1 if the series linked event of the current event is automatically booked*/
		if(xtvEventListSize > 1) {
			TestLog.debug(" [BookRecordingTestCase28][waitTimeDone()] Xtv list size >1, PASS");
			otherSeriesEventBooked = true;
		}
		else {
			TestLog.debug(" [BookRecordingTestCase28][waitTimeDone()] Xtv list size not >1 ie series linking did not happen, FAIL");
		}
		}

	public void execute() {		
			
		int eventListSize = 0;
		String eventNameOfSeries = null; 
		try {
			TestLog.debug(" [BookRecordingTestCase28][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			/* Get 24 hours events to book series event */
			eventFilter.setEventFilterDuration(EventListHelper.FILTER_DURATION_24_HOURS);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			
			eventListSize = eventList.size();
			TestLog.debug(" [BookRecordingTestCase28][execute()] Size of Event List is = "
							+ eventListSize);
			if(eventListSize >= 1){
				/*book current event for series*/
				event = (Event) recordHelper.getCurrentEvent(eventList);/* SR: Instead of eventList.elementAt(0) for getting current event,	
				getCurrentEvent() helper method is used to avoid record notification failure if event is ending in 20 seconds */                
				eventNameOfSeries=event.getEventName();
				TestLog.debug(" [BookRecordingTestCase28][execute()] Event name of series = " + eventNameOfSeries);
                
				/* Check if series event */
				if (event.isSeriesEvent()){				
					TestLog.debug(" [BookRecordingTestCase28][execute()] Event is series, booking for series");
					/* Continue with booking event for series */
					recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
					/*wait for notification*/
					stall(EventListHelper.WAIT_FOR_NOTIFICATION_120_SECONDS);
				}
				else{
					TestLog.debug(" [BookRecordingTestCase28][execute()] Event is not series, hence cannot continue test");
				}	
			
			}
			else {
				TestLog.debug(" [BookRecordingTestCase28][execute()] Event list size<1, FAIL");
			}
			
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase28][execute()] Exception Caught:InvalidParameterException "
							+e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase28][execute()] Exception Caught:NoSuchElementException "
							+e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase28][execute()] Exception Caught:InvalidEventFilterException "
							+e.getMessage());
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase28][execute()] Exception Caught: BookingException"
							+e.getMessage());
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase28][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}
	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
        
		if(true == notificationReceived) {
			return;
		}
        
		TestLog
				.debug(" [BookRecordingTestCase28][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);        
		evtLoc = event.getEventLocator();
		int bookedStatus = BookingType.NONE;
		if (type == XTVEventNotificationType.BOOKED){
			TestLog.debug("[BookRecordingTestCase28][xtvEventNotification]Received  XTVEventNotificationType.BOOKED" );	
			try{      
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
			}catch (InvalidParameterException e) {
			TestLog
				.debug(" [BookRecordingTestCase28][xtvEventNotification()] Exception Caught:InvalidParameterException "
						+e.getMessage());
			}    
			if (bookedStatus == BookingType.SERIES_RECORD) {
				TestLog.debug(" [BookRecordingTestCase28][xtvEventNotification()] Event is booked for series");
				/*wait for some time for chaining events*/
				notificationReceived = true;
				//timer.schedule(waitTimerTask28, EventListHelper.WAIT_TIME_50_SECONDS);	

				/* Overall wait for 1 minute */
				stall(EventListHelper.WAIT_FOR_NOTIFICATION_60_SECONDS);	
			}
			else {
				TestLog.debug(" [BookRecordingTestCase28][xtvEventNotification()] Event is not booked for series, booked type " + bookedStatus);
			}
		}
                
		else{
			TestLog.debug("[BookRecordingTestCase28][xtvEventNotification]Did not receive XTVEventNotificationType.BOOKED FAIL" );					
		} 
		
	}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){			
        	
		TestLog
				.debug(" [BookRecordingTestCase28][recordNotification] Received notification type "
						+ type + " and reason " + reason);
	}
    
	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase28... ");
		waitTimeDone();
		try {	
			recordHelper.deRegisterRecordListener(this, this);
			
			if(true == otherSeriesEventBooked)
			{
				TestLog.debug(" [BookRecordingTestCase28][unInit()] Other sries ink events are booked for recording, PASS");
				setResult(PASS);
			}
			else{
				TestLog.debug(" [BookRecordingTestCase28][unInit()] Other sries ink events are booked for recording, FAIL");
				setResult(FAIL);
			}
			
			/* SR: Series events for all episodes of booked/recorded/recording are deleted here along with series link */
			XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
			.getXTVEventFilter();
			
			/* Set the filter type as record to list all series recorded and booked events  */
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);

			XTVEventList xEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("1 [BookRecordingTestCase28][unInit()] xEventList Size xEventList Size for series filter before deletion=  "
					+ xEventList.size());
			
			//* debug for xtv event to be deleted */
			XTVEvent xtvSeriesEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent((XTVEventLocator)recordHelper.currLoc);

			TestLog.info("[BookRecordingTestCase28][unInit()] xEvent to be deleted = "
					+xtvSeriesEvent.getEventName());
			
			/* Delete the series link and all episodes booked for recording */
			TestLog.debug(" [BookRecordingTestCase28][unInit] Delete recording called");
			//XTVManager.getInstance().cancelXTVEvent(xEventList.getEventLocatorAt(0),CancelOption.DELETE);
			XTVManager.getInstance().cancelXTVEvent((XTVEventLocator)recordHelper.currLoc,CancelOption.DELETE_ALL_EPISODES);
			
			XTVEventList xEventList2 = (XTVEventList) XTVManager.getInstance().getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("2 [BookRecordingTestCase28][unInit()] xEventList Size xEventList Size for series filter after deletion =  "
					+xEventList2.size());
			
			/* delete all records if there are any */
			recordHelper.deleteAllRecords();
			
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase28][unInit()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase28][unInit()] Exception Caught:BookingException "
					+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [BookRecordingTestCase28][unInit()] Exception Caught:InvalidLocatorException "
					+e.getMessage());
		}
		/* SR: objects are initialised back to null */
		timer.cancel();
		waitTimerTask28.cancel();
		timer=null;
		waitTimerTask28=null;
		
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
		waitTimerTask28 = null;
		event = null;	
		timer = null;
		evtLoc = null;
		seriesEventOther = null;	
		seriesEvent = null;	
		service = null;
		return;
	}

	/**
	 * The Class RecordTimerTask.
	 */
	private class WaitTimerTask28 extends TimerTask {
		
		/* (non-Javadoc)
		 * @see java.util.TimerTask#run()
		 */
		 private BookRecordingTestCase28 toCallObject = null;
		
		 public WaitTimerTask28(BookRecordingTestCase28 cbObject){
			toCallObject = cbObject;
			}
		public void run() {
			{				
				toCallObject.waitTimeDone();
			}
		}
	}
}



