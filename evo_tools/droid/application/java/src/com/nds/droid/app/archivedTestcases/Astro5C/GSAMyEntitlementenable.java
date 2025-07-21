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

public class GSAMyEntitlementenable extends TestCase {

	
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
	private RetrievalConfig retrievalConfig;
	boolean isResults;
	boolean status;
	boolean isEnable = true;
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[GSAMyEntitlementenable][init()] Inside init()");
		tcp = param;
		
		try {
			
			TestLog.info("[GSAMyEntitlementenable][init()] Get inputs");
			//source = ParameterExtractor.getIntParamValue(tcp, "Source");
			//sortOrder = ParameterExtractor.getIntParamValue(tcp, "SortOrder");
			//sortType = ParameterExtractor.getIntParamValue(tcp, "SortType");
			
			TestLog.info("[GSAMyEntitlementenable][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog.info("[GSAMyEntitlementenable][init()] Get globalSearchFilter");
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
			
			TestLog.info("[GSAMyEntitlementenable][init()] Set input to globalSearchFilter");
			globalSearchFilter.setMaxResults(1000);
			globalSearchFilter.setRegionId(Astro5CSuite.REGIONID);
			globalSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
			globalSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
			globalSearchFilter.setClassificationId(Astro5CSuite.CLASSIFICATIONID);
			//globalSearchFilter.setSearchField(searchField);
			//globalSearchFilter.setLanguage(languageType,language);
			//globalSearchFilter.subscriptionEntitlement(isEnable);
			//globalSearchFilter.setSource(4);
			globalSearchFilter.setTimeLimit(50000);
			globalSearchFilter.setEntitlement(GlobalSearchFilter.ENABLE);
			
			TestLog.info("[GSAMyEntitlementenable][init()] Create and set sortCriteria");
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(1);
			sortCriteria.setType(1);
			
			TestLog.info("[GSAMyEntitlementenable][init()] Get globalSearchProvider");
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter,sortCriteria, listener);
			status = true;
			

		} catch (Exception e) {
			TestLog.info("[GSAMyEntitlementenable][init()] Exception :"+e.getMessage());
			status = false;
		}


		if (status) {
			try {
				TestLog.info("[GSAMyEntitlementenable][init()] Start Search");
				globalSearchProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog.info("[GSAMyEntitlementenable][init()] Start Search failed. Exception : "+e.getMessage());
				status = false;
			}
		}

		
		if (status == true){
			TestLog.info("[GSAMyEntitlementenable][init()] Start Stall");
			stall(searchStallTime);
		}
			
		TestLog.info("[GSAMyEntitlementenable][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[GSAMyEntitlementenable][execute()] Inside execute()");
		if (isResults) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase Fail:");
			setResult(FAIL);
		}
		
		try {
			TestLog.info("[GSAMyEntitlementenable][execute()] Dispose results");
			globalSearchProvider.dispose();
			TestLog.info("[GSAMyEntitlementenable][execute()] Stall for dispose");
			stall(searchStallTime);
		} catch (GlobalSearchException e) {
			TestLog.info("[GSAMyEntitlementenable][execute()] Dispose failed. Exception : "+e.getMessage());
		}
		
		TestLog.info("[GSAMyEntitlementenable][execute()] Exit from execute()");
	}

	public void unInit() {
		TestLog.info("[GSAMyEntitlementenable][unInit()] Inside unInit()");
		
		globalSearchFilter = null;
		sortCriteria = null;
		globalSearchProvider = null;
		globalSearchManager = null;
		
		TestLog.info("[GSAMyEntitlementenable][unInit()] Exit from unInit()");
	}



	public class GlobalSearchListenerImpl implements GlobalSearchListener{

		public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] callback");
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] Stall for close");
			stall(0);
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
			stall(0);
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Exit from onGlobalSearchError()");
		}

		public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] callback");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Stall for expand");
			stall(0);
		}

		public void onGlobalSearchRetrieval(
				GlobalSearchProvider globalSearchProvider, int status) {

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Status : "+status);
			
			try {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get globalSearchResultList");
				globalSearchResultList = globalSearchProvider.getSearchResultList();
				isResults = true;
			} catch (GlobalSearchException e) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get globalSearchResultList failed. Exception : "+e.getMessage());
				isResults = false;
			}

			if (isResults && globalSearchResultList != null) {
				
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Size : "+globalSearchResultList.size());
				for (int index = 0; index < globalSearchResultList.size(); index++) {
					
				
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get searchResultItem");
					searchResultItem = (SearchResultItem) globalSearchResultList.elementAt(index);
					
					printGlobalSearchResult(searchResultItem);
				
				}
			}
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Stall for Retrieval");
			stall(0);
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
		}

		public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,int status) {
			
			boolean isRetrievePage = false;
			int globalSeachPageRetrieveStall = 50000;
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
						retrievalConfig = new RetrievalConfig();
						retrievalConfig
								.setDirection(RetrievalDirection.FIRST_PAGE);

						globalSearchProvider.retrievePage(retrievalConfig);
						isRetrievePage = true;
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
					stall(globalSeachPageRetrieveStall);
				}
					
			}

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Exit from onGlobalSearchStart()");
		}

		
		public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,int status) {

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] callback");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Stall for stop");
			stall(0);
		}
	}
	
	public void printGlobalSearchResult(SearchResultItem sri){
		
		TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Inside printGlobalSearchResult()");
		if (sri != null) {
			TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Is Collapsed: " + sri.isCollapsed());
			TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Result Attributes: " + sri.getAttributes());
			TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Relevency Score: " + sri.getRelevancyScore());
			TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Content: " + sri.getContent());

			Content content = sri.getContent();
			
			if ((content != null) && (sri.isCollapsed() != true)) {
				TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Content Source: " + content.getSource());

				 if((content.getSource() == ContentSourceType.TYPE_VOD) || (content.getSource() == ContentSourceType.TYPE_PDL)){
					 					
					IPEvent ipEvent = (IPEvent) content;
					
					TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Name:  "+ ipEvent.getEventName());
					TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Rating: "+ ipEvent.getEventRating());
					TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Content: "+ ipEvent.getEventContent());
					TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Duration: "+ ipEvent.getEventDuration());
					TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Start Time: "+ ipEvent.getEventStartTime());

				}else {
					TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Source "+ content.getSource());
				}
			} else {
				TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Invalid Content "+ content +" or isCollapsed : "+sri.isCollapsed());
			}
		} else {
			TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Invalid SearchItem : "+ sri);
		}
	
		TestLog.info("[GSAMyEntitlementenable][printGlobalSearchResult()] Exit from printGlobalSearchResult()");
	}
}