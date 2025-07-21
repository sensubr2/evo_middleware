/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS EPG Engine DROID
 *  Task/Module Name        :  AutoCompleteSearch
 *  File Name               :  AutoCompleteSearch0004.java
 *  Author                  :  Manjunath B
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.event.Event;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.RecordNotificationType;


/***************************************************************************************************
 * Description : Autocomplete search for ongoing record content (EVENT_STATUS_RECORDING_IN_PROGRESS_MASK)
 * 
 * [STEPS] :
 * 1) Create service and event lists  
 * 2) book current event for recording & wait for record notification
 * 3) initiate autocomplete search
 * 4) Set autocomplete search filters
 * 5) Start search & wait for results
 * 6) Get search results & compare the string
 * 7) Finally destroy the search session
 ***************************************************************************************************/
public class AutoCompleteSearchDVRFilter4 extends TestCase implements AutoCompleteSearchListener, RecordListener, XTVEventListener, TimerListener
{
    AutoCompleteSearchFilter        acsFilter                   = null;
    AutoCompleteSearchProvider      acsProvider                 = null;
    GlobalSearchManager             sManager                    = null;
    AutoCompleteSearchResultList    acsResultList               = null;
    GlobalSearchManager             gsManager                   = null;
    DVRFilter                       dvrFilter                   = null;
    AutoCompleteSearchResultItem    acsResult                   = null;
    private int                     eventStatus                 = 0;
    private String                  searchString                = null;
    XTVEvent                        xtvEvent                    = null;
    private boolean                 isTestCasepass              = false;
    private boolean                 status                      = false;
    RecordHelper                    recordHelper                = new RecordHelper();
    ServiceList                     serList                     = null;
    Service                         service                     = null;
    boolean                         bookingNotificationRecieved = false;
    boolean                         isRecordStarted             = false;
    boolean                         isRecordBooked              = false;
    Event                           event                       = null;
    private TimerManager            timerManager                = null;
    int                             i                           = 0;
	int 							chnum 						= 22; /* Service should be less than 10 mins events */

    /*
    * init() block
    */
    public boolean init(String sequenceId, TestCaseParam param)
    {
        TestLog.info("[AutoCompleteSearch0004][Init]: Started");
        
        try
        {
            /* initialise an object */
            ServiceSelector serviceSelector = new ServiceSelector();
            timerManager = TimerManager.getInstace();

            /* register for listener */
            recordHelper.registerRecordListener(this, this);
            timerManager.registerTimerListener(this);

            /* get service list from the helper class */
            serList = serviceSelector.getServiceList();
			serviceSelector.tuneToChannel(chnum);

            stall(60 * 1000);
            timerManager.setWaitTime(10 * 1000);

            status = true;
        }
        catch(Exception e)
        {
            TestLog.info("[AutoCompleteSearch0004][Init]: !!!!! InvalidParameterException:");
            status = false;
        }

        TestLog.info("[AutoCompleteSearch0004][Init]: Ended with status:" +status);

        return status;
    }


    /*
    * execute() block
    */
    public void execute()
    {
        TestLog.info("[AutoCompleteSearch0004][Execute]: Started");
        
        if (isTestCasepass)
        {
            setResult(PASS);
            TestLog.info("[AutoCompleteSearch0004][Execute]: <<<<< TestCase Pass >>>>>");
        } 
        else
        {
            setResult(FAIL);
            TestLog.info("[AutoCompleteSearch0004][Execute]: <<<<< TestCase Fail >>>>>");
        }

        try
        {
            /* stop and dispose the search session */
            acsProvider.dispose();
            TestLog.info("[AutoCompleteSearch0004][Execute]: Search Stopped and Session disposed");
        } 
        catch (GlobalSearchException e)
        {
            TestLog.info("[AutoCompleteSearch0004][Execute]: !!!!! GlobalSearchException:" +e.getMessageId());
        }

        stall(AutoCompleteSearchSuite.AC_STALL_TIME);
        TestLog.info("[AutoCompleteSearch0004][Execute]: ended");
    }

