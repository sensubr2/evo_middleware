package com.nds.droid.app.testcases.Astro5C;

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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

public class GSALogicalORLanguageInvalidlanguage extends TestCase {

	int searchStallTime = 50000;
	
	TestCaseParam tcp;
	
	GlobalSearchFilter globalSearchFilter = null;
	GlobalSearchProvider globalSearchProvider = null;
	GlobalSearchManager globalSearchManager = null;
	GlobalSearchResultList globalSearchResultList = null;
	SearchResultItem searchResultItem = null;
	GlobalSearchListenerImpl listener = new GlobalSearchListenerImpl();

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
	boolean retrieveInitiated;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Inside init()");
		tcp = param;
		
		try {
			
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Get inputs");
			searchString = ParameterExtractor.getStringParamValue(tcp,"SearchString");
			language = ParameterExtractor.getStringParamValue(tcp,"Language");
			languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
			searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
			sortOrder = ParameterExtractor.getIntParamValue(tcp, "SortOrder");
			sortType = ParameterExtractor.getIntParamValue(tcp, "SortType");
			
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Get globalSearchFilter");
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
			
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Set input to globalSearchFilter");
			globalSearchFilter.setMaxResults(1000);
			globalSearchFilter.setRegionId(Astro5CSuite.REGIONID);
			globalSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
			globalSearchFilter.setSearchField(searchField);
			globalSearchFilter.setLanguage(languageType,language);
			globalSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
			globalSearchFilter.setSearchString(searchString);
			globalSearchFilter.setTimeLimit(50000);

			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Create and set sortCriteria");
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);
			
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Get globalSearchProvider");
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter,sortCriteria, listener);
			status = true;
			
			

		} catch (Exception e) {
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Exception :"+e.getMessage());
			status = false;
		}


		if (status) {
			try {
				TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Start Search");
				globalSearchProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Start Search failed. Exception : "+e.getMessage());
				status = false;
			}
		}

		
		if (status == true){
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Start Stall");
			stall(Astro5CSuite.GSA_SEARCH_STALL_TIME);
		}
			
		TestLog.info("[GSALogicalORLanguageInvalidlanguage][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[GSALogicalORLanguageInvalidlanguage][execute()] Inside execute()");
		
		if (isResults) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase Fail:");
			setResult(FAIL);
		}
		
		try {
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][execute()] Dispose results");
			globalSearchProvider.dispose();
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][execute()] Stall for dispose");
			stall(Astro5CSuite.GSA_SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("[GSALogicalORLanguageInvalidlanguage][execute()] Dispose failed. Exception : "+e.getMessage());
		}
		
		TestLog.info("[GSALogicalORLanguageInvalidlanguage][execute()] Exit from execute()");
	}

	public void unInit() {
		TestLog.info("[GSALogicalORLanguageInvalidlanguage][unInit()] Inside unInit()");
		
		globalSearchFilter = null;
		sortCriteria = null;
		globalSearchProvider = null;
		globalSearchManager = null;
		
		TestLog.info("[GSALogicalORLanguageInvalidlanguage][unInit()] Exit from unInit()");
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
				isResults = false;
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
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Stall for Retrieval");
			stall(Astro5CSuite.CLEAR_STALL_TIME);
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
		}

		public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,int status) {
			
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
				try {
					count = globalSearchProvider.getResultCount();
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Result Count : "+count);
				} catch (GlobalSearchException e1) {
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Get Result Count fialed. Exception :  "+e1.getMessage());
				}
				
				if(count == 0){
					isResults = true;
				}else {
					isResults = false;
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
	
}
