/******************************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *******************************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  Astro6A_ExpndSetColInfoIsSer
 *  File Name               :  Astro6A_001_IsCollapSrchWthDiffSrchMaskWthSrchFieldAsTitleSortByTitleAndSortTitle.java
 *  Author                  :  Asif Kamal
 *
 *********************************************************************************************************************/

package com.nds.droid.app.testcases.Astro6A_ExpndSetColInfoIsSer;

import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.globalsearch.CollapsedInfo;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.Event;

/* Searching for collapsed and non-collapsed instance result Passing SearchField Title, Source Vod, SortType Title and Sort_Title, and after searching 
 * expanding those collapsed results. 
 */

public class Astro6A_001_IsCollapSrchWthDiffSrchMaskWthSrchFieldAsTitleSortByTitleAndSortTitle extends TestCase 
	implements GlobalSearchListener {
	private String testCaseName = "Astro6A_001_IsCollapSrchWthDiffSrchMaskWthSrchFieldAsTitleSortByTitleAndSortTitle";
	private TestCaseParam tcp;
	private GlobalSearchFilter gsFilter = null;
	private SortCriteria sortCriteria = null;
	private GlobalSearchProvider gsProvider = null;
	private GlobalSearchManager gsManager = null;
	private GlobalSearchResultList gsResult = null;
	private GlobalSearchResultList exgsResult = null;
	private SearchResultItem gsResultOne = null;
	private CollapsedInfo collapsedInfo = null;
	private Event event;
	private String searchString;
	private String colID = null;
	private String colTitle = null;
	private boolean status = true;
	private boolean result = false;
	private int collapse = 0;
	private int sortMask;
	private int matchResult = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName +" Init started");
		tcp = param;
		searchString = ParameterExtractor.getStringParamValue(tcp, "searchString");
		int maskString = ParameterExtractor.getIntParamValue(tcp, "stringMask");
	    collapse = ParameterExtractor.getIntParamValue(tcp, "collapse");
	    sortMask = ParameterExtractor.getIntParamValue(tcp, "sortMask");
	    
		TestLog.info("search string is ::::  " + searchString);
		TestLog.info("collapse is ::::  " + collapse);
		TestLog.info("maskString is ::::  " + maskString);
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter.setMaxResults(GlobalSearchFilter.DEFAULT_MAX_GLOBAL_SEARCH_RESULTS);
	    
		try {
			switch(maskString){
			case Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_FULL_STRING_MASK :
				gsFilter.setString(searchString, GlobalSearchFilter.SEARCH_FULL_STRING);
				break;
			case Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_START_STRING_MASK :
				gsFilter.setString(searchString, GlobalSearchFilter.SEARCH_START_STRING);
				break;
			}
			} catch( IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException ::::  " + e.getMessage());
				status = false;
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException ::::  " + e.getMessage());
				status = false;
			}
		
	    gsFilter.setSearchField(SearchFields.TITLE);
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchLanguage(ISO639Lang.English);
	
		switch(collapse){
		case Astro6A_ExpndSetColInfoIsSerSuite.COLLAPSE_FALSE_MASK :
			gsFilter.collapseResults(false);
			break;
		case Astro6A_ExpndSetColInfoIsSerSuite.COLLAPSE_TRUE_MASK :
			gsFilter.collapseResults(true);	
			break;
		}

		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		
		switch(sortMask){
		case Astro6A_ExpndSetColInfoIsSerSuite.TITLE_MASK :
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
			break;
		case Astro6A_ExpndSetColInfoIsSerSuite.SORT_TITLE_MASK :
			sortCriteria.setType(SortCriteria.SORT_TYPE_SORT_TITLE);
			break;
		}
		gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
				sortCriteria, this);
		
		try {
			/* calling this method to start the search */
			gsProvider.startSearch();
			stall( Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME );	
			} catch (GlobalSearchException e) {
				status = false;
				TestLog.info("Exception raised in startSearch.");
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException ::::  " + e.getMessage());
				status = false;
				TestLog.info("Exception raised in startSearch.");
			}
			TestLog.info(testCaseName +" Init ends");
			return status;
		}

	public void execute() {
		TestLog.info(testCaseName +" execute starts");
		try {
			/* calling this method to destroy all the sessions and to release all the resources */
			gsProvider.dispose();
			stall( Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME );
			} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException ::::  " + e.getMessage());
			}
			TestLog.info(testCaseName +" execute ends");	
		}

	public void unInit(){
		TestLog.info(testCaseName +" unInit starts");
		if( result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		tcp = null;
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
		gsResult = null;
		exgsResult = null;
		gsResultOne = null;
		collapsedInfo = null;
		colID = null;
		colTitle = null;
		System.gc();
		TestLog.info(testCaseName +" unInit ends");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchClose : callback entering"+ status);
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchError : callback entering"+ status);
		if( status == SearchStatus.FAILED){
			TestLog.info("onGlobalSearchError : callback searching failed");
		} else if( status == SearchStatus.RETRIEVAL_FAILED){
			
			TestLog.info("onGlobalSearchError : callback retrieval failed");
		} else if( status == SearchStatus.EXPAND_RESULT_FAILED){
			
			TestLog.info("onGlobalSearchError : callback expand result failed");
		} else if( status == SearchStatus.DISPOSE_FAILED){
			
			TestLog.info("onGlobalSearchError : callback dispose failed");
		} 
		TestLog.info("onGlobalSearchError : callback Leaving");
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchExpand : callback entering"+ status);
		if( status == SearchStatus.EXPAND_RESULT_SUCCESS )
		{
			try {
				exgsResult = globalSearchProvider.getExpandedSearchResultList(colID);
				TestLog.info("onGlobalSearchExpand : expandedList : "+ exgsResult.size());
				
				/* printing information of the collapse events */
				if( exgsResult != null)
				{
					for( int i = 0; i < exgsResult.size(); i++)
					{
						gsResultOne = (SearchResultItem) exgsResult.elementAt(i);
						event = (Event) gsResultOne.getContent();
						if(event!= null)
						{
							TestLog.info("onGlobalSearchExpand : event name : "+ event.getEventName());
							TestLog.info("onGlobalSearchExpand : event loactor : "+ event.getEventLocator());
							TestLog.info("onGlobalSearchExpand : event source : "+ event.getSource());	
							TestLog.info("::::::::::::::::::::::::::::::::::::::::" );
							/*checking each event source type*/
							if(event.getSource() == ContentSourceType.TYPE_VOD) {
								matchResult++;
							} else {
								TestLog.info("event source type other than vod");
								break;
							}
						} else {
							TestLog.info("event is null");
							break;
						}
					}	
				} else {
					TestLog.info("exgsResult is null");
				}
				} catch (GlobalSearchException e) {
					TestLog.info("onGlobalSearchExpand : callback Leaving" + e.getMessageId());
				} catch (NullPointerException e) {
					TestLog.info("NullPointerException ::::  " + e.getMessage());
				}	
				
				if(matchResult == exgsResult.size()) {
					TestLog.info("matchResult value is *****  "+matchResult);
					result = true;
				} else {
					TestLog.info("matchResult value is ****  "+matchResult);
				}
		}
		stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
		TestLog.info("onGlobalSearchExpand : callback Leaving");
		}

	public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback entering : "+ status);
		if( status == SearchStatus.RETRIEVAL_SUCCESS)
		{
				try {
					gsResult = globalSearchProvider.getSearchResultList();
					TestLog.info("onGlobalSearchRetrieval : search result list : "+ gsResult.size());
					for( int i = 0; i<gsResult.size(); i++)
					{
						gsResultOne = (SearchResultItem) gsResult.elementAt(i);
						TestLog.info("onGlobalSearchRetrieval : SearchResultItem is collapseTpye  : " +  gsResultOne.isCollapsed());
			
						if( gsResultOne.isCollapsed())
						{
							TestLog.info("onGlobalSearchRetrieval : SearchResultItem is collapsed type. " );
							collapsedInfo = gsResultOne.getCollapsedInfo();
							colID = collapsedInfo.getCollapseId();
							colTitle  = collapsedInfo.getCollapsedTitle();
							
							TestLog.info("onGlobalSearchRetrieval : callback"+ colID);
							TestLog.info("onGlobalSearchRetrieval : callback"+ colTitle);
							
							globalSearchProvider.expandResults(colID, SourceType.VOD);
							TestLog.info("onGlobalSearchRetrieval : callback going to expand result.");
							stall( Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME );	
							break;
						} else if( collapse == Astro6A_ExpndSetColInfoIsSerSuite.COLLAPSE_FALSE_MASK ) {
							result = true;
							event = (Event) gsResultOne.getContent();
							
							/* printing information of the non_collapsed results */
							TestLog.info("onGlobalSearchRetrieval : event name : "+ event.getEventName());
							TestLog.info("onGlobalSearchRetrieval : event source : "+ event.getSource());
							TestLog.info("onGlobalSearchRetrieval : event start time : "+ event.getEventStartTime());
							TestLog.info("onGlobalSearchRetrieval : event locator : "+ event.getEventLocator());
							TestLog.info(":::::::::::::::::::::::::::::::::::::::");
							stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
						}
					}
				} catch (GlobalSearchException e) {
					TestLog.info("GlobalSearchException : while expanding results"
							+ e.getMessageId());
				} catch (IllegalArgumentException e) {
					TestLog.info("IllegalArgumentException : while expanding results"
							+ e.getMessage());
				} catch (NullPointerException e) {
					TestLog.info("NullPointerException ::::  " + e.getMessage());
				}
		}
		TestLog.info("onGlobalSearchRetrieval : callback Leaving : "+ status);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchStart : callback Entering "+status);
		switch(status)
		{
		case SearchStatus.IN_PROGRESS :
			TestLog.info("SEARCH IN_PROGRESS");
			break;
		case SearchStatus.INITIATED :
			TestLog.info("SEARCH INITIATED");
			break;
		case SearchStatus.COMPLETED :
			TestLog.info("SEARCH COMPLETED");
			try {
				if( globalSearchProvider != null)
				{
					TestLog.info("onGlobalSearchStart : going to retrieve page ");
					int totalResultCount = globalSearchProvider.getResultCount();
					TestLog.info("onGlobalSearchStart : Total result count:  " + totalResultCount);
	
					if( totalResultCount > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE )
					{
						RetrievalConfig retrievalConfig = new RetrievalConfig();
			
						/* Retrieve first page. */
						retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
						retrievalConfig.setSize(Astro6A_ExpndSetColInfoIsSerSuite.PAGE_SIZE);
						
						globalSearchProvider.retrievePage(retrievalConfig);
						TestLog.info("onGlobalSearchStart : going to retrieve page ");
						stall( Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME );
					} else {
						TestLog.info("onGlobalSearchStart : No result found ");
						stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
					}
				}
				} catch (IllegalArgumentException e) {
					TestLog.info("onGlobalSearchStart : IllegalArgumentException ");
				} catch (GlobalSearchException e) {
					TestLog.info("onGlobalSearchStart : GlobalSearchException ");
				} catch (NullPointerException e) {
					TestLog.info("NullPointerException ::::  " + e.getMessage());
				}	
			break;	
		}
		TestLog.info("onGlobalSearchStart : callback Leaving "+status);
		}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchStop : callback Leaving "+status);
		stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
	}
}
