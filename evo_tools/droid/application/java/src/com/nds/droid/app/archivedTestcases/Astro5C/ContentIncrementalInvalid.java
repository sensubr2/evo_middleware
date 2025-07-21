/**************************************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************
 *
 *  Project Name            : NDS  EPG Engine DROID
 *  Task/Module Name   		:  
 *  File Name               : GSANextpage.java 
 *  Author                  : Chandrababu K
 *
 **************************************************************************************************


/**
 * 
 */
package com.nds.droid.app.testcases.Astro5C;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchStatus;

/**
 * @author ChandrababuK
 *
 */
public class ContentIncrementalInvalid extends TestCase {

	TestCaseParam tcp = null;
	
	AutoCompleteSearchFilter autoCompleteSearchFilter = null;
	AutoCompleteSearchProvider autoCompleteSearchProvider = null;
	GlobalSearchManager globalSearchManager = null;
	AutoCompleteSearchResultList searchResultList = null;
	AutoCompleteSearchResultItem autoCompleteSearchResultItem = null;
	AutoCompleteSearchListenerImpl listener = new AutoCompleteSearchListenerImpl();
	
	String language = null;
	String searchString = null;
	
	int languageType;
	int searchField;
	int source;
	
	
	boolean status = false;
    boolean result = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		TestLog.info("[ContentIncrementalInvalid][init()] Inside init()");
		
		tcp = param;
		
		try {
			
			searchString = ParameterExtractor.getStringParamValue(tcp, "SearchString");
			language = ParameterExtractor.getStringParamValue(tcp,"Language");
			languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
			searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
			
			TestLog.info("[ContentIncrementalInvalid][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog.info("[ContentIncrementalInvalid][init()] Get autoCompleteSearchFileter");
			autoCompleteSearchFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			
			TestLog.info("[ContentIncrementalInvalid][init()] Set autoCompleteSearchFilter");
			autoCompleteSearchFilter.setTimeLimit(10000);
			autoCompleteSearchFilter.setMaxResults(50);
			autoCompleteSearchFilter.setRegionId(Astro5CSuite.REGIONID);
			autoCompleteSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
			autoCompleteSearchFilter.setSearchField(searchField);
			autoCompleteSearchFilter.setLanguage(languageType,language);
			autoCompleteSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
			
		
			autoCompleteSearchFilter.setSearchType(SearchFilter.AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL);
			
			status = true;
			
		} catch (Exception e) {
			TestLog.info("[ContentIncrementalInvalid][init()] Exception : " + e.getMessage());
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			TestLog.info("[ContentIncrementalInvalid][init()] Get autoCompleteSearchProvider");
			autoCompleteSearchProvider = globalSearchManager.getAutoCompleteSearchProvider(autoCompleteSearchFilter,listener);
			try {

				autoCompleteSearchProvider.startSearch(searchString);
				
			} catch (GlobalSearchException e) {
				TestLog.info("[ContentIncrementalInvalid][init()] Start Search failed. Exception : " +e.getMessage());
				status = false;
			}
		}
		
		if (status){
		
			TestLog.info("[ContentIncrementalInvalid][init()] Start stall");
			stall(Astro5CSuite.CONTENTINCREMENTAL_SEARCH_STALL_TIME);
		}
			
		
		TestLog.info("[ContentIncrementalInvalid][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[ContentIncrementalInvalid][execute()] Inside execute()");
		
		if (result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		try {
			TestLog.info("[ContentIncrementalInvalid][execute()] Dispose Session");
			autoCompleteSearchProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		stall(Astro5CSuite.CONTENTINCREMENTAL_SEARCH_STALL_TIME);
		
		TestLog.info("[ContentIncrementalInvalid][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[ContentIncrementalInvalid][unInit()] Inside unInit()");
		
		tcp = null;
		
		autoCompleteSearchFilter = null;
		autoCompleteSearchProvider = null;
		globalSearchManager = null;
		searchResultList = null;
		autoCompleteSearchResultItem = null;
		listener = null;
		
		language = null;
		searchString = null;
		
		TestLog.info("[ContentIncrementalInvalid][unInit()] Exit from unInit()");
	}

	public class AutoCompleteSearchListenerImpl implements AutoCompleteSearchListener{
		
		public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
				int status) {

			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Inside onSearchStart()");

			if(status == SearchStatus.COMPLETED){
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Search Completed");
				try {
					TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Get SearchResultList");
					searchResultList = autoCompleteProvider.getSearchResultList();
				} catch (GlobalSearchException e) {
					TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Get SearchResultList failed. Exception :"+e.getMessage());
				}
				
				if(searchResultList != null){
					TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] SearchResultList size :" +searchResultList.size());
					if(searchResultList.size() == 0){
						
						result = true;
												
						
					} else {
						TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] SearchResultList is Empty.  SearchResultList size :" +searchResultList.size());
					}
					
				}else{
					TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] SearchResultList is null.  SearchResultList :"+searchResultList);
				}
				
				
			}else {
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Auto Complete Search failed. Failed Status : "+status );
			}
			

			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Exit from onSearchStart()");
		}

		public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
				int status) {
			
			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()] Inside onSearchError()");
			
			switch (status) {
			case SearchStatus.FAILED:
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()]  Search FAILED");
				break;
			
			case SearchStatus.DISPOSE_FAILED:
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()]  Search DISPOSE_FAILED");
				break;
			
			case SearchStatus.STOP_FAILED:
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()]  Search STOP_FAILED");
				break;
			
			case SearchStatus.TIMEDOUT:
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()]  Search TIMEDOUT");
				break;
			
			case SearchStatus.DISPOSE_SUCCESS:
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()]  Search DISPOSE_SUCCESS");
				break;
			
			case SearchStatus.INTERRUPTED:
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()]  Search INTERRUPTED");
				break;
			
			case SearchStatus.TIMEDOUT_STOP_FAILED:
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()]  Search TIMEDOUT_STOP_FAILED");
				break;

			}
			
			stall(Astro5CSuite.CLEAR_STALL_TIME);

			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()] Exit from onSearchError()");
		}

		public void onSearchDestroy(
				AutoCompleteSearchProvider autoCompleteProvider, int status) {
			
			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchDestroy()] Search Destroyed" + status);

			stall(Astro5CSuite.CLEAR_STALL_TIME);

		}

		public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
				int status) {
			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStop()] Search  Stop");
			
			stall(Astro5CSuite.CLEAR_STALL_TIME);

		}
	}
	
}