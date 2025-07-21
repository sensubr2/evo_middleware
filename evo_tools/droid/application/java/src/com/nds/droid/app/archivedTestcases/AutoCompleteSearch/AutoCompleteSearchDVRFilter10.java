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
 *  File Name               :  AutoCompleteSearch0010.java
 *  Author                  :  Manjunath B
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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

/***************************************************************************************************
 * Description : Autocomplete search for below mentioned DVR filter event status
 *                  Seq-1) EVENT_STATUS_RECORDED_MASK
 *                  Seq-2) EVENT_STATUS_FAILED_RECORDING_MASK
 *                  Seq-3) EVENT_STATUS_PARTIAL_RECORDED_MASK
 *                  Seq-4) EVENT_STATUS_STOPPING_RECORDING_MASK
 * 
 * [STEPS] :
 * 1) extract parameters from sequence xml file   
 * 2) Get required harddisk content string
 * 3) Set autocomplete search filters
 * 4) Start search & wait for results
 * 5) Get search results & check for the source
 * 6) Finally destroy the search session
 ***************************************************************************************************/
public class AutoCompleteSearchDVRFilter10 extends TestCase 
{
    AutoCompleteSearchFilter        acsFilter       = null;
    AutoCompleteSearchProvider      acsProvider     = null;
    GlobalSearchManager             sManager        = null;
    AutoCompleteSearchResultList    acsResultList   = null;
    GlobalSearchManager             gsManager       = null;
    DVRFilter                       dvrFilter       = null;
    AutoCompleteSearchResultItem    acsResult       = null;
    private int                     filterType      = 0;
    private int                     eventStatus     = 0;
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
            TestLog.info("[AutoCompleteSearch0010][Init]: Started");

            /* get the sequence parameters */
            eventStatus = ParameterExtractor.getIntParamValue(param, "eventStatus");
			bookingType = ParameterExtractor.getIntParamValue(param, "bookingType");
            filterType  = ParameterExtractor.getIntParamValue(param, "filterType");

            /* Get a search string for required filter type */
            searchString = AutoCompleteSearchSuite.getReqSearchString(filterType);

            /* initaite class objects */
            gsManager = GlobalSearchManager.getInstance();
            acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
            DVRFilter dvrFilters[] = new DVRFilter[1];
            dvrFilters[0] = DVRFilter.getDVRFilter();

            /* Set DVR filter params */
            dvrFilters[0].setEventStatus(eventStatus);
            dvrFilters[0].setBookingType(bookingType);
            dvrFilters[0].setClassificationType(ContentFilterConstants.CONTENT_FILTER_UNDEF);

            /* Set Auto complete search filters */
            acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
            acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
            acsFilter.setSearchField(SearchFields.TITLE);
            acsFilter.setSearchLanguage(ISO639Lang.English);
            acsFilter.setSource(SourceType.RECORDED);
            acsFilter.setDVRFilters(dvrFilters);
            
            TestLog.info( "[AutoCompleteSearch0010][Init]: INPUT_VALUES: searchField:"    +SearchFields.TITLE );
            TestLog.info( "[AutoCompleteSearch0010][Init]: INPUT_VALUES: searchLanguage:" +ISO639Lang.English );
            TestLog.info( "[AutoCompleteSearch0010][Init]: INPUT_VALUES: source:"         +SourceType.RECORDED );
            TestLog.info( "[AutoCompleteSearch0010][Init]: INPUT_VALUES: searchString:"   +searchString );
            TestLog.info( "[AutoCompleteSearch0010][Init]: INPUT_VALUES: EventStatus:"    +eventStatus );
			TestLog.info( "[AutoCompleteSearch0010][Init]: INPUT_VALUES: bookingType:"    +bookingType );
            TestLog.info( "[AutoCompleteSearch0010][Init]: INPUT_VALUES: BookingType:"    +ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT );
        }
		catch (IllegalArgumentException e)
		{
			TestLog.info("[AutoCompleteSearch0001][Init]: <<< Success >>> " +e.getMessage());
			status = true;
		}
        catch (Exception e)
        {
            TestLog.info("[AutoCompleteSearch0001][Init]: !!!!!! Exception:" +e.getMessage());
        }

        TestLog.info("[AutoCompleteSearch0010][Init]: Ended with status:" +status);

        return status;
    }

    /*
    * execute() block
    */
    public void execute()
    {
        TestLog.info("[AutoCompleteSearch0010][Execute]: Started");
        
        if (status)
        {
            setResult(PASS);
            TestLog.info("[AutoCompleteSearch0010][Execute]: <<<<< TestCase Pass >>>>>");
        } 
        else
        {
            setResult(FAIL);
            TestLog.info("[AutoCompleteSearch0010][Execute]: <<<<< TestCase Fail >>>>>");
        }
    }

    /*
    * unInit() block
    */
    public void unInit()
    {
        TestLog.info("[AutoCompleteSearch0010][Uninit]: Start");
        acsFilter       = null;
        acsProvider     = null;
        gsManager       = null;
        filterType      = -1;
        eventStatus     = -1;
        searchString    = null;
    }
}
