/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDLLite_001_PerformSearchToListPdlAssets.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite_PDL;


import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.IPEvent;

/**
 * Title: Test to perform basic search operation from VOD, get the search results 
 * (store IPEvent info in global structure to be used in further tests)
 *		
 * validation: 1) Search should be complete 2) Search retrieval should
 * have > 0 results 3) Retrieve
 * page should be success  
 *
 */

public class PDLLite_001_PerformSearchToListPdlAssets extends TestCase implements GlobalSearchListener {

	private String TN = "PDLLite_001_PerformSearchToListPdlAssets, ";
	
	private boolean initFlag = false;
	public static final int MAX_RESULTS = 100;
	private static final int PAGE_SIZE = 50;

	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResult;
	
	
	private boolean searchComplete;
	private boolean nonZeroResultCount;
	private boolean retrievePage;

	public static IPEvent globalPdlIPEvent[] = null;
	public static boolean gsaResultsAvailable = false;

	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(TN + "init start");

		TestLog.info(TN + "init pdlliteSetupReady: " + PDLLite_PDLSuite.pdlliteSetupReady);
		if(PDLLite_PDLSuite.pdlliteSetupReady) {
			globalPdlIPEvent = new IPEvent[MAX_RESULTS];
			configSearchFiltersAndCreateSession();
				
			initFlag = true;
		}else {
			TestLog.info(TN + "init pdlliteSetupReady not ready in PDLLite_PDLSuite file, can't go further :( :(");
		}		
		
		TestLog.info(TN + "init end");
		
		return initFlag;
	}


	public void execute() {
		TestLog.info(TN + "execute start");
		
		try {
			TestLog.info(TN + "startSearch called");
			gsProvider.startSearch();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "execute" + ", GlobalSearchException while startSearch: "
					+ e.getMessageId() + "e.getMessage: " + e.getMessage());
			e.printStackTrace();

		}
	
		stall(PDLLite_PDLSuite.WAIT_TIME_6_SEC);
		
		TestLog.info(TN + "execute end");		
	}

	public void unInit() {

		TestLog.info(TN + "unInit Entry");

		if (gsProvider != null) {

			try {
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(TN + "unInit GlobalSearchException"
						+ e.getMessageId());
			}
		}
		
		/*
		 * validation: 1) Search should be complete 2) Search retrieval should
		 * have > 0 results 3) Retrieve
		 * page should be success  
		 */
		TestLog.info(TN + "unInit searchComplete: "
				+ searchComplete);
		TestLog.info(TN + "unInit nonZeroResultCount: "
				+ nonZeroResultCount);
		TestLog.info(TN + "unInit retrievePage: " + retrievePage);

		if ((retrievePage == true) && (searchComplete == true)
				&& (nonZeroResultCount == true)) {
			gsaResultsAvailable = true; // is used in further tests
			TestLog.info(TN + "gsaResultsAvailable: " + gsaResultsAvailable);
			TestLog.info(TN + "unInit Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "unInit Test case FAIL");
			setResult(FAIL);
		}

		System.gc();
		TestLog.info(TN + "unInit end");
	}
	
	
	private void configSearchFiltersAndCreateSession(){
		TestLog.info(TN + "configSearchFiltersAndCreateSession start");
		int filterType;
		
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
			int[] origins = new int[1];

			// set sort criteria
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(PDLLite_PDLSuite.sortOrder);
			sortCriteria.setType(PDLLite_PDLSuite.sort);

			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.VOD);
			origins[0] = ContentOriginType.REMOTE_NETWORK;
			originFilters[0].setOrigin(origins);

			// set search filters
			gsFilter.setContentOriginFilters(originFilters);

			filterType = SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL | SearchFilter.RESULT_ELEMENT_TYPE_GROUP;
			gsFilter.setResultElementType(filterType);
			
			gsFilter.setSource(SourceType.ALL);
			gsFilter.setSearchLanguage("eng");
			gsFilter.setRegionId(PDLLite_PDLSuite.regionID);
			gsFilter.setCatalogueId(PDLLite_PDLSuite.catalogueID);
			gsFilter.setClassificationId(PDLLite_PDLSuite.classificationID);			
			gsFilter.setTimeLimit(PDLLite_PDLSuite.WAIT_TIME_3_SEC);
			gsFilter.setMaxResults(MAX_RESULTS);
			gsFilter.setThreshold(5);

			gsManger = GlobalSearchManager.getInstance();

			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);		
		
		} catch (IllegalArgumentException e) {
			TestLog.info(TN + "configSearchFiltersAndCreateSession IllegalArgumentException on getGlobalSearchProvider: "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		TestLog.info(TN + "configSearchFiltersAndCreateSession end");
	}

	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchClose start");
		
	}

	
	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchError start"+status);
		
	}

	
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchExpand start");
		
	}

	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResultsOne;
		
		TestLog.info(TN + "onGlobalSearchRetrieval start" + ", status: " + status);
		
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException : getSearchResultList"
					+ e.getMessageId());
		}
		TestLog.info(TN + "onGlobalSearchRetrieval, gsResult.size: "
				+ gsResult.size());
		if ((gsResult != null) && (gsResult.size() > 0)) {

			retrievePage = true;				

			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);				
				
				if(gsResultsOne != null) {					
					Content content = gsResultsOne.getContent();

					if (content != null) {
						TestLog.info(TN + "onGlobalSearchRetrieval" +
						" Content Source: " + content.getSource());

						switch (content.getSource()) {

							case ContentSourceType.TYPE_VOD:
								TestLog.info(TN + "onGlobalSearchRetrieval" +
										"ContentSourceType.TYPE_VOD");
								try {									
									IPEvent event = (IPEvent) content;
									globalPdlIPEvent[i] = event;				
	
									TestLog.info(" ");
	
									if (null != event.getEventName()) {				
										
										TestLog.info(TN + "event  index: " + i + " Name: " + event.getEventName());
										TestLog.info(TN + "global index: " + i + " Name: " + globalPdlIPEvent[i].getEventName());
										TestLog.info(TN + "eventt Duration : "
												+ (event.getEventDuration()/(60 * 1000)) + " mins");				
									}
									TestLog.info(" ");
								} catch (Exception e) {
									TestLog.info(TN + "onGlobalSearchRetrieval "
											+ "execption onGlobalSearchRetrieval "
											+ e.getMessage());
									e.printStackTrace();	
								}
								break;
	
							default:
								TestLog.info(TN + "onGlobalSearchRetrieval "
										+ "Invalid content source type: "
										+ content.getSource());
								break;
						}
					}
				}else {
					TestLog.info(TN + "onGlobalSearchRetrieval "
							+ "NULL gsResultsOne ");
				}
				
			}
			stall(PDLLite_PDLSuite.WAIT_TIME_0_SEC);
		}
	}


	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStart start" + ", status: " + status);
		
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN					
					+ "onGlobalSearchStart: Search COMPLETED");
			searchComplete = true;

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info(TN
								+ "onGlobalSearchStart: totalResultCount: "
								+ totalResultCount);

				if (totalResultCount > 0) {
					nonZeroResultCount = true;

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);
					
				} else {
					TestLog
							.info(TN
									+ "onGlobalSearchStart: ZERO result count "
									+ totalResultCount);					
				}
			
			} catch (GlobalSearchException e) {
				TestLog
						.info(TN
								+ "onGlobalSearchStart: GlobalSearchException : while getResultCount or retrievePage "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog
						.info(TN
								+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
								+ e.getMessage());
				e.printStackTrace();
			}
		}
	}

	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStop start");
		
	}
}
