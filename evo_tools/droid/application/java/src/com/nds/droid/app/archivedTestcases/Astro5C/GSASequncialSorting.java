package com.nds.droid.app.testcases.Astro5C;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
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

public class GSASequncialSorting extends TestCase {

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
		TestLog.info("[GSASequncialSorting][init()] Inside init()");
		tcp = param;
		
		try {
			
			/*TestLog.info("[GSASequncialSorting][init()] Get inputs");
			searchString = ParameterExtractor.getStringParamValue(tcp,"SearchString");
			TestLog.info("[GSASequncialSorting][init()] searchString : " +searchString);
			language = ParameterExtractor.getStringParamValue(tcp,"Language");
			TestLog.info("[GSASequncialSorting][init()] language :"+language);
			languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
			TestLog.info("[GSASequncialSorting][init()] languageType : "+languageType);
			searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
			TestLog.info("[GSASequncialSorting][init()] searchField : "+searchField);
			sortOrder = ParameterExtractor.getIntParamValue(tcp, "SortOrder");
			TestLog.info("[GSASequncialSorting][init()] sortOrder : "+sortOrder);*/
			
			TestLog.info("[GSASequncialSorting][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog.info("[GSASequncialSorting][init()] Get globalSearchFilter");
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
			
			TestLog.info("[GSASequncialSorting][init()] Set input to globalSearchFilter");
			globalSearchFilter.setMaxResults(1000);
			globalSearchFilter.setRegionId(Astro5CSuite.REGIONID);
			globalSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
			globalSearchFilter.setClassificationId(Astro5CSuite.CLASSIFICATIONID);
			//globalSearchFilter.setLanguage(languageType,language);
			globalSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
			globalSearchFilter.setSearchString("J");
			globalSearchFilter.setTimeLimit(50000);

			TestLog.info("[GSASequncialSorting][init()] Create and set sortCriteria");
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(1);
			sortCriteria.setType(SortCriteria.SORT_TYPE_SPECIAL_SEQUENCE);
			
			TestLog.info("[GSASequncialSorting][init()] Get globalSearchProvider");
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter,sortCriteria, listener);
			status = true;

		} catch (Exception e) {
			TestLog.info("[GSASequncialSorting][init()] Exception :"+e.getMessage());
			status = false;
		}


		if (status) {
			try {
				TestLog.info("[GSASequncialSorting][init()] Start Search");
				globalSearchProvider.startSearch();

			} catch (GlobalSearchException e) {
				TestLog.info("[GSASequncialSorting][init()] Start Search failed. Exception : "+e.getMessage());
				status = false;
			}
		}

		
		if (status == true){
			TestLog.info("[GSASequncialSorting][init()] Start Stall");
			stall(Astro5CSuite.GSA_SEARCH_STALL_TIME);
		}
			
		TestLog.info("[GSASequncialSorting][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[GSASequncialSorting][execute()] Inside execute()");
		if (isResults) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase FAIl:");
			setResult(FAIL);
		}
		
		try {
			TestLog.info("[GSASequncialSorting][execute()] Dispose results");
			globalSearchProvider.dispose();
			TestLog.info("[GSASequncialSorting][execute()] Stall for dispose");
			stall(Astro5CSuite.GSA_SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("[GSASequncialSorting][execute()] Dispose failed. Exception : "+e.getMessage());
		}
		
		TestLog.info("[GSASequncialSorting][execute()] Exit from execute()");
	}

	public void unInit() {
		TestLog.info("[GSASequncialSorting][unInit()] Inside unInit()");
		
		globalSearchFilter = null;
		sortCriteria = null;
		globalSearchProvider = null;
		globalSearchManager = null;
		
		TestLog.info("[GSASequncialSorting][unInit()] Exit from unInit()");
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
		
		TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Inside printGlobalSearchResult()");
		if (sri != null) {
			TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Is Collapsed: " + sri.isCollapsed());
			TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Result Attributes: " + sri.getAttributes());
			TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Relevency Score: " + sri.getRelevancyScore());
			TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Content: " + sri.getContent());

			Content content = sri.getContent();
			
			if ((content != null) && (sri.isCollapsed() != true)) {
				TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Content Source: " + content.getSource());

				 if((content.getSource() == ContentSourceType.TYPE_VOD) || (content.getSource() == ContentSourceType.TYPE_PDL)){
					 					
					IPEvent ipEvent = (IPEvent) content;
					
					TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Name:  "+ ipEvent.getEventName());
					TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Rating: "+ ipEvent.getEventRating());
					TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Content: "+ ipEvent.getEventContent());
					TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Duration: "+ ipEvent.getEventDuration());
					TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Start Time: "+ ipEvent.getEventStartTime());

				}else {
					TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Source "+ content.getSource());
				}
			} else {
				TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Invalid Content "+ content +" or isCollapsed : "+sri.isCollapsed());
			}
		} else {
			TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Invalid SearchItem : "+ sri);
		}
	
		TestLog.info("[GSASequncialSorting][printGlobalSearchResult()] Exit from printGlobalSearchResult()");
	}
}