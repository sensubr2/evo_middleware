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
 *  File Name           :  BookRecordingTestCase6.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.Vector;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;


/*TestCase Description - Book a current event of tuned service for booking type RECORD and stop the recording
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class BookRecordingTestCase6 extends TestCase implements RecordListener,
		XTVEventListener, MonitorSITableStatusListener {

    TestCaseParam tcp = null;
    ServiceList serList = null;
    private Service service = null;	
    int indexOfService = 0;
    boolean notificationRecieved = false;
    boolean recordingStarted = false;
    XTVEvent xtvEvent = null;
    RecordHelper recordHelper = null;
	private boolean gotEITPF;
	boolean isRecordStopped = false;
	Event event = null;
	
    public boolean init(String id, TestCaseParam param) {

        this.tcp = param;
        TestLog.debug(" Inside init BookRecordingTestCase6... ");
        
        try {
            recordHelper = new RecordHelper();
            recordHelper.registerRecordListener(this, this);
            recordHelper.deleteAllRecords();
            ServiceSelector serviceSelector = new ServiceSelector();
            serList = serviceSelector.getServiceList();
            
            /* read the pseudo number or logical channel number of service from suite file */
            indexOfService = serList.findService(BookRecording_DVRLiteSuite.pseudoNumberService1);
            service = (Service) serList.elementAt(indexOfService);
			SIManager.getInstance().monitorSITableStatus(
					SIManager.EIT_PF_TABLE_ID_MASK, this);
            serviceSelector.tuneToChannel(BookRecording_DVRLiteSuite.pseudoNumberService1);
            TestLog.debug(" [BookRecordingTestCase6][init()] Service name = "
                    + service.getServiceName());
			stall(EventListHelper.WAIT_FOR_CHANGE);
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:InvalidLocatorException"
            		+e.getMessage());
        } catch (StreamException e) {
        	TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:StreamException"
            		+e.getMessage());
        } catch (IllegalArgumentException e){
        	TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:IllegalArgumentException"
            		+e.getMessage());
        } catch (ServiceNotFoundException e) {
            TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:ServiceNotFoundException"
                    		+e.getMessage());
        } catch (InvalidServiceException e) {
            TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:InvalidServiceException"
                    		+e.getMessage());
        }catch (InvalidParameterException e) {
            TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:InvalidParameterException"
                    		+e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:BookingException"
                    		+e.getMessage());
		} catch (Exception e) {
            TestLog.debug(" [BookRecordingTestCase6][execute()] Exception Caught:"
                    + e.getMessage());
        }
        return true;
    }

    public void execute() {		
        TestLog.debug(" [BookRecordingTestCase6][execute()] called ");
        
                        TestLog.debug(" [BookRecordingTestCase6][execute()] Stopping the recording");    
                        if(recordingStarted == true) {
                            try { 
                             XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),CancelOption.USER_RECORD_SUSPEND);
                             } catch (InvalidParameterException e) {
                            TestLog.debug(" [BookRecordingTestCase6][execute()] Exception Caught:InvalidParameterException"
                            		+e.getMessage());
                        } catch (BookingException e) {
                           TestLog.debug(" [BookRecordingTestCase6][execute()] Exception Caught: BookingException"
                        		   +e.getMessage());
                
                        } 
                        }
                        else {
                            /* MISRA */
                            }
                        stall(EventListHelper.WAIT_FOR_NOTIFICATION_60_SECONDS);	/* wait for notificaiton */		
        
    }

    public void xtvEventNotification(EventLocator eventLocator, int type,
            int eventPropertyType){			
            
        /* This notification happens when an event is booked for recording other than tuned channel */
        
		TestLog
				.debug(" [BookRecordingTestCase6][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);

        /* Need not consider this callback in this testcase scenario*/	    
        }
    
    public void recordNotification(EventLocator eventLocator, int type,
            int reason){
            
        /* This notification happens when an watching (tuned service) event is booked for recording */	
		TestLog
				.debug(" [BookRecordingTestCase6][recordNotification] Received notification type "
						+ type + " and reason " + reason);	
        
          if(!notificationRecieved){
              switch(type){
                    case RecordNotificationType.RECORD_STARTED:                                   
                    TestLog.debug(" [BookRecordingTestCase6][recordNotification] Record Started ");     
                            recordingStarted = true;
                                break;
                    case RecordNotificationType.RECORD_STOPED:
                    	/* check if same recording event is getting stopped or not */ 
            	    	TestLog.debug("xtvEvent.getEventName() = " +xtvEvent.getEventName());
            	    	TestLog.debug("event.getEventName() = " + event.getEventName());
            	    	if(xtvEvent.getEventName()== event.getEventName()){
                                isRecordStopped = true;
            	    	}
                       TestLog.debug(" [BookRecordingTestCase6][recordNotification] Recording Stopped ");				
                    break;
                    default:
                        TestLog.debug(" [BookRecordingTestCase6][recordNotification] Notification not expected =  "+type);                    
                        break;		    	
        }
              
            }
          else {
            TestLog.debug(" [BookRecordingTestCase6][recordNotification] stop notification already received so ignore");  
            }
                
    }

    public void unInit() {
        TestLog.debug(" Inside uninit BookRecordingTestCase6... ");
        
        try {
            if (isRecordStopped == true){
                TestLog.debug(" [BookRecordingTestCase6][unInit] Stop notification Recieved. Testcase PASS ");
                setResult(PASS);
                }
            else{
            	 TestLog.debug(" [BookRecordingTestCase6][unInit] Stop notification not Recieved. Testcase FAIL ");
                 setResult(FAIL);
            }
                
            recordHelper.deRegisterRecordListener(this, this);
				
        } catch (InvalidParameterException e) {
            TestLog.debug(" [BookRecordingTestCase6][unInit()] Exception Caught:InvalidParameterException"
                    		+e.getMessage());
        } 
        /* SR: objects are initialised back to null */
        tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
		event = null;
        return;
    }

	public void siTableAquired(int tableId, Vector obj) {
	
		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			gotEITPF = true;
			TestLog.debug("GOT EIT_PF");
		}

		if (gotEITPF) {
			SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID,
					this);
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			try {
				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
				eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);

				DVBEventList eventList = (DVBEventList) service
						.getServiceEventList(eventFilter);
				TestLog
						.debug(" [BookRecordingTestCase6][execute()] Size of Event List is = "
								+ eventList.size());
				event = (Event) recordHelper.getCurrentEvent(eventList);
				TestLog
						.debug(" [BookRecordingTestCase6][execute()] Event name = "
								+ event.getEventName());
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				if (null != xtvEvent) {
					TestLog
							.debug(" [BookRecordingTestCase6][execute()] XTV Event for booked program");
				}
				/* Max wait time for notification 30 seconds */
				stall(EventListHelper.WAIT_FOR_NOTIFICATION);

			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());

			} catch (InvalidServiceException e) {
				TestLog.info("Err: InvalidServiceException" + e.getMessage()
						+ e.getMessageId());

			} catch (InvalidEventFilterException e) {
				TestLog.info("Err: InvalidEventFilterException"
						+ e.getMessage() + e.getMessageId());

			} catch (BookingException e) {
				TestLog.info("Err: BookingException" + e.getMessage()
						+ e.getMessageId());

			} catch (ConflictException e) {
				TestLog.info("Err: ConflictException" + e.getMessage()
						+ e.getMessageId());

			} catch (InvalidLocatorException e) {
				TestLog.info("Err: InvalidLocatorException" + e.getMessage()
						+ e.getMessageId());
			}
		} else {
			TestLog.debug("Failed to get EITPF");
		}
	}
}