    /*
    * unInit() block
    */
    public void unInit()
    {
        TestLog.info("[AutoCompleteSearch0004][Uninit]: Start");

        try
        {
            acsFilter       = null;
            acsProvider     = null;
            gsManager       = null;
            eventStatus     = -1;
            searchString    = null;
            recordHelper.deleteRecord(xtvEvent);
            timerManager.deRegisterTimerListener(this);
            recordHelper.deRegisterRecordListener(this, this);
        }
        catch(Exception e)
        {
            TestLog.info("[AutoCompleteSearch0004][Uninit]: !!!!! InvalidParameterException:"+e.getMessage());
        }
    }

    public void waitTimeComplete()
    {
    	int indx = 0;
			
        if(!isRecordBooked)
        {
            if(i < serList.size())
            {
            	try
				{
					indx = serList.findService(chnum);
            	}
				catch(ServiceNotFoundException e)
            	{
					TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] !!!!! ServiceNotFoundException: Go for next service");
            	}

                service = (Service) serList.elementAt(indx);

                TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] GOT Service:" +indx);

                try
                {
                    /* set event filters */
                    DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
                    eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                    eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
                    TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] Event filters are set");

                    /* get event list */
                    EventList eventList = (EventList) service.getServiceEventList(eventFilter);
                    TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] GOT event list:" +eventList.size());
                    
                    if(eventList != null && eventList.size() >= EventListHelper.FUTURE_EVENT_LIST_SIZE)
                    {
                        /* get each event */
						event = (Event) eventList.elementAt(1);
                        //event = (Event) recordHelper.getCurrentEvent(eventList);
                        TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] GOT current event:" +event.getEventName());

