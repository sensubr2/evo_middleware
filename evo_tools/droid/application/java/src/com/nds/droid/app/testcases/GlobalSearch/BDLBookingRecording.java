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
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  GlobalSearch
 *  File Name               :  BDLBookingRecording.java
 *  Author                  :  Raghavendra / Gurpreet
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;

import java.io.IOException;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.globalsearch.SearchFilter;


/**********************************************************************************************************
 * TestCase to validate the booked BDL event is displayed in GSA planner
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search to search from source SourceType.RECORDED.                                      *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success get search Result list.                                                  *                       
 * 6) if results is more than 0 , from result list  get a source of the result, 			        	  *	
 *     compare with  source type what we have passed to filter                                            *
 *     else pass test case.                                                                               *   
 * 7) if source is  matching then test case is pass.	                                                  *                                                                                  *
 *                                                                                                        *
 * ********************************************************************************************************/
public class BDLBookingRecording extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;


	private String searchString;

	private int source;

	private int searchField;

	private TestCaseParam tcp;

	private boolean recordedResult;

	private SearchResultItem gsResultsOne;

	private int sourceOfResults;

	private boolean status = false;
	
	private int sortOrder;

	private int sortType;

	private boolean retrieveInitiated = false;

	private String language;

	private Content content;
	
	private String regionID;
	
	
	/**
	 * To hold  first event locator from GSA result. For playback
	 * */
	public static XTVEventLocator xtvFirstEventLocator;
	public static XTVEventLocator xtvSecondEventLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		try {

			TestLog.info("Init started");
			
			// read droid.cfg to get service number which has 5 min event duration
			readDroidCfgParam();
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

				gsFilter.setGroupType(GroupContent.GROUP_TYPE_SERIES_NAME);
				gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GROUP);
				gsFilter.collapseResults(true);
				gsFilter.setMaxResults(2000);
				gsFilter.setTimeLimit(0);
				gsFilter.setThreshold(10);
				gsFilter.setRegionId(regionID);
				gsFilter.setSearchLanguage("eng");
				gsFilter.setCurrencyCode("sek");
				gsFilter.setCircularMode(1);
				gsFilter.collapseResults(false);
				gsFilter.setSource(GSAContantsforTestcases.SOURCE_RECORDED);
				
				DVRFilter [] dvrFilters = new DVRFilter[1];
				DVRFilter filter = DVRFilter.getDVRFilter();
				filter.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_PUSH);
				filter.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
				dvrFilters[0] = filter;
				gsFilter.setDVRFilters(dvrFilters);
				
			sortOrder = ParameterExtractor.getIntParamValue(tcp, "order");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);
			
			
			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			
			status = true;
			
			TestLog.info("[GLobasearch4] Init Ended: timeLimit: "
					+ GlobalSearchSuite.GS_TIME_LIMIT + " maxResults: "
					+ GlobalSearchSuite.GS_MAX_RESULTS + " searchField: "
					+ searchField + " searchLanguage: " + " source: " + source
					+ " searchString: " + searchString);

		} catch (Exception e) {
			TestLog.info("Exception raised in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status == true) {
			
			try {
				gsProvider.startSearch();
				TestLog.info("Perforamce added");
			} catch (GlobalSearchException e) {
					TestLog
						.info("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);

		TestLog.info("init ended");
		
		return status;

	}
	
	private void readDroidCfgParam(){
		DroidConfig droidCfg = new DroidConfig();
		
		TestLog.info("readDroidCfgParam, start");
		
		try {
			droidCfg.openDroidCfgFile();			

			regionID = droidCfg.getString("BDL", "REGION_ID");	
			
			TestLog.info("readDroidCfgParam, regionID = " + regionID);			
			
			droidCfg.closeFile();
		} catch (IOException e) {
			TestLog.info("readDroidCfgParam, IOException while openDroidCfgFile or closeFile call " + e.getMessage());			
			e.printStackTrace();
		}catch (InvalidParameterException e1) {
			TestLog.info("readDroidCfgParam, InvalidParameterException while openDroidCfgFile or closeFile call " + e1.getMessage());			
			e1.printStackTrace();
		}
		
		TestLog.info("readDroidCfgParam, end");
	}
	

	public void execute() {
		TestLog.info("Execute started");
		if (recordedResult) {
			TestLog.info("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.info("TestCase FAIL");
			setResult(FAIL);
		}

		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}

		TestLog.info("Execute ended");
	}

	public void unInit() {
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback");
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			TestLog.info("gsResult : size" + gsResult.size());
				for (int i=0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info("CurrentIndex: " + gsResult.getCurrentIndex());

				GlobalSearchSuite.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				content = gsResultsOne.getContent();
				XTVEvent xtvEvent = (XTVEvent) content;
				xtvFirstEventLocator=((XTVEventLocator)xtvEvent.getEventLocator());
				String eventName = xtvEvent.getName();
				TestLog.info("eventName: " + eventName);
				if(gsResult != null && gsResult.size() >1){            
				       SearchResultItem gsTwo= (SearchResultItem)gsResult.elementAt(1);
				Content contentTwo= gsTwo.getContent();
				            if(contentTwo.getSource() == ContentSourceType.TYPE_RECORDED)
				            {
				             XTVEvent xtvEvent1 = (XTVEvent) contentTwo;  
				             TestLog.info("Name: " + xtvEvent1.getName());
			TestLog.info("Rating: " + xtvEvent1.getEventRating());
			TestLog.info("Content: " + xtvEvent1.getEventContent());
			TestLog.info("Duration: " + xtvEvent1.getEventDuration());
			TestLog.info("Start Time: " + xtvEvent1.getEventStartTime());
				TestLog
				.info("Thumbnail URL: "
				+ xtvEvent.getThumbnailURL());
			TestLog.info("Star Rating: " + xtvEvent.getStarRating());
			TestLog.info("Year Of Release: "
				+ xtvEvent.getYearOfRelease());
				             
				             xtvSecondEventLocator=((XTVEventLocator)xtvEvent1.getEventLocator());
				             TestLog.info("XTV Locator from suite lower case "+xtvFirstEventLocator);
				             stall(0);
				            }
				}
				
				
				
			
				
				
				boolean stringEqual = GlobalSearchSuite.compareSearchString(
						searchString, eventName);

				boolean sourceEqual = GlobalSearchSuite.compareSourceType(
						sourceOfResults, source);
				
				TestLog.info(" stringEqual " + stringEqual + " sourceEqual "
						+ sourceEqual);

				if (sourceEqual && (sourceEqual || stringEqual)) {
					recordedResult = true;
					TestLog.info("Results Got");
				} else {
					recordedResult = false;
					break;
				}
			}
		}
		/* Got the retrlieve success notification. Stop the timer. */
		stall(0);
	}
	

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */

			retrieveStatus = GlobalSearchSuite.getPage(
					GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.FIRST_PAGE,
					globalSearchProvider);
			retrieveInitiated=true;
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);

			if (retrieveStatus) {
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} else {
				stall(GlobalSearchSuite.CLEAR_TIMER);
			}

		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback");
	}
	
	
	
		


}

