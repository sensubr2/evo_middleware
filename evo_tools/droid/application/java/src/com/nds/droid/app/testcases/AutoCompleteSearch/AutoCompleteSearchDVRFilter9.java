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
 *  File Name               :  AutoCompleteSearch0009.java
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
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;

/***************************************************************************************************
 * Description : Autocomplete search on booked for recording on series events (CONTENT_BOOKING_TYPE_FILTER_SERIES)
 * 
 * [STEPS] :
 * 1) Get service & event lists & check for series events
 * 2) if any series event is booked for recording initiate autocomplete search
 * 3) Set autocomplete search filters
 * 4) Start search & wait for results
 * 5) Get search results & compare the string
 * 6) Finally destroy the search session
 ***************************************************************************************************/
public class AutoCompleteSearchDVRFilter9 extends TestCase implements AutoCompleteSearchListener, RecordListener, XTVEventListener, TimerListener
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
    boolean                         isEventBooked               = false;
    Event                           event                       = null; 
    private TimerManager            timerManager                = null;
    int                             i                           = 0;

    /*
    * init() block
    */
    public boolean init(String sequenceId, TestCaseParam param)
    {
        TestLog.info("[AutoCompleteSearch0009][Init]: Started");
        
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

            stall(2 * 60 * 1000);
            timerManager.setWaitTime(5 * 1000);

            status = true;
        } 
        catch (Exception e)
        {
            TestLog.info("[AutoCompleteSearch0009][Init]: !!!!!! Exception:" +e.getMessage());
            status = false;
        }

        TestLog.info("[AutoCompleteSearch0009][Init]: Ended with status:" +status);

        return status;
    }


    /*
    * execute() block
    */
    public void execute()
    {
        TestLog.info("[AutoCompleteSearch0009][Execute]: Started");
        
        if (isTestCasepass)
        {
            setResult(PASS);
            TestLog.info("[AutoCompleteSearch0009][Execute]: <<<<< TestCase Pass >>>>>");
        } 
        else
        {
            setResult(FAIL);
            TestLog.info("[AutoCompleteSearch0009][Execute]: <<<<< TestCase Fail >>>>>");
        }

        try
        {
            /* stop and dispose the search session */
            acsProvider.dispose();
            TestLog.info("[AutoCompleteSearch0009][Execute]: Search Stopped and Session disposed");
        } 
        catch (GlobalSearchException e)
        {
            TestLog.info("[AutoCompleteSearch0009][Execute]: !!!!! GlobalSearchException:" +e.getMessageId());
        }

        stall(AutoCompleteSearchSuite.AC_STALL_TIME);
        TestLog.info("[AutoCompleteSearch0009][Execute]: ended");
    }

    /*
    * unInit() block
    */
    public void unInit()
    {
        TestLog.info("[AutoCompleteSearch0009][Uninit]: Start");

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
            TestLog.info("[AutoCompleteSearch0009][Uninit]: !!!!! InvalidParameterException:"+e.getMessage());
        }
    }

    public void waitTimeComplete()
    {
        int     lp_cnt    = 0;
        boolean lp_status = false;
        
        if(!isEventBooked)
        {
            if(i < serList.size())
            {
                service = (Service)serList.elementAt(i);
                TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] GOT service:" +i);

                /* if any of below step fails then it goes for next service */
                i++;

                try
                {
                    /* set event filters */
                    DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
                    eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                    eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
                    TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] event filters are set");

                    /* get the event list */
                    DVBEventList eventList = (DVBEventList) service.getServiceEventList(eventFilter);
                    TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] GOT event list:" +eventList.size());

                    for(lp_cnt = EventListHelper.FUTURE_EVENT_POSITION; lp_cnt < eventList.size(); lp_cnt++)
                    {
                        /* get each event info from the list */
                        event = (Event) eventList.elementAt(lp_cnt);

                        /* check event is series or not */
                        if(true == event.isSeriesEvent())
                        {
                            TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] GOT series event:" +event.getEventName());
                            lp_status = true;
                            break;
                        }
                    }

                    if(lp_status)
                    {
                        /* Record series events */
                        recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
                        TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] series record is booked:");

                        /* copy the respective event information */
                        xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);
                        stall(15 * 1000);
                        timerManager.setWaitTime(10 * 1000);
                    }
                    else
                    {
                        timerManager.setWaitTime(2 * 1000);
                    }
                }
                catch(Exception e)
                {
                    TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] !!!! Exception:" +e.getMessage());
                }
            }
        }

        if(isEventBooked)
        {
            try
            {
                searchString = xtvEvent.getName();
                TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] searchString:" +searchString);
                if(null != searchString) status = true;

                /* initaite class objects */
                gsManager = GlobalSearchManager.getInstance();
                acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
                DVRFilter dvrFilters[] = new DVRFilter[1];
                dvrFilters[0] = DVRFilter.getDVRFilter();

                /* Set DVR filter params */
                dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
                dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
                dvrFilters[0].setClassificationType(ContentFilterConstants.CONTENT_FILTER_UNDEF);

                /* Set Auto complete search filters */
                acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
                acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
                acsFilter.setSearchField(SearchFields.TITLE);
                acsFilter.setSearchLanguage(ISO639Lang.English);
                acsFilter.setSource(SourceType.RECORDED);
                acsFilter.setDVRFilters(dvrFilters);
                
                TestLog.info( "[AutoCompleteSearch0009][waitTimeComplete]: INPUT_VALUES: searchField:"    +SearchFields.TITLE );
                TestLog.info( "[AutoCompleteSearch0009][waitTimeComplete]: INPUT_VALUES: searchLanguage:" +ISO639Lang.English );
                TestLog.info( "[AutoCompleteSearch0009][waitTimeComplete]: INPUT_VALUES: source:"         +SourceType.RECORDED );
                TestLog.info( "[AutoCompleteSearch0009][waitTimeComplete]: INPUT_VALUES: searchString:"   +searchString );
                TestLog.info( "[AutoCompleteSearch0009][waitTimeComplete]: INPUT_VALUES: EventStatus:"    +eventStatus );
                TestLog.info( "[AutoCompleteSearch0009][waitTimeComplete]: INPUT_VALUES: BookingType:"    +ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT );
            }
            catch (Exception e)
            {
                TestLog.info("[AutoCompleteSearch0009][waitTimeComplete]: !!!!!! Exception:" +e.getMessage());
                status = false;
            }

            /* If all initiaization is proper then start Autocomplete search
            */
            if (status)
            {
                try 
                {
                    acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter, this);
                    TestLog.debug("[AutoCompleteSearch0009][waitTimeComplete] <<<< auto complete seach is started >>>>");
                    acsProvider.startSearch(searchString);
                    stall(AutoCompleteSearchSuite.AC_STALL_TIME);
                }
                catch (GlobalSearchException e)
                {
                    TestLog.info("[AutoCompleteSearch0009][waitTimeComplete]: !!!!! GlobalSearchException:" +e.getMessageId());
                    status = false;
                }
            }
        }
    }
    
    /*
    *  Search START notification
    */
    public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0009][onSearchStart]: SEARCH COMPLETED:" +status);

        try
        {
            /* get result list */
            acsResultList = autoCompleteProvider.getSearchResultList();
            String resultSearchString = null;
            TestLog.info("[AutoCompleteSearch0009][onSearchStart]: acsResultList:" + acsResultList.size());

            if(acsResultList.size() <= 0)
            {
                TestLog.info("[AutoCompleteSearch0009][onSearchStart]: !!!!! No results present");
            }
            else
            {
                for (int i = 0; i < acsResultList.size(); i++)
                {
                    /* get each result information */
                    acsResult = (AutoCompleteSearchResultItem) acsResultList.elementAt(i);

                    /* Copy the result event string */
                    resultSearchString = acsResult.getAutoCompletedString();

                    /* compare the result */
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
            TestLog.info("[AutoCompleteSearch0009][onSearchStart]: !!!!! GlobalSearchException:" +e.getMessageId());
        }
        stall(0);
    }

    /*
    *  Search ERROR notification
    */
    public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        TestLog.info("[AutoCompleteSearch0009][onSearchError]: !!!!! TestCase FAIL");
        stall(0);
    }

    /*
    *  Search Destroy notification
    */
    public void onSearchDestroy(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0009][onSearchDestroy]: Search Destroyed");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }

    /*
    *  Search STOP notification
    */
    public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0009][onSearchStop]: Search Stopped");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }
    
    /*
    *  XTV notification
    */
    public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType)
    {        
        TestLog.debug("[AutoCompleteSearch0009][xtvEventNotification] Received notification type :" +type);

        /* check event is booked or not */
        if (type == XTVEventNotificationType.BOOKED)
        {
            TestLog.debug("[AutoCompleteSearch0009][xtvEventNotification] $$$$$ SUCCESS, series events are booked");
            isEventBooked = true;
        }
    }
    
    /*
    *  Record notification
    */
    public void recordNotification(EventLocator eventLocator, int type, int reason)
    {
        TestLog.debug("[AutoCompleteSearch0009][recordNotification] recordNotification RECIEVED, Type:"+type+" Reason:"+reason);
    }
}
