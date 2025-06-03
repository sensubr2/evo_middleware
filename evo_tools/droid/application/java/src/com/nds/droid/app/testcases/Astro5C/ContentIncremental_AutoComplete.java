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

public class ContentIncremental_AutoComplete  extends TestCase implements AutoCompleteSearchListener{

	AutoCompleteSearchProvider autoCompleteSearchProvider = null;
	AutoCompleteSearchHelper autoCompleteSearchHelper = null;
	
	String searchString = null;
	
	boolean status = false;
    boolean isTestCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		TestLog.info("[ContentIncremental_AutoComplete][init()] Inside init()");
		
		AutoCompleteSearchFilter autoCompleteSearchFilter = null;
		String language = null;
		
		int languageType;
		int searchField;
		TestCaseParam tcp = null;
		
		tcp = param;
		
		searchString = ParameterExtractor.getStringParamValue(tcp, "SearchString");
		language = ParameterExtractor.getStringParamValue(tcp,"Language");
		languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
		searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
		
		autoCompleteSearchHelper = new AutoCompleteSearchHelper();
		
		autoCompleteSearchFilter = autoCompleteSearchHelper.getAutoCompleteSearchFilter(searchField, languageType, language, SearchFilter.AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL);
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (autoCompleteSearchFilter != null) {
			TestLog.info("[ContentIncremental_AutoComplete][init()] Get autoCompleteSearchProvider");
			autoCompleteSearchProvider = autoCompleteSearchHelper.getAutoCompleteSearchProvider(autoCompleteSearchFilter, this);
			
			try {

				autoCompleteSearchProvider.startSearch(searchString);
				status = true;
				
			} catch (GlobalSearchException e) {
				TestLog.info("[ContentIncremental_AutoComplete][init()] Start Search failed. Exception : " +e.getMessage());
				status = false;
			}
		}
		
		if (status){
		
			TestLog.info("[ContentIncremental_AutoComplete][init()] Start stall");
			stall(Astro5CSuite.CONTENTINCREMENTAL_SEARCH_STALL_TIME);
		}
			
		
		TestLog.info("[ContentIncremental_AutoComplete][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[ContentIncremental_AutoComplete][execute()] Inside execute()");
		
		if (isTestCasePassed) {
			
			TestLog.info("[ContentIncremental_AutoComplete][execute()] Testcase passed");
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		autoCompleteSearchHelper.disposeSearchSession(autoCompleteSearchProvider);
		stall(Astro5CSuite.CONTENTINCREMENTAL_SEARCH_STALL_TIME);
		
		TestLog.info("[ContentIncremental_AutoComplete][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[ContentIncremental_AutoComplete][unInit()] Inside unInit()");
		
		autoCompleteSearchProvider = null;
		autoCompleteSearchHelper = null;
		searchString = null;
		
		TestLog.info("[ContentIncremental_AutoComplete][unInit()] Exit from unInit()");
	}


	
	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("[ContentIncremental_AutoComplete][onSearchStart()] Inside onSearchStart()");

		AutoCompleteSearchResultList searchResultList = null;
		
		if(status == SearchStatus.COMPLETED){
			TestLog.info("[ContentIncremental_AutoComplete][onSearchStart()] Search Completed");
			try {
				TestLog.info("[ContentIncremental_AutoComplete][onSearchStart()] Get SearchResultList");
				searchResultList = autoCompleteProvider.getSearchResultList();
				
				if( searchResultList != null){
					
					if(autoCompleteSearchHelper.validateResultList(searchResultList, searchString, false)){
						isTestCasePassed = true;
					} else {
						isTestCasePassed = false;
					}
					
				}
				
			} catch (GlobalSearchException e) {
				TestLog.info("[ContentIncremental_AutoComplete][onSearchStart()] Get SearchResultList failed. Exception :"+e.getMessage());
			}			
			
		}else {
			TestLog.info("[ContentIncremental_AutoComplete][onSearchStart()] Auto Complete Search failed. Failed Status : "+status );
		}
		

		TestLog.info("[ContentIncremental_AutoComplete][onSearchStart()] Exit from onSearchStart()");
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		
		TestLog.info("[ContentIncremental_AutoComplete][onSearchError()] Inside onSearchError()");
		
		autoCompleteSearchHelper.printErrorStatus(status);
		
		stall(Astro5CSuite.CLEAR_STALL_TIME);

		TestLog.info("[ContentIncremental_AutoComplete][onSearchError()] Exit from onSearchError()");
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		
		TestLog.info("[ContentIncremental_AutoComplete][onSearchDestroy()] Search Destroyed" + status);

		stall(Astro5CSuite.CLEAR_STALL_TIME);

	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("[ContentIncremental_AutoComplete][onSearchStop()] Search  Stop");
		
		stall(Astro5CSuite.CLEAR_STALL_TIME);

	}

	
}