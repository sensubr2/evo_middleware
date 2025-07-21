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
 *  File Name               :  GSALogicalORLanguageValidlanguage.java
 *  Author                  :  Chandrababu K
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro5C;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.xtvsi.IPEvent;


/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search to search from source SourceType.PDL.                                      	  *             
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

public class GSALogicalORLanguageValidlanguage extends TestCase {

	TestCaseParam tcp;
	
	GlobalSearchFilter globalSearchFilter = null;
	GlobalSearchProvider globalSearchProvider = null;
	GlobalSearchManager globalSearchManager = null;
	GlobalSearchResultList globalSearchResultList = null;
	SearchResultItem searchResultItem = null;
	GlobalSearchListenerImpl listener = new GlobalSearchListenerImpl();
	private RetrievalConfig retrievalConfig;
	SortCriteria sortCriteria = null;
	
	String searchString;
	String language;
	
	int languageType;
	int source;
	int searchField;
	int sourceOfResults;
	int sortOrder;
	int sortType;
	
	boolean isResults;
	boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Inside init()");
		tcp = param;
		
		try {
			
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Get inputs");
			searchString = ParameterExtractor.getStringParamValue(tcp,"SearchString");
			language = ParameterExtractor.getStringParamValue(tcp,"Language");
			languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
			searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
			sortOrder = ParameterExtractor.getIntParamValue(tcp, "SortOrder");
			sortType = ParameterExtractor.getIntParamValue(tcp, "SortType");
			
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Get globalSearchFilter");
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
			
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Set input to globalSearchFilter");
			//globalSearchFilter.setMaxResults(1000);
			globalSearchFilter.setRegionId(Astro5CSuite.REGIONID);
			globalSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
			globalSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
			globalSearchFilter.setSearchField(searchField);
			globalSearchFilter.setLanguage(languageType,language);
			globalSearchFilter.setSearchString(searchString);
			globalSearchFilter.setTimeLimit(50000);

			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Create and set sortCriteria");
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);
			
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Get globalSearchProvider");
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter,sortCriteria, listener);
			status = true;

		} catch (Exception e) {
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Exception :"+e.getMessage());
			status = false;
		}


		if (status) {
			try {
				TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Start Search");
				globalSearchProvider.startSearch();

			} catch (GlobalSearchException e) {
				TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Start Search failed. Exception : "+e.getMessage());
				status = false;
			}
		}

		
		if (status == true){
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Start Stall");
			stall(Astro5CSuite.GSA_SEARCH_STALL_TIME);
		}
			
		TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[GSALogicalORLanguageValidlanguage][execute()] Inside execute()");
		if (isResults) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase FAIl:");
			setResult(FAIL);
		}
		
		try {
			TestLog.info("[GSALogicalORLanguageValidlanguage][execute()] Dispose results");
			globalSearchProvider.dispose();
			TestLog.info("[GSALogicalORLanguageValidlanguage][execute()] Stall for dispose");
			stall(Astro5CSuite.GSA_SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("[GSALogicalORLanguageValidlanguage][execute()] Dispose failed. Exception : "+e.getMessage());
		}
		
		TestLog.info("[GSALogicalORLanguageValidlanguage][execute()] Exit from execute()");
	}

	public void unInit() {
		TestLog.info("[GSALogicalORLanguageValidlanguage][unInit()] Inside unInit()");
		
		globalSearchFilter = null;
		sortCriteria = null;
		globalSearchProvider = null;
		globalSearchManager = null;
		
		TestLog.info("[GSALogicalORLanguageValidlanguage][unInit()] Exit from unInit()");
	}



	public class GlobalSearchListenerImpl implements GlobalSearchListener{

		public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] callback");
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] Stall for close");
			stall(Astro5CSuite.CLEAR_STALL_TIME);
		}

		public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Inside onGlobalSearchError()");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Status : "+status);


			switch (status) {
			case SearchStatus.FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Failed");
				break;
			case SearchStatus.INTERRUPTED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Interrupted");
				break;
			case SearchStatus.TIMEDOUT:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Timeout");
				break;
			case SearchStatus.TIMEDOUT_STOP_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Timeout stop failed");
				break;
			case SearchStatus.DISPOSE_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Dispose failed");
				break;
			case SearchStatus.RETRIEVAL_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Retrival failed");
				break;
			case SearchStatus.RETRIEVAL_INSUFFICIENT:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Retrival insufficient");
				break;
			case SearchStatus.STOP_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Stop failed");
				break;
			case SearchStatus.EXPAND_RESULT_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Expand result failed");
				break;
			}
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Stall for error");
			stall(Astro5CSuite.CLEAR_STALL_TIME);
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Exit from onGlobalSearchError()");
		}

		public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] callback");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Stall for expand");
			stall(Astro5CSuite.CLEAR_STALL_TIME);
		}

		public void onGlobalSearchRetrieval(
				GlobalSearchProvider globalSearchProvider, int status) {

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Status : "+status);
			
			try {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get globalSearchResultList");
				globalSearchResultList = globalSearchProvider.getSearchResultList();
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Size : "+globalSearchResultList.size());
				isResults = true;
			} catch (GlobalSearchException e) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get globalSearchResultList failed. Exception : "+e.getMessage());
				isResults = false;
			}

			if (isResults) {
				
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Size : "+globalSearchResultList.size());
				for (int index = 0; index < globalSearchResultList.size(); index++) {
					
				
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get searchResultItem");
					searchResultItem = (SearchResultItem) globalSearchResultList.elementAt(index);
					
					printGlobalSearchResult(searchResultItem);
				
				}
			}
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Stall for Retrieval");
			stall(Astro5CSuite.CLEAR_STALL_TIME);
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
		}

		public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,int status) {
			
			boolean isRetrievePage = false;
			int count = -1;

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Inside onGlobalSearchStart()");

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Status : "+status);
			
			if (status == SearchStatus.IN_PROGRESS) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Search in progress");

			}
			if (status == SearchStatus.INITIATED) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Search initiated");

			}
			if (status == SearchStatus.COMPLETED) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Search completed");

			}
			if ((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED)) {

				try {
					count = globalSearchProvider.getResultCount();
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Result Count : "+count);
				} catch (GlobalSearchException e1) {
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Get Result Count fialed. Exception :  "+e1.getMessage());
				}
				
				if(count > 0){
					
					try {
						
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] RetrievePage First Page");
						//globalSearchProvider.setPageSize(90);
						retrievalConfig = new RetrievalConfig();
						retrievalConfig
								.setDirection(RetrievalDirection.FIRST_PAGE);

						globalSearchProvider.retrievePage(retrievalConfig);
						isRetrievePage = true;
						
					} catch (GlobalSearchException e) {
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] RetrievePage First Page failed. Exception :"+e.getMessage());
						isRetrievePage = false;
					}
					
				} else {
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Result are empty. Count : "+count);
				}
				

				if (isRetrievePage == true){
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Stall for RetrievePage First Page");
					stall(Astro5CSuite.GSA_PAGE_RETRIEVAL_STALL_TIME);
				}
					
			}

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Exit from onGlobalSearchStart()");
		}

		
		public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,int status) {

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] callback");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Stall for stop");
			stall(Astro5CSuite.CLEAR_STALL_TIME);
		}
	}
	
	public void printGlobalSearchResult(SearchResultItem sri){
		
		TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Inside printGlobalSearchResult()");
		if (sri != null) {
			TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Is Collapsed: " + sri.isCollapsed());
			TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Result Attributes: " + sri.getAttributes());
			TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Relevency Score: " + sri.getRelevancyScore());
			TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Content: " + sri.getContent());

			Content content = sri.getContent();
			
			if ((content != null) && (sri.isCollapsed() != true)) {
				TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Content Source: " + content.getSource());

				 if((content.getSource() == ContentSourceType.TYPE_VOD) || (content.getSource() == ContentSourceType.TYPE_PDL)){
					 					
					IPEvent ipEvent = (IPEvent) content;
					
					TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Name:  "+ ipEvent.getEventName());
					TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Rating: "+ ipEvent.getEventRating());
					TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Content: "+ ipEvent.getEventContent());
					TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Duration: "+ ipEvent.getEventDuration());
					TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Start Time: "+ ipEvent.getEventStartTime());

				}else {
					TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Source "+ content.getSource());
				}
			} else {
				TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Invalid Content "+ content +" or isCollapsed : "+sri.isCollapsed());
			}
		} else {
			TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Invalid SearchItem : "+ sri);
		}
	
		TestLog.info("[GSALogicalORLanguageValidlanguage][printGlobalSearchResult()] Exit from printGlobalSearchResult()");
	}
}
