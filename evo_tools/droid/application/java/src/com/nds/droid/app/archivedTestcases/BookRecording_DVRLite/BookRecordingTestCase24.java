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
 *  File Name           :  BookRecordingTestCase24.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVSortType;


/*TestCase Description - Book event for series record */

public class BookRecordingTestCase24 extends TestCase implements RecordListener, XTVEventListener{

    TestCaseParam tcp = null;
    ServiceList serList = null;
    private Service service = null;	
    int indexOfService = 0;
    XTVEvent xtvEvent = null;
    RecordHelper recordHelper = null;
    Event event = null;
    EventLocator evtLoc = null;
    boolean seriesEventBooked = false;
    
    public boolean init(String id, TestCaseParam param) {

        this.tcp = param;
        TestLog.debug(" Inside init BookRecordingTestCase24... ");
        
        try {
            recordHelper = new RecordHelper();
            recordHelper.registerRecordListener(this, this);
            recordHelper.deleteAllRecords();
            ServiceSelector serviceSelector = new ServiceSelector();
            serList = serviceSelector.getServiceList();
            indexOfService = serList.findService(BookRecording_DVRLiteSuite.pseudoNumberService3);
            service = (Service) serList.elementAt(indexOfService);			
            TestLog.debug(" [BookRecordingTestCase24][init()] Service name = "
                    + service.getServiceName());
            
        } catch (ServiceNotFoundException e) {
            TestLog.debug(" [BookRecordingTestCase24][init()] Exception Caught:ServiceNotFoundException "
                    		+e.getMessage());
        } catch (InvalidServiceException e) {
            TestLog.debug(" [BookRecordingTestCase24][init()] Exception Caught:InvalidServiceException "
                    		+e.getMessage());
        }catch (InvalidParameterException e) {
            TestLog.debug(" [BookRecordingTestCase24][init()] Exception Caught:InvalidParameterException "
                    		+e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [BookRecordingTestCase24][init()] Exception Caught:BookingException "
            				+e.getMessage());
        }
        return true;
    }

    public void execute() {		
        String eventNameOfSeries = null;        
        int eventListSize = 0;     
       
        try {
                TestLog.debug(" [BookRecordingTestCase24][execute()] called ");
                DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
                        .getDVBEventFilter();
                eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                /* SR: Event list max filter set to 5 as full event list of 24 hrs is not necessary  */
                eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
                DVBEventList eventList = (DVBEventList) service
                        .getServiceEventList(eventFilter);
                
                eventListSize = eventList.size();
                TestLog.debug(" [BookRecordingTestCase24][execute()] Size of Event List is = "
                                + eventListSize);
                if(eventListSize >=1 ) {
                    /*book current event for series*/
                	event = (Event) recordHelper.getCurrentEvent(eventList); 
                    eventNameOfSeries=event.getEventName();
                    TestLog.debug(" [BookRecordingTestCase24][execute()] Event name of series = " + eventNameOfSeries);
                
                    /* Check if series event */
                    if (event.isSeriesEvent()){				
                            TestLog.debug(" [BookRecordingTestCase24][execute()] Event is series, booking for series");
                            /* Continue with booking event for series */
                            recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
                            /* Max wait time for notification 30 seconds */
                            stall(EventListHelper.WAIT_FOR_NOTIFICATION);
                            }
                    else{
                        TestLog.debug(" [BookRecordingTestCase24][execute()] Event is not series, hence cannot continue test");
                    }
                }
                else {
                    TestLog.debug(" [BookRecordingTestCase24][execute()] Eventlist size <1, FAIL");
                    }
        } catch (InvalidParameterException e) {
            TestLog.debug(" [BookRecordingTestCase24][execute()] Exception Caught:InvalidParameterException "
            		+e.getMessage());
        } catch (NoSuchElementException e) {
            TestLog.debug(" [BookRecordingTestCase24][execute()] Exception Caught:NoSuchElementException "
            		+e.getMessage());
        } catch (InvalidEventFilterException e) {
            TestLog.debug(" [BookRecordingTestCase24][execute()] Exception Caught:InvalidEventFilterException "
            		+e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [BookRecordingTestCase24][execute()] Exception Caught: BookingException"
            		+e.getMessage());
        } catch (Exception e) {
            TestLog.debug(" [BookRecordingTestCase24][execute()] Exception Caught:"
                    + e.getMessage());
        }
    }
    
