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
 *  File Name           :  BookRecordingTestCase27.java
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


/*TestCase Description - Check if the other series event is also booked when booking for series */

public class BookRecordingTestCase27 extends TestCase implements RecordListener, XTVEventListener{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	DVBEventList eventList = null;
	XTVEvent xtvEvent = null;
	private WaitTimerTask waitTimerTask;
	private Timer timer = null;	
	EventLocator evtLoc = null;
	Event event = null;	
	int eventListSize = 0;
	RecordHelper recordHelper = null;
	boolean notificationReceived = false;
	boolean foundSeriesLink = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase27 ");
		
		try {
			recordHelper = new RecordHelper();
			 recordHelper.registerRecordListener(this, this);
			waitTimerTask = new WaitTimerTask(this);	
			timer = new Timer();	
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(BookRecording_DVRLiteSuite.pseudoNumberService3);
			service = (Service) serList.elementAt(indexOfService);			
			TestLog.debug(" [BookRecordingTestCase27][init()] Service name = "
					+ service.getServiceName());
			
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase27][init()] Exception Caught:ServiceNotFoundException "
					+e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase27][init()] Exception Caught:InvalidServiceException "
					+e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase27][init()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase27][init()] Exception Caught:BookingException "
					+e.getMessage());
		}
		return true;
	}

	public void waitTimeDone() {	
		XTVEventList xtvEventList = null;
		int xtvListSize = 0;
		int event_loop = 0;
		EventLocator eventLoc = null;
		TestLog.debug(" [BookRecordingTestCase27][waitTimeDone()] Entered waitTimeDone ");
		try {
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.SERIES_LINK_ALL);
		}catch (InvalidParameterException e) {
			TestLog	.debug(" [BookRecordingTestCase27][waitTimeDone()] Exception Caught:InvalidParameterException "
					+e.getMessage());
			}catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase27][waitTimeDone()] Exception Caught: BookingException"
					+e.getMessage());
		} 
                
		xtvListSize = xtvEventList.size();
		TestLog.debug(" [BookRecordingTestCase27][waitTimeDone()] Size of series booked list " + xtvListSize);

		if(xtvListSize > 1) {
			TestLog.debug(" [BookRecordingTestCase27][waitTimeDone()] Xtv list size >1, check if another event is booked for series");
			/*check from 2nd event onwards if the series linked event is automatically booked*/
			for (event_loop = 1; event_loop < eventListSize; event_loop++) {
				event = (Event) eventList.elementAt(event_loop); 
				eventLoc = event.getEventLocator();
				try {
					if(BookingType.SERIES_RECORD == XTVManager.getInstance().isEventBooked(eventLoc)) { 
						foundSeriesLink = true;
						break;
					}
					else {
						TestLog
							.debug(" [BookRecordingTestCase27][waitTimeDone()] event is not series continue checking next event, eventname = "+event.getEventName());                    
				}
				} catch (InvalidParameterException e) {
				TestLog	.debug(" [BookRecordingTestCase27][waitTimeDone()] Exception Caught:InvalidParameterException "
						+e.getMessage());
			} 
			}
		}
		else {
			TestLog.debug(" [BookRecordingTestCase27][waitTimeDone()] Xtv list size not >1 ie series linking did not happen, FAIL");
		}
		
	}

	public void execute() {
		String eventNameOfSeries = null;	
		
		try {
			TestLog.debug(" [BookRecordingTestCase27][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			/* Get 24 hours events to book series event */
			eventFilter.setEventFilterDuration(EventListHelper.FILTER_DURATION_24_HOURS);
			eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			
			eventListSize = eventList.size();
			TestLog.debug(" [BookRecordingTestCase27][execute()] Size of Event List is = "
							+ eventListSize);
			if(eventListSize>=1) {
				/*book current event for series*/
				event = (Event) recordHelper.getCurrentEvent(eventList);       /* SR: Instead of eventList.elementAt(0) for getting current event,	
				getCurrentEvent() helper method is used to avoid record notification failure if event is ending in 20 seconds */      
				eventNameOfSeries=event.getEventName();
				TestLog.debug(" [BookRecordingTestCase27][execute()] Event name of series = " + eventNameOfSeries);
			
				/* Check if series event */
				if (event.isSeriesEvent()){				
					TestLog.debug(" [BookRecordingTestCase27][execute()] Event is series, booking for series");
					/* Continue with booking event for series */
					recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
					/* wait for notification */			                   
					stall(EventListHelper.WAIT_FOR_NOTIFICATION_120_SECONDS);
				}
				else{
					TestLog.debug(" [BookRecordingTestCase27][execute()] Event is not series, hence cannot continue test");
				}	
			}
			else {
				TestLog.debug(" [BookRecordingTestCase27][execute()] Event list size<1, FAIL");
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase27][execute()] Exception Caught:InvalidParameterException "
							+e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase27][execute()] Exception Caught:NoSuchElementException "
							+e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase27][execute()] Exception Caught:InvalidEventFilterException "
							+e.getMessage());
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase27][execute()] Exception Caught: BookingException"
							+e.getMessage());
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase27][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}
	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
		

		if(true == notificationReceived) {
			return;
		}
       
		TestLog
				.debug(" [BookRecordingTestCase27][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);        
		evtLoc = event.getEventLocator();
		int bookedStatus = BookingType.NONE;
		if (type == XTVEventNotificationType.BOOKED){
			TestLog.debug("[BookRecordingTestCase27][xtvEventNotification]Received XTVEventNotificationType.BOOKED" );	
			try{      
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
			}catch (InvalidParameterException e) {
				TestLog
					.debug(" [BookRecordingTestCase27][xtvEventNotification] Exception Caught:InvalidParameterException "
							+e.getMessage());
			}    
			if (bookedStatus ==BookingType.SERIES_RECORD) {
				TestLog.debug(" [BookRecordingTestCase27][xtvEventNotification] Event is booked for series");
				notificationReceived = true;
				/*wait for some time for chaining events*/
//				timer.schedule(waitTimerTask, EventListHelper.WAIT_TIME_50_SECONDS);	
				/* Overall wait for 60 seconds */
				stall(EventListHelper.WAIT_FOR_NOTIFICATION_60_SECONDS);	
			}
			else {
				TestLog.debug(" [BookRecordingTestCase27][xtvEventNotification] Event is not booked for series, booked type " + bookedStatus);
			}
		}
                
		else{
			TestLog.debug("[BookRecordingTestCase27][xtvEventNotification]Did not receive XTVEventNotificationType.BOOKED FAIL" );					
		} 
		
	}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
			
			
		TestLog.debug(" [BookRecordingTestCase27][recordNotification] Received notification type "
						+ type + " reason");
	}

	
	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase27... ");
		waitTimeDone();
		try {	
			recordHelper.deRegisterRecordListener(this, this);
			
			if(true == foundSeriesLink)
			{
				TestLog.debug(" [BookRecordingTestCase27][unInit()] found the series linked event, PASS");
				setResult(PASS);
			}
			else{
				TestLog.debug(" [BookRecordingTestCase27][unInit()] did not find the series linked event, FAIL");
				setResult(FAIL);
			}
			
			/* SR: Series events for all episodes of booked/recorded/recording are deleted here along with series link */
			XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
			.getXTVEventFilter();
			
			/* Set the filter type as record to list all series recorded and booked events */
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);

			XTVEventList xEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("1 [BookRecordingTestCase27][unInit()] xEventList Size xEventList Size for series filter before deletion =  "
					+ xEventList.size());
			
			/* debug for xtv event to be deleted */
			XTVEvent xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent((XTVEventLocator)recordHelper.currLoc);

			TestLog.info("[BookRecordingTestCase27][unInit()] xEvent to be deleted = "
					+xtvEvent.getEventName());
			
			/* Delete the series link and all episodes booked for recording */
			TestLog.debug(" [BookRecordingTestCase27][unInit] Delete recording called");
			XTVManager.getInstance().cancelXTVEvent((XTVEventLocator)recordHelper.currLoc,CancelOption.DELETE_ALL_EPISODES);
			
			XTVEventList xEventList2 = (XTVEventList) XTVManager.getInstance().getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("2 [BookRecordingTestCase27][unInit()] xEventList Size xEventList Size for series filter after deletion =  "
					+xEventList2.size());			
			
        } catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase27][unInit()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase27][unInit()] Exception Caught:BookingException "
					+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [BookRecordingTestCase27][unInit()] Exception Caught:InvalidLocatorException "
					+e.getMessage());
		}
		/* SR: objects are initialised back to null */
		timer.cancel();
		waitTimerTask.cancel();
		timer=null;
		waitTimerTask=null;
		
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
		waitTimerTask = null;
		event = null;	
		timer = null;
		evtLoc = null;
		eventList = null;
		return;
	}

	/**
	 * The Class RecordTimerTask.
	 */
	private class WaitTimerTask extends TimerTask {
		
		/* (non-Javadoc)
		 * @see java.util.TimerTask#run()
		 */
		 private BookRecordingTestCase27 toCallObject = null;
		
		 public WaitTimerTask(BookRecordingTestCase27 cbObject){
			toCallObject = cbObject;
			}
		public void run() {
			{				
				toCallObject.waitTimeDone();
			}
		}
	}
}


