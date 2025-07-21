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
 *  File Name           :  BookRecordingTestCase18.java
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
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;




/*TestCase Description - Recordlist with filter Future Record
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase18 extends TestCase implements RecordListener, XTVEventListener{	

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;		
	boolean doneTestWithNotifications = false;
	RecordHelper recordHelper = null;
	boolean record_Scheduled = false;
	Event event = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase18... ");
		
		try {
			recordHelper = new RecordHelper();
			recordTimerTask = new RecordTimerTask(this);
			timer = new Timer();
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(BookRecording_DVRLiteSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(BookRecording_DVRLiteSuite.pseudoNumberService1);
			TestLog.debug(" [BookRecordingTestCase18][init()] Service name = "
					+ service.getServiceName());
			stall(EventListHelper.WAIT_FOR_CHANGE);

		} catch (InvalidLocatorException e) {
			TestLog.debug(" [BookRecordingTestCase18][init()] Exception Caught:InvalidLocatorException "
					+e.getMessage());
		} catch (StreamException e) {
			TestLog.debug(" [BookRecordingTestCase18][init()] Exception Caught:StreamException "
					+e.getMessage());
		} catch (IllegalArgumentException e){
			TestLog.debug(" [BookRecordingTestCase18][init()] Exception Caught:IllegalArgumentException "
					+e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase18][init()] Exception Caught:ServiceNotFoundException "
					+e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase18][init()] Exception Caught:InvalidServiceException "
					+e.getMessage());
		}catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase18][init()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase18][init()] Exception Caught:BookingException "
					+e.getMessage());
		}
		return true;
	}

	public void recordTimeDone() {	
		
		XTVEventList xtvEventList = null;
		DVBEventList eventList = null;		

		TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Recording going on ");		

		TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Getting xtv Event List ");			

		try {
			/* get all xtv event list to check if more than 1 event is there*/
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);			

			if (null == xtvEventList){
				TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Getting xtv Event List returned NULL ");
				}
			else {
				TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Got xtv Event List size " + xtvEventList.size());
				}				
			
			if (xtvEventList.size() <= 1){
				TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Total events in xtv list is not more than 1," +
					"Hence test is not effective");
				}
  			else {				
				TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Getting xtv list for testing filter " + XTVFilterType.BOOKED_FOR_RECORD);
				/* get only checking list filter for xtv event list */
				xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.BOOKED_FOR_RECORD);					
  				}

			if (null == xtvEventList){
				TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Getting xtv Event List returned NULL ");
				}
			else {
				if (xtvEventList.size() < 1){
					TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] List size is zero, hence terminating test");
					}
				else if(xtvEventList.size() > 1){
						TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] List size is more than one, " +
						"List filter getting more than expected events, FAILED");
					}
				else{
					/* Got 1 expected event */
					TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Got xtv Event List for expected filter size " + xtvEventList.size());					
					/* Check if got event is expected event */
					xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
					
					if (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent.getEventRecordStatus()){
						/* check if same booked event is getting recorded or not */ 
				    	TestLog.debug("xtvEvent.getEventName() = " +xtvEvent.getEventName());
				    	TestLog.debug("event.getEventName() = " + event.getEventName());
				    	if(xtvEvent.getEventName()== event.getEventName()){
				    		record_Scheduled = true;
				    	}
						}
					else {
						TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Xtv event type got not expected type, got type " + 
							xtvEvent.getEventRecordStatus());				
						}
					}					
				}									
			}catch (InvalidParameterException e) {
				TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Exception Caught:InvalidParameterException "
							+e.getMessage());
			} catch (BookingException e) {
				TestLog.debug(" [BookRecordingTestCase18][recordTimeDone()] Exception Caught: BookingException"
								+e.getMessage());					
			} 	
			doneTestWithNotifications = true;
		}
	
	public void execute() {		
		DVBEventList eventList = null;
		
		try {
			recordHelper.registerRecordListener(this, this);
			TestLog.debug(" [BookRecordingTestCase18][execute()] called ");
			
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE); 
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
			
			if (eventList != null && eventList.size() > 2) {/* To Do one current recording & other future recordings */
				TestLog
						.debug(" [BookRecordingTestCase18][execute()] Size of Event List is = "
								+ eventList.size());

				/* Record current recording */
				event = (Event) eventList.elementAt(0);
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);

				xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				if (null != xtvEvent) {
					TestLog
							.debug(" [BookRecordingTestCase18][execute()] XTV Event for booked program");
				}

				/*
				 * Record future recording, to make sure the list is getting
				 * only asked filter
				 */
				event = (Event) eventList.elementAt(2); /*
														 * Making sure the event
														 * does not start
														 * recording
														 */
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);

				/*
				 * wait for some seconds for the recording to happen and check
				 * the list
				 */
				timer.schedule(recordTimerTask, EventListHelper.WAIT_FOR_TIMER_5_SECONDS);

				/* Overall wait for 10 seconds */
				stall(EventListHelper.WAIT_FOR_NOTIFICATION);
			} else {
				TestLog.debug("Not enough events to perform booking operation");
			}
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase18][execute()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [BookRecordingTestCase18][execute()] Exception Caught:NoSuchElementException "
					+e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [BookRecordingTestCase18][execute()] Exception Caught:InvalidEventFilterException "
					+e.getMessage());
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase18][execute()] Exception Caught: BookingException"
					+e.getMessage());		
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase18][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}	

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
		/* This notification happens when an event is booked for recording other than tuned channel */
		
		TestLog
				.debug(" [BookRecordingTestCase18][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);

		/* Need not consider this callback in this testcase scenario*/	    
		}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
			
		/* This notification happens when an watching (tuned service) event is booked for recording */	
		TestLog
				.debug(" [BookRecordingTestCase18][recordNotification] Received notification type "
						+ type + " and reason " + reason);		
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase18... ");
		
		try {				
			
			if((doneTestWithNotifications == true)&&(record_Scheduled == true)){
				TestLog.debug(" [BookRecordingTestCase18][unInit] Recieved all Notifications. Testcase PASS ");
				setResult(PASS);
	        }
			else{
				TestLog.debug(" [BookRecordingTestCase18][unInit] Notifications not recieved. Testcase FAIL ");
				setResult(FAIL);
			}
			recordHelper.deRegisterRecordListener(this, this);
				
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase18][unInit()] Exception Caught:InvalidParameterException"
							+e.getMessage());
		} 
		timer.cancel();
		recordTimerTask.cancel();
		timer=null;
		recordTimerTask=null;
		
		
		tcp = null;
		serList = null;
		xtvEvent = null;
		event = null;
		recordHelper = null;
		recordTimerTask = null;
		return;
	}

	
	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {
		
		/* (non-Javadoc)
		 * @see java.util.TimerTask#run()
		 */
		 private BookRecordingTestCase18 toCallObject = null;
		
		 public RecordTimerTask(BookRecordingTestCase18 cbObject){
			toCallObject = cbObject;
			}
		public void run() {
			{	
				toCallObject.recordTimeDone();
			}
		}
	}
}





