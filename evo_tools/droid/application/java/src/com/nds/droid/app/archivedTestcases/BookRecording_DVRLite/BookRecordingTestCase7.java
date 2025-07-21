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
 *  File Name           :  BookRecordingTestCase7.java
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
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.CancelOption;



/*TestCase Description - Cancel a booking of type RECORD
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase7 extends TestCase implements RecordListener, XTVEventListener{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	boolean notificationRecieved = false;
	boolean bookingSuccess = false;
	XTVEvent xtvEvent = null;
	int sizeOfXTVListBeforeDeletion = 0;
	int sizeOfXTVListAfterDeletion = 0;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase7... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase7][init()] Service name = "
					+ service.getServiceName());
			
		}catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][init()] Exception Caught:InvalidParameterException ");
		}catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][init()] Exception Caught:BookingException ");
		}
		
		return true;
	}

	public void execute() {		
		
		try {

			TestLog.debug(" [BookRecordingTestCase7][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase7][execute()] Size of Event List is = "
							+ eventList.size());
			/* Get future event */
			Event event = (Event) eventList.elementAt(1);			
			
			TestLog.debug(" [BookRecordingTestCase7][execute()] Event name = "
					+ event.getEventName());
			notificationRecieved = false;
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);				

			if (null != xtvEvent){
				TestLog.debug(" [BookRecordingTestCase7][execute()] XTV Event for booked program");				
				}
			

			/* Max wait time for notification 5 seconds */
			stall(5000);			

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][execute()] Exception Caught: BookingException");
			setResult(FAIL);
				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase7][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){	
			
			
		/* This notification happens when an event is booked for recording other than tuned channel */
		
		TestLog
				.debug(" [BookRecordingTestCase7][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);		

	   /* Avoiding any suprious notifications */		
		if(notificationRecieved){
			return;
			}

		try {

			if (!bookingSuccess){
			    if (type == XTVEventNotificationType.BOOKED){
					TestLog.debug(" [BookRecordingTestCase7][recordNotification] Record Started ");
					bookingSuccess = true;
					XTVEventList xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
					sizeOfXTVListBeforeDeletion = xtvEventList.size();
					try {
						TestLog.debug(" [BookRecordingTestCase7][recordNotification] Cancel Record");
						/* Delete a future recording */
						XTVManager.getInstance().cancelXTVEvent(eventLocator,CancelOption.DELETE);
						}catch(InvalidParameterException e) {
							TestLog.debug(" [BookRecordingTestCase7][recordNotification] Exception Caught:InvalidParameterException ");
						}catch(BookingException e) {
							TestLog.debug(" [BookRecordingTestCase7][recordNotification] Exception Caught:BookingException ");
						}
			    	}
				}
			else {
				TestLog.debug(" [BookRecordingTestCase7][recordNotification] Future record cancel notification expecting ");
				/* Expecting a Record Cancel Notification */
				if (type == XTVEventNotificationType.CANCELED){
					TestLog.debug(" [BookRecordingTestCase7][recordNotification] Recording CANCELED ");
					/* check if xtvEventList size is reduced by one */
					XTVEventList xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
					sizeOfXTVListAfterDeletion = xtvEventList.size();

					if (sizeOfXTVListAfterDeletion == (sizeOfXTVListBeforeDeletion - 1)){
						setResult(PASS);
						}
					else
						{
						TestLog.debug(" [BookRecordingTestCase7][recordNotification] Future record cancel notification arrived," + 
							"but list size not reduced before del size " + sizeOfXTVListBeforeDeletion + " after del size " + sizeOfXTVListAfterDeletion);
						setResult(FAIL);
						}
					}
				else {
					TestLog.debug(" [BookRecordingTestCase7][recordNotification] Future record cancel notification not got");					
					setResult(FAIL);
					}
				notificationRecieved = true;
				}	
			}catch (InvalidParameterException e) {			
				TestLog.debug(" [BookRecordingTestCase7][init()] Exception Caught:InvalidParameterException ");
				}catch (BookingException e) {
				TestLog.debug(" [BookRecordingTestCase7][execute()] Exception Caught: BookingException");
					}
		}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog
				.debug(" [BookRecordingTestCase7][recordNotification] Received notification type "
						+ type + " and reason " + reason);

		/* Need not consider this callback in this testcase scenario */
	}

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase7... ");
		
		try {
			if (!notificationRecieved){
				TestLog.debug(" [BookRecordingTestCase7][recordNotification] No notification Recieved ");
				setResult(FAIL);
				}
				
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase7][unInit()] Exception Caught:BookingException ");
		}
		return;
	}
}

