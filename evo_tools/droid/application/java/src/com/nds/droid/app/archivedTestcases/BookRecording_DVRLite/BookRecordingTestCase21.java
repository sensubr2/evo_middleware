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
 *  File Name           :  BookRecordingTestCase21.java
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
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.CancelOption;


/* TestCase Description - Book the current event of two services and check if recording 2SR */

public class BookRecordingTestCase21 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;	
	private Service service2 = null;	
	int indexOfService = 0;
	boolean notificationRecieved = false;
	int recordingStartedCount = 0;
	XTVEvent xtvEvent = null;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;	
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase21... ");
		
		try {	
			recordHelper = new RecordHelper();
			recordTimerTask = new RecordTimerTask(this);	
			timer = new Timer();	
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service1 = (Service) serList.elementAt(indexOfService);			
			TestLog.debug(" [BookRecordingTestCase21][init()] Service name = "
					+ service1.getServiceName());
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service2"));
			service2 = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase21][init()] Service name = "
					+ service2.getServiceName());
			
		} catch (IllegalArgumentException e){
		    TestLog.debug("IllegalArgumentException");
		} catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][init()] Exception Caught:BookingException ");
		}
		return true;
	}

	public void execute() {		
		
		try {

			TestLog.debug(" [BookRecordingTestCase21][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase21][execute()] Size of Event List is = "
							+ eventList.size());
			
			Event event = (Event) eventList.elementAt(0);			
			
			TestLog.debug(" [BookRecordingTestCase21][execute()] Event name = "
					+ event.getEventName());
			notificationRecieved = false;
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);				

			if (null != xtvEvent){
				TestLog.debug(" [BookRecordingTestCase21][execute()] XTV Event for booked program");				
				}
			else {
				TestLog.debug(" [BookRecordingTestCase21][execute()] XTVEvent for 1st event is returning NULL so FAIL");
				setResult(FAIL);
				}

			eventList = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase21][execute()] Size of Event List is = "
							+ eventList.size());
			
			event = (Event) eventList.elementAt(0);			
			
			TestLog.debug(" [BookRecordingTestCase21][execute()] Event name = "
					+ event.getEventName());
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);				
			if (null != xtvEvent){
				TestLog.debug(" [BookRecordingTestCase21][execute()] XTV Event for booked program");				
				}
			else {
				TestLog.debug(" [BookRecordingTestCase21][execute()] XTVEvent for 2nd event is returning NULL so FAIL");
				setResult(FAIL);
				}

			/* wait for 7 seconds and check if both recordings have started */
			timer.schedule(recordTimerTask, 7000);

			/* Max wait time for notification 10 seconds */
			stall(10000);			

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][execute()] Exception Caught: BookingException");
			setResult(FAIL);
				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase21][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}
	
	public void recordTimeDone() {			
			
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		DVBEventList eventList = null;					
	
		TestLog.debug(" [BookRecordingTestCase21][recordTimeDone()] Done waiting ");			
		
	
		TestLog.debug(" [BookRecordingTestCase21][recordTimeDone()] Getting xtv Event List ");			
	
		try {
			/* get xtv event list to check if recordings started */
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);			
	
			if (null == xtvEventList){
				TestLog.debug(" [BookRecordingTestCase21][execute()] Getting xtv Event List returned NULL ");
				}
			else {
				TestLog.debug(" [BookRecordingTestCase21][execute()] Got xtv Event List size " + xtvEventList.size());					
				}				
			if (xtvEventList.size() > 1){					
				/* Check if got event is recording */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				
				if (RecordStatus.PARTIAL_RECORDING == xtvEvent.getEventRecordStatus() || RecordStatus.RECORDING == xtvEvent.getEventRecordStatus() ){
					xtvEvent = (XTVEvent) xtvEventList.elementAt(1);
					TestLog.debug(" [BookRecordingTestCase21][execute()] 1st recording has started");
					
					if (RecordStatus.PARTIAL_RECORDING == xtvEvent.getEventRecordStatus() || RecordStatus.RECORDING == xtvEvent.getEventRecordStatus()){
						TestLog.debug(" [BookRecordingTestCase21][execute()] 2nd recording has also started");
						setResult(PASS);							
						}
					else {
						TestLog.debug(" [BookRecordingTestCase21][execute()] 2nd recording has not started Failed");
						setResult(FAIL);
						
						}
					}
				else {
					TestLog.debug(" [BookRecordingTestCase21][execute()] 1st recording has not started Failed");
						setResult(FAIL);
					}
				
				}
			else {
				TestLog.debug(" [BookRecordingTestCase21][execute()] xtv event list does not have the 2 bookings");
				setResult(FAIL);
				
				}					
			
		}catch (InvalidParameterException e) {
		TestLog
				.debug(" [BookRecordingTestCase21][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][execute()] Exception Caught: BookingException");
			setResult(FAIL);					
		}
			notificationRecieved = true;
		}

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase21... ");
		
		try {
			if (!notificationRecieved){
				TestLog.debug(" [BookRecordingTestCase21][recordNotification] No notification Recieved for recording start of 2SR ");
				setResult(FAIL);
				}			
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase21][unInit()] Exception Caught:BookingException ");
		}
		timer.cancel();
		recordTimerTask.cancel();
		
		timer=null;
		recordTimerTask=null;
	}

	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {
		
		/* (non-Javadoc)
		 * @see java.util.TimerTask#run()
		 */
		 private BookRecordingTestCase21 toCallObject = null;
		
		 public RecordTimerTask(BookRecordingTestCase21 cbObject){
			toCallObject = cbObject;
			}
		public void run() {
			{				
				toCallObject.recordTimeDone();
			}
		}
	}
}

