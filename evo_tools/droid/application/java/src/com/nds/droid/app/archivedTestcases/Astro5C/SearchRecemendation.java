package com.nds.droid.app.testcases.Astro5C;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchStatus;

public class SearchRecemendation  extends TestCase implements AutoCompleteSearchListener{

	AutoCompleteSearchProvider autoCompleteSearchProvider = null;
	AutoCompleteSearchHelper autoCompleteSearchHelper = null;
	
	String searchString = null;
	
	boolean status = false;
    boolean isTestCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		TestLog.info("[ContentIncremental][init()] Inside init()");
		
		AutoCompleteSearchFilter autoCompleteSearchFilter = null;
		String language = null;
		
		int languageType;
		int searchField;
		//int source;
		TestCaseParam tcp = null;
		
		tcp = param;
		
		searchString = ParameterExtractor.getStringParamValue(tcp, "SearchString");
		language = ParameterExtractor.getStringParamValue(tcp,"Language");
		languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
		searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
		
		autoCompleteSearchHelper = new AutoCompleteSearchHelper();
		
		autoCompleteSearchFilter = autoCompleteSearchHelper.getAutoCompleteSearchFilter(searchField, languageType, language, SearchFilter.AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL);
		
		/*try {
			
			
			
			
			TestLog.info("[ContentIncremental][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog.info("[ContentIncremental][init()] Get autoCompleteSearchFileter");
			autoCompleteSearchFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			
			TestLog.info("[ContentIncremental][init()] Set autoCompleteSearchFilter");
			autoCompleteSearchFilter.setTimeLimit(10000);
			autoCompleteSearchFilter.setMaxResults(50);
			autoCompleteSearchFilter.setRegionId(Astro5CSuite.REGIONID);
			autoCompleteSearchFilter.setCatalogueId(Integer.parseInt(Astro5CSuite.CATALOGUEID));
			autoCompleteSearchFilter.setSearchField(searchField);
			autoCompleteSearchFilter.setLanguage(languageType,language);
			autoCompleteSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
			
			
			//autoCompleteSearchFilter.setSearchType(SearchFilter.AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL);
			autoCompleteSearchFilter.setSearchType(SearchFilter.SEARCH_TYPE_NORMAL);
			
			status = true;
			
		} catch (Exception e) {
			TestLog.info("[ContentIncremental][init()] Exception : " + e.getMessage());
			status = false;
		}*/
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (autoCompleteSearchFilter != null) {
			TestLog.info("[ContentIncremental][init()] Get autoCompleteSearchProvider");
			//autoCompleteSearchProvider = globalSearchManager.getAutoCompleteSearchProvider(autoCompleteSearchFilter,listener);
			autoCompleteSearchProvider = autoCompleteSearchHelper.getAutoCompleteSearchProvider(autoCompleteSearchFilter, this);
			
			try {

				autoCompleteSearchProvider.startSearch(searchString);
				status = true;
				
			} catch (GlobalSearchException e) {
				TestLog.info("[ContentIncremental][init()] Start Search failed. Exception : " +e.getMessage());
				status = false;
			}
		}
		
		if (status){
		
			TestLog.info("[ContentIncremental][init()] Start stall");
			stall(Astro5CSuite.CONTENTINCREMENTAL_SEARCH_STALL_TIME);
		}
			
		
		TestLog.info("[ContentIncremental][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[ContentIncremental][execute()] Inside execute()");
		
		if (isTestCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		autoCompleteSearchHelper.disposeSearchSession(autoCompleteSearchProvider);
		
		/*try {
			TestLog.info("[ContentIncremental][execute()] Dispose Session");
			autoCompleteSearchProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}*/
		stall(Astro5CSuite.CONTENTINCREMENTAL_SEARCH_STALL_TIME);
		
		TestLog.info("[ContentIncremental][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[ContentIncremental][unInit()] Inside unInit()");
		
		autoCompleteSearchProvider = null;
		autoCompleteSearchHelper = null;
		searchString = null;
		
		TestLog.info("[ContentIncremental][unInit()] Exit from unInit()");
	}


	
	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Inside onSearchStart()");

		AutoCompleteSearchResultList searchResultList = null;
		
		if(status == SearchStatus.COMPLETED){
			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Search Completed");
			try {
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Get SearchResultList");
				searchResultList = autoCompleteProvider.getSearchResultList();
				
				if( searchResultList != null){
					
					if(autoCompleteSearchHelper.validateResultList(searchResultList, searchString, true)){
						isTestCasePassed = true;
					} else {
						isTestCasePassed = false;
					}
					
				}
				
			} catch (GlobalSearchException e) {
				TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Get SearchResultList failed. Exception :"+e.getMessage());
			}			
			
		}else {
			TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Auto Complete Search failed. Failed Status : "+status );
		}
		

		TestLog.info("[AutoCompleteSearchListenerImpl][onSearchStart()] Exit from onSearchStart()");
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		
		TestLog.info("[AutoCompleteSearchListenerImpl][onSearchError()] Inside onSearchError()");
		
		autoCompleteSearchHelper.printErrorStatus(status);
		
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