    public void xtvEventNotification(EventLocator eventLocator, int type,
                                int eventPropertyType){
        
		TestLog
				.debug(" [BookRecordingTestCase24][xtvEventNotification] Received notification type "
						+ type + "and  eventPropertyType" + eventPropertyType);        
        evtLoc = event.getEventLocator();
        int bookedStatus = BookingType.NONE;
        if (type == XTVEventNotificationType.BOOKED){
            TestLog.debug("[BookRecordingTestCase24][xtvEventNotification] Received XTVEventNotificationType.BOOKED" );	
            try{      
                bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
                }catch (InvalidParameterException e) {
                TestLog.debug(" [BookRecordingTestCase24][xtvEventNotification()] Exception Caught:InvalidParameterException "
                		+e.getMessage());
        }    
                if (bookedStatus == BookingType.SERIES_RECORD) {
                                TestLog.debug(" [BookRecordingTestCase24][xtvEventNotification()] Event is booked for series, PASS");
                                seriesEventBooked = true;
                            }
                else {
                                TestLog.debug(" [BookRecordingTestCase24][xtvEventNotification()] Event is not booked for series, booked type "
                                		+ bookedStatus);
                            }
        }
                
        else{
            TestLog.debug("[BookRecordingTestCase24][xtvEventNotification] Did not receive XTVEventNotificationType.BOOKED FAIL" );						
        } 
    }
	
    public void recordNotification(EventLocator eventLocator, int type,
                int reason){	
		TestLog
				.debug(" [BookRecordingTestCase24][recordNotification] Received notification type "
						+ type + "and reason " + reason);
    }
    public void unInit() {
        TestLog.debug(" Inside uninit BookRecordingTestCase24... ");
        
        try {	
			recordHelper.deRegisterRecordListener(this, this);
			
			if(seriesEventBooked == true){
				TestLog.debug(" [BookRecordingTestCase24][unInit] series event booked for series. Testcase PASS ");
				setResult(PASS);
	        }
			else{
				TestLog.debug(" [BookRecordingTestCase24][unInit] series event not found. Testcase FAIL ");
				setResult(FAIL);
			}
			
			/* SR: Series events for all episodes of booked/recorded/recording are deleted here along with series link */
			XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
			.getXTVEventFilter();
			
			/* Set the filter type as record to list all series recorded and booked events */
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);

			XTVEventList xEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("1 [BookRecordingTestCase24][unInit()] xEventList Size for series filter before deletion =  "
					+ xEventList.size());
			
			/* debug for xtv event to be deleted */
			XTVEvent xtvSeriesEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent((XTVEventLocator)recordHelper.currLoc);

			TestLog.info("[BookRecordingTestCase24][unInit()] xEvent to be deleted = "
					+xtvSeriesEvent.getEventName());
			
			/* Delete the series link and all episodes booked for recording */
			TestLog.debug(" [BookRecordingTestCase24][unInit] Delete recording called");
			//XTVManager.getInstance().cancelXTVEvent(xEventList.getEventLocatorAt(0),CancelOption.DELETE_ALL_EPISODES);
			XTVManager.getInstance().cancelXTVEvent((XTVEventLocator)recordHelper.currLoc,CancelOption.DELETE_ALL_EPISODES);
			
			XTVEventList xEventList2 = (XTVEventList) XTVManager.getInstance().getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("2 [BookRecordingTestCase24][unInit()] xEventList Size for series filter after deletion =  "
					+xEventList2.size());
			
        } catch (InvalidParameterException e) {
            TestLog.debug(" [BookRecordingTestCase24][unInit()] Exception Caught:InvalidParameterException "
            		+e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [BookRecordingTestCase24][unInit()] Exception Caught:BookingException "
            		+e.getMessage());
        } catch (InvalidLocatorException e) {
        	TestLog.debug(" [BookRecordingTestCase24][unInit()] Exception Caught:InvalidLocatorException "
        			+e.getMessage());
		}

        /* SR: objects are initialised back to null */
        tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;
        
    }
}



