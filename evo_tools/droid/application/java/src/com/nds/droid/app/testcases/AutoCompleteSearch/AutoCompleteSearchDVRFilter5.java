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
 *  File Name               :  AutoCompleteSearch0005.java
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
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.event.Event;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.xtvsi.BookingException;

/***************************************************************************************************
 * Description : Autocomplete search for ongoing record content (EVENT_STATUS_PARTIAL_RECORDING_MASK)
 * 
 * [STEPS] :
 * 1) Create service and event lists  
 * 2) book current event for recording & make sure current record is partial
 * 3) wait for record notification & initiate autocomplete search
 * 4) Set autocomplete search filters
 * 5) Start search & wait for results
 * 6) Get search results & compare the string
 * 7) Finally destroy the search session
 ***************************************************************************************************/
public class AutoCompleteSearchDVRFilter5 extends TestCase implements AutoCompleteSearchListener, RecordListener, XTVEventListener, TimerListener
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
    Event                           event                       = null;
    private TimerManager            timerManager                = null;
    int                             i                           = 0;
    int                             trail_cnt                   = 2;

    /*
    * init() block
    */
    public boolean init(String sequenceId, TestCaseParam param)
    {
        TestLog.info("[AutoCompleteSearch0005][Init]: Started");
        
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

            stall(60 * 1000);
            timerManager.setWaitTime(5 * 1000);

            status = true;
        }
        catch (Exception e)
        {
            TestLog.info("[AutoCompleteSearch0005][Init]: !!!!!! Exception:" +e.getMessage());
            status = false;
        }

        TestLog.info("[AutoCompleteSearch0005][Init]: Ended with status:" +status);

        return status;
    }


    /*
    * execute() block
    */
    public void execute()
    {
        TestLog.info("[AutoCompleteSearch0005][Execute]: Started");
        
        if (isTestCasepass)
        {
            setResult(PASS);
            TestLog.info("[AutoCompleteSearch0005][Execute]: <<<<< TestCase Pass >>>>>");
        } 
        else
        {
            setResult(FAIL);
            TestLog.info("[AutoCompleteSearch0005][Execute]: <<<<< TestCase Fail >>>>>");
        }

        try
        {
            /* stop and dispose the search session */
            acsProvider.dispose();
			recordHelper.deleteRecord(xtvEvent);
            TestLog.info("[AutoCompleteSearch0005][Execute]: Search Stopped and Session disposed");
        } 
        catch (GlobalSearchException e)
        {
            TestLog.info("[AutoCompleteSearch0005][Execute]: !!!!! GlobalSearchException:" +e.getMessageId());
        }
		catch (InvalidParameterException e)
		{
            TestLog.info("[AutoCompleteSearch0005][Execute]: !!!!! InvalidParameterException:" +e.getMessageId());
        }
		catch (BookingException e)
		{
            TestLog.info("[AutoCompleteSearch0005][Execute]: !!!!! BookingException:" +e.getMessageId());
        }

        stall(10 * 1000);
        TestLog.info("[AutoCompleteSearch0005][Execute]: ended");
    }

    /*
    * unInit() block
    */
    public void unInit()
    {
        TestLog.info("[AutoCompleteSearch0005][Uninit]: Start");

        try
        {
            acsFilter       = null;
            acsProvider     = null;
            gsManager       = null;
            eventStatus     = -1;
            searchString    = null;
            timerManager.deRegisterTimerListener(this);
            recordHelper.deRegisterRecordListener(this, this);
        }
        catch(Exception e)
        {
            TestLog.info("[AutoCompleteSearch0005][Uninit]: !!!!! InvalidParameterException:"+e.getMessage());
        }
    }

    public void waitTimeComplete()
    {
        if(!isRecordStarted)
        {
            if(i < serList.size())
            {
                /* get service info */
                service = (Service) serList.elementAt(i);
                TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] GOT service:" +i);

                /* if any of below step fails then it goes for next service */
                i++;

                try
                {
                    /* set event filters */
                    DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
                    eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                    eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE); 
                    TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] Event filters are set");

                    /* Get event list */
                    DVBEventList eventList = (DVBEventList) service.getServiceEventList(eventFilter);
                    TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] GOT Event list:" +eventList.size());
                    
                    if(eventList != null && eventList.size() >= EventListHelper.FUTURE_EVENT_LIST_SIZE)
                    {
                        /* get the current event from the list */
                        event = (Event) recordHelper.getCurrentEvent(eventList);
                        TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] GOT current event:" +event.getEventName());

                        /* check for the current event time */
                        if(event.getEventStartTime() < EPGTime.getUTCCurrentTime())
                        {
                            /* schedule for record */
                            recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
                            TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] Record has been scheduled");
                            
                            xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);
                            stall(15 * 1000);
                        }
                    }
                    
                    timerManager.setWaitTime(10 * 1000);
                }
                catch(Exception e)
                {
                    TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] !!!! Exception:" +e.getMessage());
                }
            }
            else
            if(trail_cnt != 0) /* If current event is not a partial then wait for some time and check status again */
            {
                TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] !!!! PARTIAL_RECORDING event isn't present on any service, so will try again after 1 min...");
                i = 0; trail_cnt--;
                stall(65 * 1000);
                timerManager.setWaitTime(60 * 1000);
            }
        }

        if(isRecordStarted)
        {
            searchString = xtvEvent.getName();
            
            TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] searchString:"+searchString);
            
            if(null != searchString) status = true;

            try
            {
                /* initaite class objects */
                gsManager = GlobalSearchManager.getInstance();
                acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
                DVRFilter dvrFilters[] = new DVRFilter[1];
                dvrFilters[0] = DVRFilter.getDVRFilter();

                /* Set DVR filter params */
                dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDING_MASK);
                dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
                dvrFilters[0].setClassificationType(ContentFilterConstants.CONTENT_FILTER_UNDEF);

                /* Set Auto complete search filters */
                acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
                acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
                acsFilter.setSearchField(SearchFields.TITLE);
                acsFilter.setSearchLanguage(ISO639Lang.English);
                acsFilter.setSource(SourceType.RECORDED);
                acsFilter.setDVRFilters(dvrFilters);
                
                TestLog.info( "[AutoCompleteSearch0005][waitTimeComplete]: INPUT_VALUES: searchField:"    +SearchFields.TITLE );
                TestLog.info( "[AutoCompleteSearch0005][waitTimeComplete]: INPUT_VALUES: searchLanguage:" +ISO639Lang.English );
                TestLog.info( "[AutoCompleteSearch0005][waitTimeComplete]: INPUT_VALUES: source:"         +SourceType.RECORDED );
                TestLog.info( "[AutoCompleteSearch0005][waitTimeComplete]: INPUT_VALUES: searchString:"   +searchString );
                TestLog.info( "[AutoCompleteSearch0005][waitTimeComplete]: INPUT_VALUES: EventStatus:"    +eventStatus );
                TestLog.info( "[AutoCompleteSearch0005][waitTimeComplete]: INPUT_VALUES: BookingType:"    +ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT );
            }
            catch(Exception e)
            {
                TestLog.debug("[AutoCompleteSearch0005][getServiceListAndScheduleRecord] !!!! exception" +e.getMessage());
                status = false;
            }

            /* If all initiaization is proper then start Autocomplete search
            */
            if (status)
            {
                try 
                {
                    acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter, this);
                    TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] <<<< auto complete seach is started >>>>");
                    acsProvider.startSearch(searchString);
                    
                    stall(AutoCompleteSearchSuite.AC_STALL_TIME);
                }
                catch (GlobalSearchException e)
                {
                    TestLog.info("[AutoCompleteSearch0005][waitTimeComplete]: !!!!! GlobalSearchException:" +e.getMessageId());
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
        TestLog.info("[AutoCompleteSearch0005][onSearchStart]: SEARCH COMPLETED:" +status);

        try
        {
            /* Get result list */
            acsResultList = autoCompleteProvider.getSearchResultList();
            String resultSearchString = null;
            TestLog.info("[AutoCompleteSearch0005][onSearchStart]: acsResultList:" + acsResultList.size());

            if(acsResultList.size() <= 0)
            {
                TestLog.info("[AutoCompleteSearch0005][onSearchStart]: !!!!! No results present");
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
            TestLog.info("[AutoCompleteSearch0005][onSearchStart]: !!!!! GlobalSearchException:" +e.getMessageId());
        }
        stall(0);
    }
    
    /*
    *  Search ERROR notification
    */
    public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        TestLog.info("[AutoCompleteSearch0005][onSearchError]: !!!!! TestCase FAIL");
        stall(0);
    }

    /*
    *  Search Destroy notification
    */
    public void onSearchDestroy(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0005][onSearchDestroy]: Search Destroyed");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }

    /*
    *  Search STOP notification
    */
    public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0005][onSearchStop]: Search Stopped");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }
    
    /*
    *  XTV notification
    */
    public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType)
    {        
        TestLog.debug("[AutoCompleteSearch0005][xtvEventNotification] xtvEventNotification received, type:" +type);
    }
    
    /*
    *  Record notification
    */
    public void recordNotification(EventLocator eventLocator, int type, int reason)
    {
        TestLog.debug("[AutoCompleteSearch0005][recordNotification] Received notification type " + type);

        /* check record is started or not */
        if (type == RecordNotificationType.RECORD_STARTED)
        {
            TestLog.debug("[AutoCompleteSearch0005][recordNotification] Record has been started");

            try
            {
                /* check for recording event is partial */
                if(RecordStatus.PARTIAL_RECORDING == xtvEvent.getEventRecordStatus())
                {
                    TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] $$$$ SUCCESS, This is PARTIAL_RECORDING event");
                    isRecordStarted = true;
                }
                else
                {
                    TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] !! This isn't PARTIAL_RECORDING event, so deleting...");
                    recordHelper.deleteRecord(xtvEvent);
                }
            }
            catch(Exception e)
            {
                TestLog.debug("[AutoCompleteSearch0005][waitTimeComplete] !!!! exception" +e.getMessage());
            }
        }
    }
}