                        /* schedule for record the event */
                        recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
                        TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] scheduled record");
                        
                        xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);
                        stall(15 * 1000);
                        timerManager.setWaitTime(10 * 1000);
                    }
                }
                catch(Exception e)
                {
                    TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] !!!! Exception:" +e.getMessage());
                }

				/* if any step fails then it goes for next service */
                //indx++;
            }
            else
            {
                TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] !!!! record is not happening for any of services");
            }
        }
        else
        if(!isRecordStarted)
        {
        	if(status)
        	{
	            /* 
	            *  wait to get record notification 
	            */
	            stall(10 * 60 * 1000);

				status = false;
        	}
			
            timerManager.setWaitTime(20 * 1000);
        }

        if(isRecordStarted)
        {
            try
            {
                searchString = xtvEvent.getName();
                TestLog.debug("[AutoCompleteSearch00094][waitTimeComplete] searchString:" +searchString);
                if(null != searchString) status = true;

                /* initaite class objects */
                gsManager = GlobalSearchManager.getInstance();
                acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
                DVRFilter dvrFilters[] = new DVRFilter[1];
                dvrFilters[0] = DVRFilter.getDVRFilter();

                /* Set DVR filter params */
                dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK);
                dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
                dvrFilters[0].setClassificationType(ContentFilterConstants.CONTENT_FILTER_UNDEF);

                /* Set Auto complete search filters */
                acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
                acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
                acsFilter.setSearchField(SearchFields.TITLE);
                acsFilter.setSearchLanguage(ISO639Lang.English);
                acsFilter.setSource(SourceType.RECORDED);
                acsFilter.setDVRFilters(dvrFilters);
                
                TestLog.info( "[AutoCompleteSearch0004][waitTimeComplete]: INPUT_VALUES: searchField:"    +SearchFields.TITLE );
                TestLog.info( "[AutoCompleteSearch0004][waitTimeComplete]: INPUT_VALUES: searchLanguage:" +ISO639Lang.English );
                TestLog.info( "[AutoCompleteSearch0004][waitTimeComplete]: INPUT_VALUES: source:"         +SourceType.RECORDED );
                TestLog.info( "[AutoCompleteSearch0004][waitTimeComplete]: INPUT_VALUES: searchString:"   +searchString );
                TestLog.info( "[AutoCompleteSearch0004][waitTimeComplete]: INPUT_VALUES: EventStatus:"    +eventStatus );
                TestLog.info( "[AutoCompleteSearch0004][waitTimeComplete]: INPUT_VALUES: BookingType:"    +ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT );
            }
            catch (Exception e)
            {
                TestLog.info("[AutoCompleteSearch0004][waitTimeComplete]: !!!!!! Exception:" +e.getMessage());
                status = false;
            }

            /* If all initiaization is proper then start Autocomplete search
            */
            if (status)
            {
                try 
                {
                    /* start Autocomplete search */
                    acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter, this);
                    TestLog.debug("[AutoCompleteSearch0004][waitTimeComplete] <<<< auto complete seach is started >>>>");
                    acsProvider.startSearch(searchString);
                    stall(AutoCompleteSearchSuite.AC_STALL_TIME);
                }
                catch (GlobalSearchException e)
                {
                    TestLog.info("[AutoCompleteSearch0004][waitTimeComplete]: !!!!! GlobalSearchException:" +e.getMessageId());
                    status = false;
                }
            }
        }
    }
	
    /*
    *  Search start notification
    */
    public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0004][onSearchStart]: SEARCH COMPLETED:" +status);

        try
        {
            /* Get search result list */
            acsResultList = autoCompleteProvider.getSearchResultList();
            String resultSearchString = null;
            TestLog.info("[AutoCompleteSearch0004][onSearchStart]: acsResultList:" + acsResultList.size());

            if(acsResultList.size() <= 0)
            {
                TestLog.info("[AutoCompleteSearch0004][onSearchStart]: !!!!! No results present");
            }
            else
            {
                for (int i = 0; i < acsResultList.size(); i++)
                {
                    /* get each result */
                    acsResult = (AutoCompleteSearchResultItem) acsResultList.elementAt(i);

                    /* get result string */
                    resultSearchString = acsResult.getAutoCompletedString();

                    /* compare the string */
                    if(resultSearchString.equals(searchString))
                    {
                        TestLog.info("RESULT["+i+"] String:" +resultSearchString+ " Exp:" +searchString);
                        isTestCasepass = true;
                    }
                    else
                    {
                        TestLog.info("!!!!! RESULT doesn't matches Act:" +resultSearchString+ " Exp:" +searchString);
                    }
                }
            }
        } 
        catch (GlobalSearchException e)
        {
            TestLog.info("[AutoCompleteSearch0004][onSearchStart]: !!!!! GlobalSearchException:" +e.getMessageId());
        }
    }

    /*
    *  Search ERROR notification
    */
    public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        TestLog.info("[AutoCompleteSearch0004][onSearchError]: !!!!! TestCase FAIL");
        stall(0);
    }

    /*
    *  Search Destroy notification
    */
    public void onSearchDestroy(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0004][onSearchDestroy]: Search Destroyed");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }

    /*
    *  Search STOP notification
    */
    public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0004][onSearchStop]: Search Stopped");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }
    
    /*
    *  XTV notification
    */
    public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType)
    {        
        TestLog.debug("[AutoCompleteSearch0004][xtvEventNotification] xtvEventNotification received, type:" +type);

        /* check for event is booked or not */
        if (type == XTVEventNotificationType.BOOKED)
        {
            isRecordBooked = true;
        }
    }
    
    /*
    *  Record notification
    */
    public void recordNotification(EventLocator eventLocator, int type, int reason)
    {
        TestLog.debug("[AutoCompleteSearch0004][recordNotification] Received Record notification type " + type);

        /* Check for Record is started or not */
        if (type == RecordNotificationType.RECORD_STARTED)
        {
            TestLog.debug("[AutoCompleteSearch0004][recordNotification] <<<< Record has been started >>>>");
            isRecordStarted = true; 
        }

		if(type == RecordNotificationType.RECORD_FAILED)
		{
			stall(0);
		}
    }
}
