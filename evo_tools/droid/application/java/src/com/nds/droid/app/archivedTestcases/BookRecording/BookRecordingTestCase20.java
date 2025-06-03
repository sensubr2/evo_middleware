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
 *  File Name           :  BookRecordingTestCase20.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.BookRecording;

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
import com.nds.core.epg.system.PVRControlImpl;

/*TestCase Description - Recordlist with filter Recorded
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase20 extends TestCase implements RecordListener, XTVEventListener{	

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;	
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;	
	EventLocator recordingEventLoc = null;
	boolean doneTestWithNotifications = false;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase20... ");
		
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
			TestLog.debug(" [BookRecordingTestCase20][init()] Service name = "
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
					.debug(" [BookRecordingTestCase20][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase20][init()] Exception Caught:InvalidServiceException ");
		}catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase20][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase20][init()] Exception Caught:BookingException ");
		}
		return true;
	}

	public void recordTimeDone() {	
		
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		DVBEventList eventList = null;					

		TestLog.debug(" [BookRecordingTestCase20][recordTimeDone()] Done waiting ");			
		

		TestLog.debug(" [BookRecordingTestCase20][recordTimeDone()] Getting xtv Event List ");			

		try {
			/* get all xtv event list to check if more than 1 event is there*/
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);			

            if (null == xtvEventList){
                TestLog.debug(" [BookRecordingTestCase20][execute()] Getting xtv Event List returned NULL , FAIL");
                            setResult(FAIL);
                }
            else if(xtvEventList.size() < 1){
                TestLog.debug(" [BookRecordingTestCase20][execute()] Got xtv Event List size < 1 FAIL " + xtvEventList.size());
                            setResult(FAIL);
                }			
            else {
                    TestLog.debug(" [BookRecordingTestCase20][execute()] Getting xtv list for testing filter " + XTVFilterType.RECORDED_ON_DISK);
                    /* get only checking list filter for xtv event list */
                    xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORDED_ON_DISK);					
                    

                    if (null == xtvEventList){
                    TestLog.debug(" [BookRecordingTestCase20][execute()] Getting xtv Event List returned NULL ");
                    setResult(FAIL);
                    }
                    else {
                        if (xtvEventList.size() < 1){
                            TestLog.debug(" [BookRecordingTestCase20][execute()] List size is zero, hence terminating test");
                            setResult(FAIL);
                        }
                       
                        else{                            
                            TestLog.debug(" [BookRecordingTestCase20][execute()] Got xtv Event List for expected filter size " + xtvEventList.size());					
                            /* Check if got event is expected event */
                            xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
                            
                            if (RecordStatus.FULLY_RECORDED == xtvEvent.getEventRecordStatus()){
                                    setResult(PASS);
                            }
                            else {
                                TestLog.debug(" [BookRecordingTestCase20][execute()] Xtv event type got not expected type, got type " + 
                                    xtvEvent.getEventRecordStatus());				
                                setResult(FAIL);
                            }						
                 
                            }
                }
                
            }
            }catch (InvalidParameterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase20][execute()] Exception Caught:InvalidParameterException ");
                setResult(FAIL);
            } catch (BookingException e) {
                TestLog
                        .debug(" [BookRecordingTestCase20][execute()] Exception Caught: BookingException");
                setResult(FAIL);					
            }
                
            doneTestWithNotifications = true;
        }
    
    public void execute() {		
        Event event_recording = null;
        Event event = null;
        DVBEventList eventList = null;
        PVRControlImpl pvrControl = new PVRControlImpl();
        int endGuardTime = 0;
        
        
        try {

            TestLog.debug(" [BookRecordingTestCase20][execute()] called ");
            
            DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
                    .getDVBEventFilter();
            eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
            eventFilter.setEventFilterMaxEvent(4); /* To Do one full recording & 2 future recordings */
            eventList = (DVBEventList) service
                    .getServiceEventList(eventFilter);
            TestLog
                    .debug(" [BookRecordingTestCase20][execute()] Size of Event List is = "
                            + eventList.size());		
           
            if(eventList.size() >= 4)
            {
                /* Record full event */
                event_recording = (Event) eventList.elementAt(1);
                recordHelper.addXTVBooking(event_recording, BookingType.SCHEDULER_RECORD);		

			/* Record future recording, to make sure the list is getting only asked filter */			
			event = (Event) eventList.elementAt(2); 
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);	
			
			event = (Event) eventList.elementAt(3); 
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);	
			
			/* wait for end of event to complete recording and check the list */
			TestLog.debug("To complete recording waitng for seconds " + ((event_recording.getEventDuration()/1000) - (EPGTime.getUTCCurrentTime() - event_recording.getEventStartTime())));

                endGuardTime = pvrControl.getRecordGuardTime(1); /* 1 to get end guard time*/
                
                timer.schedule(recordTimerTask, 
                (((event_recording.getEventDuration()/1000) - (EPGTime.getUTCCurrentTime() - event_recording.getEventStartTime()))*1000 + (endGuardTime)));

                /* Overall wait + end guard time + 1 min */
                stall(((event_recording.getEventDuration()/1000) - (EPGTime.getUTCCurrentTime() - event_recording.getEventStartTime()))* 1000 + (endGuardTime) + (1*60*1000));
            }
            else{
                    TestLog
                    .debug(" [BookRecordingTestCase20][execute()] Size of Event List is < 4 so cannot continue test, FAIL "
                            );
                    setResult(FAIL);
                }
            
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase20][execute()] Exception Caught:InvalidParameterException ");
            setResult(FAIL);
        } catch (NoSuchElementException e) {
            TestLog
                    .debug(" [BookRecordingTestCase20][execute()] Exception Caught:NoSuchElementException ");
            setResult(FAIL);
        } catch (InvalidEventFilterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase20][execute()] Exception Caught:InvalidEventFilterException ");
            setResult(FAIL);
        } catch (BookingException e) {
            TestLog
                    .debug(" [BookRecordingTestCase20][execute()] Exception Caught: BookingException");
            setResult(FAIL);
                
        } catch (Exception e) {
            TestLog.debug(" [BookRecordingTestCase20][execute()] Exception Caught:"
                    + e.getMessage());
            setResult(FAIL);
        }
    }	

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType){			
			
		/* This notification happens when an event is booked for recording other than tuned channel */
		
		TestLog.debug(" [BookRecordingTestCase20][xtvEventNotification] Received notification type " + type);

		/* Need not consider this callback in this testcase scenario*/	    
		}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason){
			
		/* This notification happens when an watching (tuned service) event is booked for recording */	
	    TestLog.debug(" [BookRecordingTestCase20][recordNotification] Received notification type " + type);
		
	}	

    public void unInit() {
        TestLog.debug(" Inside uninit BookRecordingTestCase20... ");
        
        try {				
            recordHelper.deRegisterRecordListener(this, this);
            recordHelper.deleteAllRecords();
            if (false == doneTestWithNotifications){
                TestLog
                    .debug(" [BookRecordingTestCase20][unInit()] Notification not received");
                setResult(FAIL);
                }
                
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase20][unInit()] Exception Caught:InvalidParameterException ");
        } catch (BookingException e) {
            TestLog
                    .debug(" [BookRecordingTestCase20][unInit()] Exception Caught:BookingException ");
        }
        return;
    }

	
	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {
		
		/* (non-Javadoc)
		 * @see java.util.TimerTask#run()
		 */
		 private BookRecordingTestCase20 toCallObject = null;
		
		 public RecordTimerTask(BookRecordingTestCase20 cbObject){
			toCallObject = cbObject;
			}
		public void run() {
			{				
				toCallObject.recordTimeDone();
			}
		}
	}
}





