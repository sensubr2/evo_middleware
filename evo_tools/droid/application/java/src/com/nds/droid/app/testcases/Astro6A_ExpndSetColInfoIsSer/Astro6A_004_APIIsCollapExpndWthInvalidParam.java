/*****************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  Astro6A_ExpndSetColInfoIsSer
 *  File Name               :  Astro6A_004_APIIsCollapExpndWthInvalidParam.java
 *  Author                  :  Asif Kamal
 *
 ******************************************************************************/

package com.nds.droid.app.testcases.Astro6A_ExpndSetColInfoIsSer;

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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;

/* Searching for collapsed instance result Passing  Source Vod, SortType Title and after searching expanding those results passing wrong 
 * source type, invalid colID and null.
 */
public class Astro6A_004_APIIsCollapExpndWthInvalidParam extends TestCase
		implements GlobalSearchListener {
	private String testCaseName = "Astro6A_004_APIIsCollapExpndWthInvalidParam";
	private TestCaseParam tcp;	
	private GlobalSearchFilter gsFilter = null;
	private SortCriteria sortCriteria = null;
	private GlobalSearchProvider gsProvider = null;
	private GlobalSearchManager gsManager = null;
	private GlobalSearchResultList gsResult = null;
	private SearchResultItem gsResultOne = null;
	private CollapsedInfo collapsedInfo = null;
	private String colID = null;
	private String colTitle = null;
	private boolean status = true;
	private boolean nextPage = true;
	private boolean result = false;
	private int colIdVod = 0;
	private final int WRONG_SOURCE_TYPE = 1;
	private final int INVALID_COLID = 2;
	private final int NULL_VALUE = 3;
		
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName +" Init started");
		tcp = param;
	    colIdVod = ParameterExtractor.getIntParamValue(tcp, "colIdVod");
		TestLog.info("setting colVod is ::::  " + colIdVod);
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter.setMaxResults(GlobalSearchFilter.DEFAULT_MAX_GLOBAL_SEARCH_RESULTS );
		TestLog.info("max set result is ::::  " + gsFilter.getMaxResults());
	
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchLanguage(ISO639Lang.English);
		gsFilter.collapseResults(true);
		
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
		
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
		}	
		TestLog.info(testCaseName +" Init ends");
		return status;
	}

	public void execute() {
		TestLog.info(testCaseName +" execute started");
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
		TestLog.info(testCaseName +" unInit start");
		if( result){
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
		gsResultOne = null;
		collapsedInfo = null;
		System.gc();
		TestLog.info(testCaseName +" unInit ends");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchClose : callback entering"+ status);
		stall ( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchError : callback entering"+ status);
		if( status == SearchStatus.FAILED){
			TestLog.info("onGlobalSearchError : callback searching failed");
		} else if( status == SearchStatus.RETRIEVAL_FAILED){
			TestLog.info("onGlobalSearchError : callback retrieval failed");
		} else if( status == SearchStatus.EXPAND_RESULT_FAILED){
			result = true;
			TestLog.info("onGlobalSearchError : callback expand result failed due to wrong source type or colId");
		} else if( status == SearchStatus.DISPOSE_FAILED){
			TestLog.info("onGlobalSearchError : callback dispose failed");
		} 
		TestLog.info("onGlobalSearchError : callback Leaving");
		stall ( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchExpand : callback entering"+ status);
		stall ( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
		TestLog.info("onGlobalSearchExpand : callback Leaving");
	}

	public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback entering : "+ status);
		boolean nullStatus = false;
		if( status == SearchStatus.RETRIEVAL_SUCCESS)
		{
			try {
				gsResult = globalSearchProvider.getSearchResultList();
				TestLog.info("onGlobalSearchRetrieval : serchResultList : "+ gsResult.size());
				
				for( int i = 0; i<gsResult.size(); i++)
				{
					gsResultOne = (SearchResultItem) gsResult.elementAt(i);
					TestLog.info("onGlobalSearchRetrieval : SearchResultItem : " + gsResultOne.isCollapsed());
					if( gsResultOne.isCollapsed())
					{
						nextPage = false;
						TestLog.info("onGlobalSearchRetrieval : SearchResultItem is collapsed type. " );
						collapsedInfo = gsResultOne.getCollapsedInfo();
						colID = collapsedInfo.getCollapseId();
					    colTitle  = collapsedInfo.getCollapsedTitle();
						
						TestLog.info("onGlobalSearchRetrieval : callback"+ colID);
						TestLog.info("onGlobalSearchRetrieval : callback"+ colTitle);
						/* Expanding the collapsed result passing wrong source, invalid id and null value */
						
						switch(colIdVod)
						{
						case WRONG_SOURCE_TYPE:
							globalSearchProvider.expandResults(colID, SourceType.BROADCAST);
							TestLog.info("onGlobalSearchRetrieval : callback going to expand result.");
							break;
						case INVALID_COLID:
							colID = colID + "INVALID";
							TestLog.info("onGlobalSearchRetrieval : callback modified colId : "+ colID);
							globalSearchProvider.expandResults(colID, SourceType.VOD);	
							TestLog.info("onGlobalSearchRetrieval : callback going to expand result.");
							break;
						case NULL_VALUE:
							TestLog.info("onGlobalSearchRetrieval : callback passing null value");
							nullStatus = true;
							globalSearchProvider.expandResults(null, SourceType.VOD);
							TestLog.info("onGlobalSearchRetrieval : callback going to expand result.");
							break;
						}	
						/* taking control out of loop */
						stall( Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME );	
						break;
					}
				}
				/* Retrieving next page for collapsed instance */
				if( nextPage )
				{
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
					retrievalConfig.setSize(Astro6A_ExpndSetColInfoIsSerSuite.PAGE_SIZE);
					
					globalSearchProvider.retrievePage(retrievalConfig);
					TestLog.info("onGlobalSearchStart : going to retrieve next page ");
					stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME );
				}
				} catch (GlobalSearchException e) {
					TestLog.info("GlobalSearchException : while expanding results "
							+ e.getMessageId());
				} catch ( IllegalArgumentException e) {
					TestLog.info("IllegalArgumentException : while expanding results "
							+ e.getMessage());
				} catch (NullPointerException e) {
					if(nullStatus)
						result = true;
					TestLog.info("NullPointerException : while expanding results "
							+ e.getMessage());
					stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
				} 
		}
		TestLog.info("onGlobalSearchRetrieval : callback Leaving : "+ status);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchStart : callback Entering "+status);
		switch(status){
		case SearchStatus.IN_PROGRESS :
			TestLog.info("SEARCH IN_PROGRESS");
			break;
		case SearchStatus.INITIATED:
			TestLog.info("SEARCH INITIATED");
			break;
		case SearchStatus.COMPLETED:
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
				} else {
					TestLog.info("onGlobalSearchStart : globalSearchProvider is null ");
					stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
				}
				} catch (IllegalArgumentException e) {
					TestLog.info("onGlobalSearchStart : IllegalArgumentException ");
					stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
				} catch (GlobalSearchException e) {
					TestLog.info("onGlobalSearchStart : GlobalSearchException ");
					stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
				} catch (NullPointerException e) {
					TestLog.info("NullPointerException ::::  " + e.getMessage());
					stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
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
