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
 *  File Name           :  BookRecordingTestCase10.java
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
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.CancelOption;

import com.nds.epg.xtvsi.XTVEventList; 
import com.nds.epg.xtvsi.XTVFilterType;

/*TestCase Description - Record a current event for sometime after sometime stop the recording and delete it
  
 */

public class BookRecordingTestCase10 extends TestCase implements RecordListener, XTVEventListener{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	boolean notificationRecieved = false;
	boolean recordingStarted = false;
	boolean recordingStopped = false;
	int sizeOfXTVListBeforeDeletion = 0;
	int sizeOfXTVListAfterDeletion = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	Event event = null;
    
	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase10... ");
		
		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			TestLog.debug(" [BookRecordingTestCase10][init()] Service name = "
					+ service.getServiceName());

			/* book the current event for recording */
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase10][init()] Size of Event List is = "
							+ eventList.size());			
			event = (Event) eventList.elementAt(0);						
			TestLog.debug(" [BookRecordingTestCase10][execute()] Event name = "
					+ event.getEventName());			
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);				

			if (null != xtvEvent){
				TestLog.debug(" [BookRecordingTestCase10][init()] XTV Event for booked program");				
				}	
			/* Max wait time for notification 20 seconds */
			stall(20000);			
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
					.debug(" [BookRecordingTestCase10][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase10][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase10][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase10][init()] Exception Caught:BookingException ");
		}catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase10][init()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase10][init()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {		
		TestLog.debug(" [BookRecordingTestCase10][execute()] called ");
		
		TestLog
					.debug(" [BookRecordingTestCase10][execute()] Stopping the recording");    
		if(recordingStarted == true) {
			try { 
				XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),CancelOption.USER_RECORD_SUSPEND);
				stall(60000);	/* wait for notificaiton */
			} catch (InvalidParameterException e) {
				TestLog
					.debug(" [BookRecordingTestCase10][execute()] Exception Caught:InvalidParameterException ");
				setResult(FAIL);
			} catch (BookingException e) {
				TestLog
					.debug(" [BookRecordingTestCase10][execute()] Exception Caught: BookingException");
				setResult(FAIL);            			
			} 
		}
		else {
			TestLog
				.debug(" [BookRecordingTestCase10][execute()] Trying to stop recording without starting it, FAIL ");
			setResult(FAIL);            
		}
				
		
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
		
		
		TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Received notification type " + type);
		TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Received evnt  type " + eventPropertyType);


		/* Avoiding any suprious notifications */		
		if(notificationRecieved){ 
			return;
		} 
		try { 
			if (recordingStopped)
			{ /* Recording is stopped and waiting for Cancel Notification */
				TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] record cancel notification expecting ");
				/* Expecting a Record Cancel Notification */
				if (type == XTVEventNotificationType.CANCELED)
				{ 
					TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Recording Deleted "); 
					/* check if xtvEventList size is reduced by one */
					XTVEventList xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD); 
					sizeOfXTVListAfterDeletion = xtvEventList.size();
					if (sizeOfXTVListAfterDeletion == (sizeOfXTVListBeforeDeletion - 1))
					{ 
						setResult(PASS);
					} 
					else {
						TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Record cancel notification arrived," 
							+ "but list size not reduced. Before del size " + sizeOfXTVListBeforeDeletion 
							+ " after del size " + sizeOfXTVListAfterDeletion); 
						setResult(FAIL);
					} 
				} 
				else { 
					TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Record cancel notification not got"); 
					setResult(FAIL);
				} 
				notificationRecieved = true;
				} 
			else { 
				TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Recording still not completed "); 
			} 
		}catch (InvalidParameterException e) 
		{
			TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Exception Caught:InvalidParameterException "); 
		}catch (BookingException e) {
				TestLog.debug(" [BookRecordingTestCase10][xtvEventNotification] Exception Caught: BookingException"); 
		}

			    
	}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
		TestLog.debug(" [BookRecordingTestCase10][recordNotification] reason " + reason);	
			
		TestLog.debug(" [BookRecordingTestCase10][recordNotification] Received notification type " + type);	
        
		if(!notificationRecieved){
			switch(type){
				case RecordNotificationType.RECORD_STARTED:                                   
					TestLog.debug(" [BookRecordingTestCase10][recordNotification] Record Started ");     
					recordingStarted = true;
					break;
				case RecordNotificationType.RECORD_STOPED:
					recordingStopped = true;
				try {
				XTVEventList xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
				sizeOfXTVListBeforeDeletion = xtvEventList.size();
				
					TestLog.debug(" [BookRecordingTestCase10][recordNotification] Delete Record");
					/* Delete the recorded event */
					XTVManager.getInstance().cancelXTVEvent(eventLocator,CancelOption.DELETE);
				}catch(InvalidParameterException e) {
					TestLog.debug(" [BookRecordingTestCase10][recordNotification] Exception Caught:InvalidParameterException ");
				}catch(BookingException e) {
					TestLog.debug(" [BookRecordingTestCase10][recordNotification] Exception Caught:BookingException ");
				}
				  
				TestLog.debug(" [BookRecordingTestCase10][recordNotification] Recording Stopped ");
    								
				break;
				default:
					TestLog.debug(" [BookRecordingTestCase10][recordNotification] Notification not expected =  "+type);                    
				break;		    	
		}
              
            }
		else {
			TestLog.debug(" [BookRecordingTestCase10][recordNotification] stop notification already received so ignore");  
		}
				
	}

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase10... ");
		
		try {
			if (!notificationRecieved){
				TestLog.debug(" [BookRecordingTestCase10][unInit()] No notification Recieved ");
				setResult(FAIL);
				}
				
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase10][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase10][unInit()] Exception Caught:BookingException ");
		}
		return;
	}
}


