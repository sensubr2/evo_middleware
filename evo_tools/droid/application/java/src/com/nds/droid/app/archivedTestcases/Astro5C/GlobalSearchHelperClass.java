package com.nds.droid.app.testcases.Astro5C;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.xtvsi.IPEvent;

public class GlobalSearchHelperClass {

	TestCaseParam tcp;
	
	GlobalSearchFilter globalSearchFilter = null;
	GlobalSearchProvider globalSearchProvider = null;
	GlobalSearchManager globalSearchManager = null;
	GlobalSearchResultList globalSearchResultList = null;
	SearchResultItem searchResultItem = null;
	
	
	SortCriteria sortCriteria = null;
	
	String searchString;
	String language;
	
	int languageType;
	int source;
	int searchField;
	int sourceOfResults;
	int sortOrder;
	int sortType;
	
	int PAGE_SIZE = 10;

	
	
	
	
	
	public GlobalSearchProvider getGlobalSearchProvider(TestCaseParam tcp, GlobalSearchListener listener){
				
		try {
			
			TestLog
					.info("[GlobalSearchHelperClass][startGlobalSearch()] ");
			getInputs(tcp);
			
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog
					.info("[GlobalSearchHelperClass][startGlobalSearch()] Configuring Global Search Filter");
			configureGlobalSearchFilter();
			
			TestLog
					.info("[GlobalSearchHelperClass][startGlobalSearch()] Configuring Sort Criteria");
			configureSortCriteria();
			
			TestLog.info("[GlobalSearchHelperClass][startGlobalSearch()] Get globalSearchProvider");
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter,sortCriteria, listener);
			
			
		} catch (Exception e) {
			TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Exception :"+e.getMessage());
		}
		
		
		return globalSearchProvider;
		
		
	}
	
	
	public void disposeGlobalSearchProvider(GlobalSearchProvider globalSearchProvider){
		
		if(globalSearchProvider != null){
			
			try {
				TestLog.info("[GlobalSearchHelperClass][disposeGlobalSearchProvider()] Dispose results");
				globalSearchProvider.dispose();
				TestLog.info("[GlobalSearchHelperClass][disposeGlobalSearchProvider()] Stall for dispose");
			} catch (GlobalSearchException e) {
				TestLog.info("[GlobalSearchHelperClass][disposeGlobalSearchProvider()] Dispose failed. Exception : "+e.getMessage());
			}
			
		} else {
			TestLog
					.info("[GlobalSearchHelperClass][disposeGlobalSearchProvider()] Invalid GlobalSearchProvider : "+globalSearchProvider);
		}
			
	}
	
	
	public void getInputs(TestCaseParam tcp){
		
		TestLog
				.info("[GlobalSearchHelperClass][getInputs()] Inside getInputs()");		
		if(tcp != null){
			
			try {
				
				TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Get inputs");
				searchString = ParameterExtractor.getStringParamValue(tcp,"SearchString");
				language = ParameterExtractor.getStringParamValue(tcp,"Language");
				languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
				searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
				sortOrder = ParameterExtractor.getIntParamValue(tcp, "SortOrder");
				sortType = ParameterExtractor.getIntParamValue(tcp, "SortType");
				
				
			} catch (IllegalArgumentException e) {
				
				TestLog
						.info("[GlobalSearchHelperClass][getInputs()] Getting inputs failed. IllegalArgumentException : "+e.getMessage());
				
			}
		
		}  else {
			TestLog
					.info("[GlobalSearchHelperClass][getGlobalSearchProvide()] Invalid TestCaseParam : "+tcp);
		}
		
		TestLog
				.info("[GlobalSearchHelperClass][getInputs()] Exit from getInputs()");
	}
	
	
	public void configureGlobalSearchFilter(){
		TestLog
				.info("[GlobalSearchHelperClass][configGlobalSearchFilter()] Inside configGlobalSearchFilter()");
		
		TestLog.info("[GlobalSearchHelperClass][configGlobalSearchFilter()] Get globalSearchFilter");
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
		
		TestLog.info("[GlobalSearchHelperClass][configGlobalSearchFilter()] Set input to globalSearchFilter");
		globalSearchFilter.setMaxResults(Astro5CSuite.GSA_MAX_RESULTS);
		globalSearchFilter.setRegionId(Astro5CSuite.REGIONID);
		globalSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
		globalSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
		globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setLanguage(languageType,language);
		globalSearchFilter.setSearchString(searchString);
		globalSearchFilter.setTimeLimit(Astro5CSuite.GSA_TIME_LIMIT);
		
		TestLog
				.info("[GlobalSearchHelperClass][configGlobalSearchFilter()] Exit from configGlobalSearchFilter()");
	}
	
	
	public void configureSortCriteria(){
		
		TestLog
				.info("[GlobalSearchHelperClass][configureSortCriteria()] Inside configureSortCriteria()");
		
		TestLog.info("[GlobalSearchHelperClass][configureSortCriteria()] Create and set sortCriteria");
		sortCriteria = new SortCriteria();
		
		try {
			
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);
			
		} catch (IllegalArgumentException e) {
			TestLog
					.info("[GlobalSearchHelperClass][configureSortCriteria()] Configuring SortCriteria failed. IllegalArgumentException : "+e.getMessage());
		}
		
		
		
		TestLog
				.info("[GlobalSearchHelperClass][configureSortCriteria()] Exit from configureSortCriteria()");
	}
	
	
	public GlobalSearchResultList getSearchResultList(){
		
		return globalSearchResultList;
		
		
	}
	
	
	public SearchResultItem getSearchResultItem(GlobalSearchResultList globalSearchResultList,int index){
		
		SearchResultItem resultItem = null;
		
		if( (globalSearchResultList != null) && (globalSearchResultList.size() > 0) && (globalSearchResultList.size() > index) ){
			resultItem = (SearchResultItem) globalSearchResultList.elementAt(index);
		}
		
		return resultItem;
		
	}
	
	
	public Locator getLocatorFromSearchResultItem(GlobalSearchResultList globalSearchResultList,int index){
		Locator l = null;
		
		SearchResultItem resultItem =getSearchResultItem(globalSearchResultList,index);
		
		Content content = resultItem.getContent();
		
		if((content.getSource() == ContentSourceType.TYPE_VOD)||(content.getSource() == ContentSourceType.TYPE_PDL)){
			
			IPEvent ipEvent = (IPEvent) content;
			
			l = ipEvent.getEventLocator();
			
		}
		
		return l;
			
	}
	
	public boolean retrievalPage(GlobalSearchProvider globalSearchProvider, int retrievalDirection) {
		
		boolean retrieveInitiated = false;

		TestLog.info("[GlobalSearchHelperClass][retrievalPage()] RetrievalDirection : "+retrievalDirection);
		

		if (globalSearchProvider != null) {
			try {
				RetrievalConfig retrievalConfig = new RetrievalConfig();

				retrievalConfig.setDirection(retrievalDirection);

				retrievalConfig.setSize(PAGE_SIZE);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
				
				TestLog.info("[GlobalSearchHelperClass][retrievalPage()] Retrieve Success : "+retrieveInitiated);
				
			} catch (GlobalSearchException e) {
				TestLog
						.info("[GlobalSearchHelperClass][retrievalPage()] GlobalSearchException : While retrive page   "+ e.getMessageId());
			}
		} else {
			TestLog
					.info("[GlobalSearchHelperClass][retrievalPage()] Globlas search provider is null");
		}

		return retrieveInitiated;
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
	
	public void printGlobalSearchError(int status){
		
		TestLog
				.info("[GlobalSearchHelperClass][printGlobalSearchError()] Inside printGlobalSearchError()");
		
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
		
		TestLog
				.info("[GlobalSearchHelperClass][printGlobalSearchError()] Exit from printGlobalSearchError()");
		
	}
}