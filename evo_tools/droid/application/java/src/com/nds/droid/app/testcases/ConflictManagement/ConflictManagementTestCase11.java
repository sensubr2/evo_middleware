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
 *  Task/Module Name    :  conflict management
 *  File Name           :  ConflictManagementTestCase11.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.ConflictManagement;

import java.util.NoSuchElementException;
import java.util.Timer;

import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;


/* TestCase Description - Recording Time Conflict, Resolve & Confirm Resolve */

/* This testcase would resolve RTC and check if tune channel is same
   and the event cancelled recording as stopped */

public class ConflictManagementTestCase11 extends TestCase implements RecordListener, 
			XTVEventListener, ConflictListener, ConflictListenerEx {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;	
	private Service service2 = null;
	private Service service3 = null;	
	int indexOfService = 0;
	boolean notificationRecieved = false;
	private Timer timer = null;	
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	Event event1 = null;
	Event event2 = null;
	boolean ignoreSupriousNotifications = false;
	Stream stream = null;
	String firstServiceName = null;
	boolean resolved = false;
	Event eventAffected = null; 		
	boolean foundEvent1 = false, foundEvent2 = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init ConflictManagementTestCase11... ");
		TuneToService();
		return true;
	}

	public void execute() {			
		TestLog.debug(" [ConflictManagementTestCase11][execute()] called ");
		BookForRecording();
		if(notificationRecieved && (foundEvent1 == false) && (foundEvent2 == false))	{
				stall(10000);			// Wait for the recording to stop
		}
}

	public void unInit() {
		TestLog.debug(" Inside uninit ConflictManagementTestCase11... ");
		
		try {
			if (!notificationRecieved){
				TestLog.debug(" [ConflictManagementTestCase11][unInit()] No RTC notification Recieved");
				setResult(FAIL);
				}			
			ResourceConflictManager.getInstance().registerConflictEventListenerEx(CONFLICT_NOTIFICATION_TYPE_RESOLVED, this);
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [ConflictManagementTestCase11][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [ConflictManagementTestCase11][unInit()] Exception Caught:BookingException ");
		}
	}

	private void TuneToService()
	{
		
		try {	
			recordHelper = new RecordHelper();
			timer = new Timer();	
			recordHelper.registerRecordListener(this, this);
			recordHelper.registerRCMListener(this);
			recordHelper.deleteAllRecords();
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
				.getIntParamValue(tcp, "Service1"));
			service1 = (Service) serList.elementAt(indexOfService); 		
			TestLog.debug(" [ConflictManagementTestCase11][init()] Service name = "
				+ service1.getServiceName());
			indexOfService = serList.findService(ParameterExtractor
				.getIntParamValue(tcp, "Service2"));
			service2 = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [ConflictManagementTestCase11][init()] Service name = "
				+ service2.getServiceName());
			indexOfService = serList.findService(ParameterExtractor
				.getIntParamValue(tcp, "Service3"));
			service3 = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [ConflictManagementTestCase11][init()] service3 name = "
				+ service3.getServiceName());
						
			/* Tune to a service1 */
			serviceSelector.tuneToChannel(ParameterExtractor
				.getIntParamValue(tcp, "Service1"));
						
						
			stream = StreamManager.getInstance().getStream();
			firstServiceName = stream.getService().getServiceName();
			stall(14000);
						
			}catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.debug("StreamException");
				e.printStackTrace();
			} catch (IllegalArgumentException e){
				TestLog.debug("IllegalArgumentException");
			} catch (ServiceNotFoundException e) {
				TestLog.debug(" [BookRecordingTestCase11][init()] Exception Caught:ServiceNotFoundException ");
			} catch (InvalidServiceException e) {
				TestLog.debug(" [BookRecordingTestCase11][init()] Exception Caught:InvalidServiceException ");
			}catch (InvalidParameterException e) {
				TestLog.debug(" [BookRecordingTestCase11][init()] Exception Caught:InvalidParameterException ");
			} catch (BookingException e) {
				TestLog.debug(" [BookRecordingTestCase11][init()] Exception Caught:BookingException ");
			}
	}

	private void BookForRecording()
	{
        int waittime=0,i=0;
		try {		
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
				.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(3);
			DVBEventList eventList = (DVBEventList) service2
				.getServiceEventList(eventFilter);
			TestLog.debug(" [ConflictManagementTestCase11][init()] Size of Event List is = " + eventList.size());
						
            event1=recordHelper.getCurrentEvent(eventList);					
			eventList = (DVBEventList) service3.getServiceEventList(eventFilter);
			TestLog.debug(" [ConflictManagementTestCase11][init()] Size of Event List2 is = " + eventList.size());
						
            event2=recordHelper.getCurrentEvent(eventList);					
			TestLog.debug(" [ConflictManagementTestCase11][init()] Event name = " + event1.getEventName());
			TestLog.debug(" [ConflictManagementTestCase11][init()] Event name2 = " + event2.getEventName());
		
			
			
			/* Book for recording 2 current events to cause RTC*/
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);	
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);			
			
			/* Max wait time for notification 10 seconds */
			stall(10000);			
			
			} catch (InvalidParameterException e) {
				TestLog.debug(" [ConflictManagementTestCase11][init()] Exception Caught:InvalidParameterException ");
				setResult(FAIL);
			} catch (NoSuchElementException e) {
				TestLog.debug(" [ConflictManagementTestCase11][init()] Exception Caught:NoSuchElementException ");
				setResult(FAIL);
			} catch (InvalidEventFilterException e) {
				TestLog.debug(" [ConflictManagementTestCase11][init()] Exception Caught:InvalidEventFilterException ");
				setResult(FAIL);
			} catch (BookingException e) {
				TestLog.debug(" [ConflictManagementTestCase11][init()] Exception Caught: BookingException" + e.getMessageId());
				setResult(FAIL);
			} catch (Exception e) {
				TestLog.debug(" [ConflictManagementTestCase11][init()] Exception Caught:" + e.getMessage());
				setResult(FAIL);
			}	
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {
			int conflictSession = 0;
			XTVEventLocator xtvEventLoc = null;
			XTVEventList conflictEventList = null;			
			int i = 0;
			boolean foundFirst = false, foundEvent = false;

			if (ignoreSupriousNotifications){
				return true;
				}
			
			ignoreSupriousNotifications = true;

			try {			
				notificationRecieved = true;
				if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
					TestLog.debug(" [ConflictManagementTestCase11][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");				
					if (conflictReason == ConflictReason.RECORD_STARTING) {
						TestLog.debug(" [ConflictManagementTestCase11][conflictNotification] ConflictReason.RECORD_STARTING notification Recieved");										

						/* Resolution */
						/* Cancel the first event and check resolution */
						conflictSession = ResourceConflictManager.getInstance()
								.openConflictSession(conflictIdentifier);
						
						/* Get the conflicting event list */
						conflictEventList = (XTVEventList) ResourceConflictManager
								.getInstance().getConflictEventList(conflictIdentifier, conflictSession,
										QueryType.MONITORING_AFFECTING_SET);
						TestLog.debug(" [ConflictManagementTestCase11][conflictNotification()] Got conflcit xtv Event List size " + conflictEventList.size());					
						for (i = 0; i < conflictEventList.size(); i++) {
							xtvEventLoc = (XTVEventLocator) conflictEventList.getEventLocatorAt(i);
							if (xtvEventLoc != null) {
								/* Check if Affecting Event */
								if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID) {
									foundEvent = true;
									/* First Affecting Event, Use for resolving */
									eventAffected = (XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLoc);
									TestLog.debug(" [ConflictManagementTestCase11][conflictNotification()] Resolve by cancelling Event Name " + eventAffected.getEventName());					
								TestLog
										.debug(" [ConflictManagementTestCase11][conflictNotification()] Resolve by cancelling Event Name "
												+ eventAffected.getEventName());
									ResourceConflictManager.getInstance().
													cancelEventInResolution(conflictIdentifier, conflictSession, (EventLocator) xtvEventLoc);
													TestLog.debug(" [ConflictManagementTestCase11][conflictNotification()] Checking resolve, Success, Now commit");
													if (ResourceConflictManager.getInstance().
														commitResolution(conflictIdentifier, conflictSession, true)) {
															TestLog.debug(" [ConflictManagementTestCase11][conflictNotification()] Committed and Resolved Success");																														
															resolved = true;
														}
													else {
														TestLog.debug(" [ConflictManagementTestCase11][conflictNotification()] Committed Resolved Failed");														
														}																						
									break;
									}
								}															
							}							
						}
					else {
						TestLog.debug(" [ConflictManagementTestCase11][conflictNotification]ConflictReason.RECORD_STARTING notification not Recieved, reason " + conflictReason);				
						setResult(FAIL);
						}				
					}
				else {
					TestLog.debug(" [ConflictManagementTestCase11][conflictNotification]ConflictType.TUNER_IMMEDIATE notification not Recieved,  type received is " + xtvConflictType);				
					setResult(FAIL);
					}	

				ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);				
			} catch (ConflictException e) {
				TestLog.debug("ConflictException");
				setResult(FAIL);
				}catch (InvalidLocatorException e) {
				TestLog
					.debug(" [BookRecordingTestCase11][conflictNotification()] Exception Caught:InvalidLocatorException ");
				}catch (BookingException e) {
				TestLog
					.debug(" [BookRecordingTestCase11][conflictNotification()] Exception Caught:InvalidServiceException ");
				}catch (InvalidParameterException e) {
				TestLog
					.debug(" [BookRecordingTestCase11][conflictNotification()] Exception Caught:InvalidParameterException ");
				}				
		
			return true;
		}
	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
		/* This notification happens when an event is booked for recording other than tuned channel */
		
		TestLog.debug(" [ConflictManagementTestCase11][xtvEventNotification] Received notification type " + type);

		/* Need not consider this callback in this testcase scenario*/	    
		}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
			
	    TestLog.debug(" [ConflictManagementTestCase11][recordNotification()] Received notification type " + type);		
		try	{
				TestLog.debug(" [ConflictManagementTestCase11][recordNotification()] called ");
				if (resolved){
					if ( 0 == service1.getServiceName().compareTo(firstServiceName)){
						TestLog.debug(" [ConflictManagementTestCase11][recordNotification()] Service did not Tune successful, now check xtvlist for event recording stopped");										
						if (checkIfEventIsStoppedRecording(eventAffected)){
							TestLog.debug(" [ConflictManagementTestCase11][recordNotification()] Recording is stopped, PASS");										
							setResult(PASS);																	
						}
						else {
							TestLog.debug(" [ConflictManagementTestCase11][recordNotification()] Recording not stopped, FAIL");																		
							setResult(FAIL);
						}
					}
					else {
						TestLog.debug(" [ConflictManagementTestCase11][recordNotification()]FAILED RTC cancelled, but tune has happened to service " + firstServiceName);
						setResult(FAIL);
					}
				}
				else {
					TestLog.debug(" [ConflictManagementTestCase11][recordNotification()] Resolve failed, cannot continue");
					setResult(FAIL);
				}
		}catch (InvalidServiceException e) {
			TestLog.debug(" [ConflictManagementTestCase11][recordNotification()] Exception Caught:InvalidServiceException ");
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase11][recordNotification()] Exception Caught:StreamException ");
		}
	}

	/* Check if the 2 recordings happenning are not cancelled */
	public boolean checkIfEventIsStoppedRecording(Event cancelledEvent ){
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;

		try {
		
			/* get all xtv event list to check if event are recording */
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);

			TestLog.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Got xtv Event List size " + xtvEventList.size());

			for(int i = 0; i < xtvEventList.size(); i++){
				xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
				if (0 == cancelledEvent.getEventName().compareTo(xtvEvent.getEventName())){
					TestLog.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Found cancelled event in list, check if recording stopped ");
					if ((RecordStatus.RECORDING != xtvEvent.getEventRecordStatus()) &&
						(RecordStatus.SCHEDULED_TO_RECORD != xtvEvent.getEventRecordStatus()) &&
						(RecordStatus.PARTIAL_RECORDING != xtvEvent.getEventRecordStatus())){
						TestLog.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Event is not recording ");
						TestLog
								.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Event is not recording "
										+ cancelledEvent.getEventName());
						foundEvent1 = true;
						}
					else {
						TestLog.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Event recording status " +
										xtvEvent.getEventRecordStatus());
						foundEvent1 = false;					
						}				
					}
				else if(0 == event2.getEventName().compareTo(xtvEvent.getEventName())){
					TestLog.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Found Event2 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent.getEventRecordStatus()) ||
						(RecordStatus.SCHEDULED_TO_RECORD== xtvEvent.getEventRecordStatus()) ||
						(RecordStatus.PARTIAL_RECORDING== xtvEvent.getEventRecordStatus())){
						TestLog.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Event is recording ");
						foundEvent2 = true;
					}
					else {
						TestLog.debug(" [ConflictManagementTestCase11][checkIfEventsAreRecording()] Event Not recording status " +
										xtvEvent.getEventRecordStatus());
						foundEvent2 = false;					
					}				
				}			
			}		
		}catch (InvalidParameterException e){
				TestLog.debug("InvalidParameterException");
				return false;
				}catch (BookingException e){
				TestLog.debug("BookingException");
				return false;
				}

		if (foundEvent1 && foundEvent2){
			return true;
			}
		else {
			return false;
			}	
		}
	
	/*Testing Conflictresolved notification*/
	public void conflictNotificationEx(ConflictInfo conflictInfo){
		TestLog.debug("Reason " + conflictInfo.getConflictReason()
                + "Type" + conflictInfo.getConflictType() + "Notification Type"
                + conflictInfo.getNotificationType());
	}
}

