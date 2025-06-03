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
 *  File Name           :  BookRecordingTestCase13.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;
import java.util.Timer;
import java.util.TimerTask;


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



/*TestCase Description - Check if recording duration is progressing
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase13 extends TestCase implements RecordListener, XTVEventListener{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;	
	boolean recordStarted = false;
	XTVEvent xtvEvent = null;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;	
	int startDuration = 0;
	int endDuration = 0;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase13... ");
		
		try {
			recordHelper = new RecordHelper();
			recordTimerTask = new RecordTimerTask(this);	
			timer = new Timer();	
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			TestLog.debug(" [BookRecordingTestCase13][init()] Service name = "
					+ service.getServiceName());
			
		} catch (InvalidLocatorException e) {
		    TestLog.debug("InvalidLocatorException");
		    e.printStackTrace();
		} catch (StreamException e) {
		    TestLog.debug("StreamException");
		    e.printStackTrace();
		} catch (IllegalArgumentException e){
		    TestLog.debug("IllegalArgumentException");
		} catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][init()] Exception Caught:BookingException ");
		}
		
		return true;
	}

	public void execute() {				
		int eventListSize = 0;
		try {

			TestLog.debug(" [BookRecordingTestCase13][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			eventListSize = eventList.size();
			TestLog
					.debug(" [BookRecordingTestCase13][execute()] Size of Event List is = "
							+ eventListSize);
			if(eventListSize >= 1) {
				/* Get current event */
				Event event = (Event) eventList.elementAt(0);			
			
			TestLog.debug(" [BookRecordingTestCase13][execute()] Event name = "
					+ event.getEventName());
				
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
				xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);				

				if (null != xtvEvent){
					TestLog.debug(" [BookRecordingTestCase13][execute()] XTV Event for booked program");
					/* overall wait for 40 seconds to check recording progress of 30 seconds */
					stall(40*1000);
				}
				else {
					TestLog.debug(" [BookRecordingTestCase13][execute()] XTV Event list is NULL, FAIL");
					setResult(FAIL);
				}
			}
			else
			{
				TestLog.debug(" [BookRecordingTestCase13][execute()] Event list size < 1, FAIL");
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][execute()] Exception Caught: BookingException");
			setResult(FAIL);
				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase13][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){				
			
		
		TestLog
				.debug(" [BookRecordingTestCase13][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);	

		}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
			
		
		TestLog
				.debug(" [BookRecordingTestCase13][recordNotification] Received notification type "
						+ type + " and reason " + reason);

		/* Avoiding any suprious notifications */		
		if(recordStarted){
			return;
			}

		try {
			if(!recordStarted){
				if (type == RecordNotificationType.RECORD_STARTED){
					TestLog.debug(" [BookRecordingTestCase13][recordNotification] Record Started," +
						"waiting for 30 seconds and check progress");
					recordStarted = true;
					XTVEventList xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
					xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
					startDuration = xtvEvent.getEventRecordDuration();					

					/* wait for approx 30seconds and check duration of recording */
					timer.schedule(recordTimerTask, 31000);
					}
				}

			}catch (BookingException e) {
				TestLog.debug(" [BookRecordingTestCase13][recordNotification()] Exception Caught: BookingException");
			}catch (InvalidParameterException e) {
					TestLog
					.debug(" [BookRecordingTestCase13][recordNotification()] Exception Caught:InvalidParameterException ");
				setResult(FAIL);
			} 
	}
	
	public void recordTimeDone() {						
	
		TestLog.debug(" [BookRecordingTestCase13][recordTimeDone()] Done waiting ");	
		
		try {
			XTVEventList xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
					xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
			/* Get Record duration to check progress */
			endDuration = xtvEvent.getEventRecordDuration();
			}catch (BookingException e) {
				TestLog.debug(" [BookRecordingTestCase13][recordTimeDone()] Exception Caught: BookingException");
			}catch (InvalidParameterException e) {
					TestLog
					.debug(" [BookRecordingTestCase13][recordTimeDone()] Exception Caught:InvalidParameterException ");
				setResult(FAIL);
			} 			
			
		
		if ((endDuration - startDuration) >= (30*1000)){
			TestLog.debug(" [BookRecordingTestCase13][recordTimeDone()] recorded 30 seconds, Recorded duration " + 
				(endDuration - startDuration)/1000 + " seconds");
			setResult(PASS);
			}
		else {
			TestLog.debug(" [BookRecordingTestCase13][recordTimeDone()] Failed to record 30 seconds, Recorded duration " + 
				(endDuration - startDuration)/1000 + " seconds");
			setResult(FAIL);
			}					
		}

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase13... ");
		
		try {
			if (!recordStarted){
				TestLog.debug(" [BookRecordingTestCase13][unInit] No notification Recieved ");
				setResult(FAIL);
				}
				
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase13][unInit()] Exception Caught:BookingException ");
		}
		
		recordTimerTask.cancel();
		timer.cancel();

		recordTimerTask = null;
		timer = null;
		
	}
	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {
		
		/* (non-Javadoc)
		 * @see java.util.TimerTask#run()
		 */
		 private BookRecordingTestCase13 toCallObject = null;
		
		 public RecordTimerTask(BookRecordingTestCase13 cbObject){
			toCallObject = cbObject;
			}
		public void run() {
			{				
				toCallObject.recordTimeDone();
			}
		}
	}

}

