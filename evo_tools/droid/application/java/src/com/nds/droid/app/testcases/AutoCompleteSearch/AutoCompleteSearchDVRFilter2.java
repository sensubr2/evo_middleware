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
 *  File Name               :  AutoCompleteSearch0002.java
 *  Author                  :  Manjunath B
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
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

import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;

import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.rcm.ConflictException;


/***************************************************************************************************
 * Description : Autocomplete search for below mentioned various DVR filter booking types
 *                  Seq-1) CONTENT_BOOKING_TYPE_FILTER_SERIES
 *                  Seq-2) CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR
 *                  Seq-3) CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR
 * 
 * [STEPS] :
 * 1) extract parameters from sequence xml file   
 * 2) Get required harddisk content string
 * 3) Set autocomplete search filters
 * 4) Start search & wait for results
 * 5) Get search results & check for the source
 * 6) Finally destroy the search session
 ***************************************************************************************************/
public class AutoCompleteSearchDVRFilter2 extends TestCase implements AutoCompleteSearchListener
{
    AutoCompleteSearchFilter        acsFilter       = null;
    AutoCompleteSearchProvider      acsProvider     = null;
    AutoCompleteSearchResultList    acsResultList   = null;
    GlobalSearchManager             gsManager       = null;
    DVRFilter                       dvrFilter       = null;
    AutoCompleteSearchResultItem    acsResult       = null;
    private int                     filterType      = 0;
    private int                     bookingType     = 0;
    private String                  searchString    = null;
    private boolean                 isTestCasepass  = false;
    private boolean                 status          = false;

    /*
    * init() block
    */
    public boolean init(String sequenceId, TestCaseParam param)
    {
        try 
        {
            TestLog.info("[AutoCompleteSearch0002][Init]: Started");

            /* get the sequence parameters */
            bookingType = ParameterExtractor.getIntParamValue(param, "bookingType");
            filterType  = ParameterExtractor.getIntParamValue(param, "filterType");

            /* Get a search string for required filter type */
            searchString = getReqSearchString1(filterType);

            /* initaite class objects */
            gsManager = GlobalSearchManager.getInstance();
            acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
            DVRFilter dvrFilter[] = new DVRFilter[1];
            dvrFilter[0] = DVRFilter.getDVRFilter();

            /* Set DVR filter params */
            dvrFilter[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
            dvrFilter[0].setBookingType(bookingType);
            dvrFilter[0].setClassificationType(ContentFilterConstants.CONTENT_FILTER_UNDEF);

            /* Set Auto complete search filters */
            acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
            acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
            acsFilter.setSearchField(SearchFields.TITLE);
            acsFilter.setSearchLanguage(ISO639Lang.English);
            acsFilter.setSource(SourceType.RECORDED);
            acsFilter.setDVRFilters(dvrFilter);
            
            TestLog.info( "[AutoCompleteSearch0002][Init]: INPUT_VALUES: searchField:"    +SearchFields.TITLE );
            TestLog.info( "[AutoCompleteSearch0002][Init]: INPUT_VALUES: searchLanguage:" +ISO639Lang.English );
            TestLog.info( "[AutoCompleteSearch0002][Init]: INPUT_VALUES: source:"         +SourceType.RECORDED );
            TestLog.info( "[AutoCompleteSearch0002][Init]: INPUT_VALUES: searchString:"   +searchString );
            TestLog.info( "[AutoCompleteSearch0002][Init]: INPUT_VALUES: EventStatus:"    +ContentFilterConstants.EVENT_STATUS_RECORDED_MASK );
            TestLog.info( "[AutoCompleteSearch0002][Init]: INPUT_VALUES: BookingType:"    +bookingType);

            if(null != searchString) status = true;
        } 
        catch (Exception e)
        {
            TestLog.info("[AutoCompleteSearch0002][Init]: !!!!!! Exception:" +e.getMessage());
            status = false;
        }

        /* If all initiaization is proper then start Autocomplete search
        */
        if (status)
        {
            try 
            {
                acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter, this);
                acsProvider.startSearch(searchString);
                stall(AutoCompleteSearchSuite.AC_STALL_TIME);
            }
            catch (GlobalSearchException e)
            {
                TestLog.info("[AutoCompleteSearch0002][Init]: !!!!! GlobalSearchException:" +e.getMessageId());
                status = false;
            }
        }
        
        TestLog.info("[AutoCompleteSearch0002][Init]: Ended with status:" +status);

        return status;
    }


    /*
    * execute() block
    */
    public void execute()
    {
        TestLog.info("[AutoCompleteSearch0002][Execute]: Started");
        
        if (isTestCasepass)
        {
            setResult(PASS);
            TestLog.info("[AutoCompleteSearch0002][Execute]: <<<<< TestCase Pass >>>>>");
        } 
        else
        {
            setResult(FAIL);
            TestLog.info("[AutoCompleteSearch0002][Execute]: <<<<< TestCase Fail >>>>>");
        }

        try
        {
            /* stop and dispose the search session */
            acsProvider.dispose();
            TestLog.info("[AutoCompleteSearch0002][Execute]: Search Stopped and Session disposed");
        } 
        catch (GlobalSearchException e)
        {
            TestLog.info("[AutoCompleteSearch0002][Execute]: !!!!! GlobalSearchException:" +e.getMessageId());
        }

        stall(AutoCompleteSearchSuite.AC_STALL_TIME);
        TestLog.info("[AutoCompleteSearch0002][Execute]: ended");
    }

