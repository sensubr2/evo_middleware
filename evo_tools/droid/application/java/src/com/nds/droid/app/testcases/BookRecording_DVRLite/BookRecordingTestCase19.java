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
 *  File Name           :  BookRecordingTestCase19.java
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
import com.nds.epg.appbase.SortType;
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
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.CancelOption;




/*TestCase Description - Recordlist with filter Recording
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase19 extends TestCase implements RecordListener, XTVEventListener{	

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;		
	boolean doneTestWithNotifications = false;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase19... ");
		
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
			TestLog.debug(" [BookRecordingTestCase19][init()] Service name = "
					+ service.getServiceName());
			
		}catch (InvalidLocatorException e) {
		    TestLog.debug("InvalidLocatorException");
		    e.printStackTrace();
		} catch (StreamException e) {
		    TestLog.debug("StreamException");
		    e.printStackTrace();
		} catch (IllegalArgumentException e){
		    TestLog.debug("IllegalArgumentException");
		} catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][init()] Exception Caught:BookingException ");
		}
		return true;
	}

    public void recordTimeDone() {	
        
        XTVEvent xtvEvent = null;
        XTVEventList xtvEventList = null;
        DVBEventList eventList = null;					
              int recordingStatus = 0;
        TestLog.debug(" [BookRecordingTestCase19][recordTimeDone()] Recording going on ");		

		TestLog.debug(" [BookRecordingTestCase19][recordTimeDone()] Getting xtv Event List ");			

		try {
			/* get all xtv event list to check if more than 1 event is there*/
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);			

			if (null == xtvEventList){
				TestLog.debug(" [BookRecordingTestCase19][execute()] Getting xtv Event List returned NULL ");
				}
			else {
				TestLog.debug(" [BookRecordingTestCase19][execute()] Got xtv Event List size " + xtvEventList.size());
				}				

			if (xtvEventList.size() <= 1){
				TestLog.debug(" [BookRecordingTestCase19][execute()] Total events in xtv list is not more than 1," +
					"Hence test is not effective");
				setResult(FAIL);
				}
  			else {
				TestLog.debug(" [BookRecordingTestCase19][execute()] Getting xtv list for testing filter " + XTVFilterType.RECORDING);
				/* get only checking list filter for xtv event list */
				xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORDING);					
  				}

            if (null == xtvEventList){
                TestLog.debug(" [BookRecordingTestCase19][execute()] Getting xtv Event List returned NULL ");
                setResult(FAIL);
                }
            else {
                if (xtvEventList.size() < 1){
                    TestLog.debug(" [BookRecordingTestCase19][execute()] List size is zero, hence terminating test");
                    setResult(FAIL);
                    }
                else if(xtvEventList.size() > 1){
                        TestLog.debug(" [BookRecordingTestCase19][execute()] List size is more than one, " +
                        "List filter getting more than expected events, FAILED");
                        setResult(FAIL);
                    }
                else{
                    /* Got 1 expected event */
                    TestLog.debug(" [BookRecordingTestCase19][execute()] Got xtv Event List for expected filter size " + xtvEventList.size());					
                    /* Check if got event is expected event */
                    xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
                    recordingStatus = xtvEvent.getEventRecordStatus() ;
                    if (RecordStatus.RECORDING == recordingStatus|| RecordStatus.PARTIAL_RECORDING == recordingStatus){
                            setResult(PASS);
                        }
                    else {
                        TestLog.debug(" [BookRecordingTestCase19][execute()] Xtv event type got not expected type, got type " + 
                            recordingStatus);				
                        setResult(FAIL);
                        }
                    }
                    
                }						
            
            }catch (InvalidParameterException e) {
                TestLog
                    .debug(" [BookRecordingTestCase19][execute()] Exception Caught:InvalidParameterException ");
                setResult(FAIL);
            } catch (BookingException e) {
                TestLog
                        .debug(" [BookRecordingTestCase19][execute()] Exception Caught: BookingException");
                setResult(FAIL);					
            } 	
            doneTestWithNotifications = true;
        }
    
    public void execute() {		
        Event event = null;
        DVBEventList eventList = null;
        
        try {

			TestLog.debug(" [BookRecordingTestCase19][execute()] called ");
			
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(3); /* To Do one current recording & other future recordings */
			eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [BookRecordingTestCase19][execute()] Size of Event List is = "
							+ eventList.size());		

			/* Record current recording */
			event = (Event) eventList.elementAt(0);
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);				

			/* Record future recording, to make sure the list is getting only asked filter */			
			event = (Event) eventList.elementAt(2); /* Making sure the event does not start recording */
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);	

			/* wait for some seconds for the recording to happen and check the list */
  			timer.schedule(recordTimerTask, 5000);			

			/* Overall wait for 10 seconds */
  			stall(10000);
			
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][execute()] Exception Caught: BookingException");
			setResult(FAIL);
				
		} catch (Exception e) {
			TestLog.debug(" [BookRecordingTestCase19][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}	

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
		/* This notification happens when an event is booked for recording other than tuned channel */
			
		TestLog
				.debug(" [BookRecordingTestCase19][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);

		/* Need not consider this callback in this testcase scenario*/	    
		}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
			
		/* This notification happens when an watching (tuned service) event is booked for recording */	
		TestLog
				.debug(" [BookRecordingTestCase19][recordNotification] Received notification type "
						+ type + " and reason " + reason);		
	}	

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase19... ");
		
		try {				
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
			if (false == doneTestWithNotifications){
				TestLog
					.debug(" [BookRecordingTestCase19][unInit()] Time out notification not called ");
				setResult(FAIL);
				}
				
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase19][unInit()] Exception Caught:BookingException ");
		}
		
		timer.cancel();
		recordTimerTask.cancel();
		
		
		timer=null;
		recordTimerTask=null;
	
		return;
	}

	
	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {
		
		/* (non-Javadoc)
		 * @see java.util.TimerTask#run()
		 */
		 private BookRecordingTestCase19 toCallObject = null;
		
		 public RecordTimerTask(BookRecordingTestCase19 cbObject){
			toCallObject = cbObject;
			}
		public void run() {
			{				
				toCallObject.recordTimeDone();
			}
		}
	}
}





