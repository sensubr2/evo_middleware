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
 *  File Name           :  BookRecordingTestCase30.java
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
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;


/*TestCase Description - Check if the Recordlist with filter series record - making sure non-series events are not included. 
Getting non-series events from a different service*/

public class BookRecordingTestCase30 extends TestCase implements RecordListener, XTVEventListener{

    TestCaseParam tcp = null;
    ServiceList serList = null;
    private Service service = null;	
    int indexOfService = 0;
    XTVEvent xtvEvent = null;
    private WaitTimerTask30 waitTimerTask30;
    private Timer timer = null;
    Event event = null;
    EventLocator evtLoc;
    Event seriesEvent = null;
    Event seriesEventOther = null;	
    RecordHelper recordHelper = null;
    int indexOfNonSeriesService = 0;
    private Service nonSeriesService = null;
    String eventNameOfNonSeries = null;
    Event NonSeriesEvent = null;
    boolean notificationReceived = false;
    
    public boolean init(String id, TestCaseParam param) {

        this.tcp = param;
        TestLog.debug(" Inside init BookRecordingTestCase30... ");
        
        try {
            recordHelper = new RecordHelper();
            recordHelper.registerRecordListener(this, this);
            waitTimerTask30 = new WaitTimerTask30(this);	
            timer = new Timer();	
            recordHelper.deleteAllRecords();
            ServiceSelector serviceSelector = new ServiceSelector();
            serList = serviceSelector.getServiceList();
            indexOfService = serList.findService(ParameterExtractor
                    .getIntParamValue(tcp, "Service1"));
            service = (Service) serList.elementAt(indexOfService);			
            TestLog.debug(" [BookRecordingTestCase30][init()] Series Service name = "
                    + service.getServiceName());
            indexOfNonSeriesService = serList.findService(ParameterExtractor
                    .getIntParamValue(tcp, "nonseries"));
            nonSeriesService = (Service) serList.elementAt(indexOfNonSeriesService);			
            TestLog.debug(" [BookRecordingTestCase30][init()] Non-series Service name = "
                    + nonSeriesService.getServiceName());
            
        } catch (ServiceNotFoundException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][init()] Exception Caught:ServiceNotFoundException ");
        } catch (InvalidServiceException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][init()] Exception Caught:InvalidServiceException ");
        }catch (InvalidParameterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][init()] Exception Caught:InvalidParameterException ");
        } catch (BookingException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][init()] Exception Caught:BookingException ");
        }
        return true;
    }

    public void waitTimeDone() {	
        XTVEventList xtvEventList;
        int cmpResult = 0;
        String eventName = null;
        boolean foundNonSeriesEvent = false;
        int xtvEventListSize = 0;
        int event_loop = 0;
        /* Check in xtvlist -  non-series event should not be listed for filter SERIES_LINK_ALL*/
        try{
                xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.SERIES_LINK_ALL);
                xtvEventListSize = xtvEventList.size();
                TestLog.debug(" [BookRecordingTestCase30][waitTimeDone()] Size of series booked list " + xtvEventListSize);
                if(xtvEventListSize > 1) { 
                for (event_loop = 0; event_loop < xtvEventListSize; event_loop++) {							
                    xtvEvent = (XTVEvent) xtvEventList.elementAt(event_loop); 
                    eventName = xtvEvent.getEventName();
                    if((cmpResult = eventName.compareTo(eventNameOfNonSeries)) == 0)
                        {
                            foundNonSeriesEvent = true;
                            TestLog.debug(" [BookRecordingTestCase30][waitTimeDone()] Found non-series event in xtv list - fail condition");
                            break;
                        }
                        
                    }
                
            if (false == foundNonSeriesEvent) {
                TestLog.debug(" [BookRecordingTestCase30][waitTimeDone()] non-series event  not found in xtv list");
                setResult(PASS);
                }
            else {
                TestLog.debug(" [BookRecordingTestCase30][waitTimeDone()]  xtv list returning faulty list of events");
                setResult(FAIL);
                }
                    }
                else {
                    TestLog.debug(" [BookRecordingTestCase30][waitTimeDone()]  xtv list not > 1, FAIL");
                    setResult(FAIL);
                    }
            }catch (InvalidParameterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][waitTimeDone()] Exception Caught:InvalidParameterException ");
            setResult(FAIL);
            }catch (BookingException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][waitTimeDone()] Exception Caught: BookingException");
            setResult(FAIL);
                
            }
            
            }
        

    public void execute() {				
        String eventName = null;
        int NonSeriesEventListSize = 0; 
        int SeriesEventListSize = 0; 
        XTVEvent xtvEvent = null;
        
        try {

            TestLog.debug(" [BookRecordingTestCase30][execute()] called ");
            /*get the non-series event list*/
            DVBEventFilter eventFilterNonSeries = (DVBEventFilter) DVBEventFilter
                    .getDVBEventFilter();
            eventFilterNonSeries.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
            /* Get 24 hours events to book series event */
            eventFilterNonSeries.setEventFilterDuration(24 * 60 * 60);
            DVBEventList eventListNonSeries = (DVBEventList) nonSeriesService
                    .getServiceEventList(eventFilterNonSeries);
            
            NonSeriesEventListSize = eventListNonSeries.size();
            TestLog.debug(" [BookRecordingTestCase30][execute()] Size of non-series Event List is = "
                            + NonSeriesEventListSize);
            if(NonSeriesEventListSize >= 1) {
                /*book the second non-series event for record*/
                NonSeriesEvent = (Event)eventListNonSeries.elementAt(1);
                recordHelper.addXTVBooking(NonSeriesEvent, BookingType.SCHEDULER_RECORD);
                eventNameOfNonSeries=NonSeriesEvent.getEventName();
                
                /*booking current series event for series record*/
                DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
                        .getDVBEventFilter();
                eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                /* Get 24 hours events to book series event */
                eventFilter.setEventFilterDuration(24 * 60 * 60);
                DVBEventList eventList = (DVBEventList) service
                        .getServiceEventList(eventFilter);
                
                SeriesEventListSize = eventList.size();
                TestLog.debug(" [BookRecordingTestCase30][execute()] Size of series Event List is = "
                                + SeriesEventListSize);
                if(SeriesEventListSize >= 1){
                    /*book the first event for series*/
                    event = (Event) eventList.elementAt(0); 
                    eventName = event.getEventName();

                    if (event.isSeriesEvent()){					
                            TestLog.debug(" [BookRecordingTestCase30][execute()] Event is series, booking one series");
                            
                            /* Continue with booking event for series */
                            recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
                            /* Overall wait for 120 seconds for listener notification*/
                            stall(120000);
                    }
                    else {
                        TestLog.debug(" [BookRecordingTestCase30][execute()] Event is not series, hence cannot continue test");
                        setResult(FAIL);
                        }
                }
                else {
                    TestLog.debug(" [BookRecordingTestCase30][execute()] series eventlist size<1, FAIL");
                    setResult(FAIL);
                }
            
                }
            else {
                TestLog.debug(" [BookRecordingTestCase30][execute()] Non series event list size <1, FAIL");
                setResult(FAIL);
                }
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][execute()] Exception Caught:InvalidParameterException ");
            setResult(FAIL);
        } catch (NoSuchElementException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][execute()] Exception Caught:NoSuchElementException ");
            setResult(FAIL);
        } catch (InvalidEventFilterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][execute()] Exception Caught:InvalidEventFilterException ");
            setResult(FAIL);
        } catch (BookingException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][execute()] Exception Caught: BookingException");
            setResult(FAIL);
                
        } catch (Exception e) {
            TestLog.debug(" [BookRecordingTestCase30][execute()] Exception Caught:"
                    + e.getMessage());
            setResult(FAIL);
        }
    }


 public void xtvEventNotification(EventLocator eventLocator, int type,
                                int eventPropertyType){
        
        if(true == notificationReceived) {
			return;
		}
        
		TestLog
				.debug(" [BookRecordingTestCase30][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);        
        evtLoc = event.getEventLocator();
        int bookedStatus = BookingType.NONE;
        if (type == XTVEventNotificationType.BOOKED){
            TestLog.debug("[BookRecordingTestCase30][xtvEventNotification]Received XTVEventNotificationType.BOOKED" );	
            try{      
                bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
                }catch (InvalidParameterException e) {
                TestLog
                        .debug(" [BookRecordingTestCase30][xtvEventNotification] Exception Caught:InvalidParameterException ");
                setResult(FAIL);
        }    
                if (bookedStatus ==BookingType.SERIES_RECORD) {
                                TestLog.debug(" [BookRecordingTestCase30][xtvEventNotification] Event is booked for series, PASS");
                                notificationReceived = true;
                                /*wait for some time for chaining events*/
                    timer.schedule(waitTimerTask30, 50000);	

                    /* Overall wait for 10 seconds */
                    stall(60000);
                            }
                else {
                                TestLog.debug(" [BookRecordingTestCase30][xtvEventNotification] Event is not booked for series, booked type " + bookedStatus);
                                setResult(FAIL);
                            }
        }
                
        else{
            TestLog.debug("[BookRecordingTestCase30][xtvEventNotification]Did not receive XTVEventNotificationType.BOOKED FAIL" );	
            setResult(FAIL);					
        } 
		
    }
	
    public void recordNotification(EventLocator eventLocator, int type,
                int reason){			
        	
		TestLog
				.debug(" [BookRecordingTestCase30][recordNotification] Received notification type "
						+ type + " and reason" + reason);
    }
    
    public void unInit() {
        TestLog.debug(" Inside uninit BookRecordingTestCase30... ");
        
        try {			
            recordHelper.deleteAllRecords();
            recordHelper.deRegisterRecordListener(this, this);
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][unInit()] Exception Caught:InvalidParameterException ");
        } catch (BookingException e) {
            TestLog
                    .debug(" [BookRecordingTestCase30][unInit()] Exception Caught:BookingException ");
        }
        
        timer.cancel();
        waitTimerTask30.cancel();
		timer=null;
		waitTimerTask30=null;
    }

    /**
     * The Class RecordTimerTask.
     */
    private class WaitTimerTask30 extends TimerTask {
        
        /* (non-Javadoc)
         * @see java.util.TimerTask#run()
         */
         private BookRecordingTestCase30 toCallObject = null;
        
         public WaitTimerTask30(BookRecordingTestCase30 cbObject){
            toCallObject = cbObject;
            }
        public void run() {
            {				
                toCallObject.waitTimeDone();
            }
        }
    }
}