    /*
    * unInit() block
    */
    public void unInit()
    {
        TestLog.info("[AutoCompleteSearch0002][Uninit]: Start");
        acsFilter       = null;
        acsProvider     = null;
        gsManager       = null;
        filterType      = -1;
        bookingType     = -1;
        searchString    = null;
    }
    
    /*
    *  Search start notification
    */
    public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0002][onSearchStart]: SEARCH COMPLETED :" +status);

        try
        {
            /* get result list */
            acsResultList = autoCompleteProvider.getSearchResultList();
            String resultSearchString = null;
            TestLog.info("[AutoCompleteSearch0002][onSearchStart]: acsResultList:" + acsResultList.size());

            if(acsResultList.size() <= 0)
            {
                TestLog.info("[AutoCompleteSearch0002][onSearchStart]: !!!!! No results present");
            }
            else
            {
                for (int i = 0; i < acsResultList.size(); i++)
                {
                    /* get each result */
                    acsResult = (AutoCompleteSearchResultItem) acsResultList.elementAt(i);

                    resultSearchString = acsResult.getAutoCompletedString();
                    
                    TestLog.info("RESULT["+i+"]  String:" +resultSearchString+ " Source:" +acsResult.getResultSource());

                    /* check source type for each result */
                    if(acsResult.getResultSource() != SourceType.RECORDED) 
                    {
                        TestLog.info("[AutoCompleteSearch0002][onSearchStart]: !!!!! wrong Source:" +acsResult.getResultSource());
                        isTestCasepass = false;
                        break;
                    }
                    
                    isTestCasepass = true;
                }
            }
        } 
        catch (GlobalSearchException e)
        {
            TestLog.info("[AutoCompleteSearch0002][onSearchStart]: !!!!! GlobalSearchException:" +e.getMessageId());
        }
        stall(0);
    }

    /*
    *  Search ERROR notification
    */
    public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        TestLog.info("[AutoCompleteSearch0002][onSearchError]: !!!!! TestCase FAIL");
        stall(0);
    }

    /*
    *  Search Destroy notification
    */
    public void onSearchDestroy(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0002][onSearchDestroy]: Search Destroyed");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }

    /*
    *  Search STOP notification
    */
    public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider, int status)
    {
        TestLog.info("[AutoCompleteSearch0002][onSearchStop]: Search Stopped");
        AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
        stall(0);
    }

	public static String getReqSearchString1(int FilterType)
	{
		XTVManager 		xtvMgr 			= null;
		XTVEventFilter 	xEventFilter 	= null;
		XTVEventList 	xtvEventList 	= null;
		DiskEvent 		event 			= null;
		String          event_name      = null;
		int             i 				= 0;
		
		try 
		{
			xtvMgr = XTVManager.getInstance();
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORDED_ON_DISK);
			xEventFilter.setXTVFilterType(XTVFilterType.SERIES_LINK_ALL);
			
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - xtvEventList size:" +xtvEventList.size());
		} 
		catch (InvalidParameterException e2)
		{
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - getXTVEventList - !!!!! InvalidParameterException, " +e2.getMessageId());
		} 
		catch (BookingException e2)
		{
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - getXTVEventList - !!!!! BookingException, " +e2.getMessageId());
		}

		if ((xtvEventList == null) || (xtvEventList.size() <= 0))
		{
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - !!!!! Your requested record content isn't present on the disk");
		}

		
		if(xtvEventList.size() > 0)
		{
			/*
			* This loop is to print all request related events
			*/
			for(i = 0; i < xtvEventList.size(); i++)
			{
				TestLog.info("[AutoComplete000Suite][getReqSearchString] : " +i);
				
				event = (DiskEvent) (XTVEvent) xtvEventList.elementAt(i);

				if(true == searchForReqString1(event, FilterType))
				{
					event_name = event.getName();
					TestLog.info("[AutoComplete000Suite][getReqSearchString] - [CONTENT:"+i+"]:" +event_name);
					break;
				}
			}
		}
		
		return event_name;
	}

	private static boolean searchForReqString1(DiskEvent event, int FilterType)
	{
		boolean retStatus = false;

		TestLog.info("[AutoComplete000Suite][getReqSearchString] : " +event.getName());
		
		try
		{
			if((ContentStatus.COMPLETE == event.getContentStatus()) && (event.isSeriesEvent()))
			{
				TestLog.info("[AutoComplete000Suite][getReqSearchString] - COMPLETE & isSeriesEvent is present:"+event.getName());
				retStatus = true;
			}
		}
		catch(Exception e)
		{
			TestLog.debug(" [BookRecordingTestCase3][searchForReqString] !!!! getContentStatus() exception:" +e.getMessage());
		}

		return retStatus;
	}
}
