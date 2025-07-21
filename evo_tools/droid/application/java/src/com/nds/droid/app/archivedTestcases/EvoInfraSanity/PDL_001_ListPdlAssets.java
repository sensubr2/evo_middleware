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
 * 	 File Name			:	 PDL_001_ListPdlAssets.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EvoInfraSanity;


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

public class PDL_001_ListPdlAssets extends TestCase implements GlobalSearchListener {

	private String TN = "PDL_001_ListPdlAssets, ";	
	
	public static final int MAX_RESULTS = 100;
	private static final int PAGE_SIZE = 50;

	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;	
	
	private boolean searchCompleteSuccess = false;
	private boolean nonZeroResultCountSuccess = false;
	private boolean retrievePageSuccess = false;
	private boolean searchStopSuccess = false;
	private boolean searchDisposeSuccess = false;
	private int gsTotalResultCount = 0;


	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = true;
		TestLog.info(TN + "init, start, pdlliteSetupReady = " + EvoInfraSanitySuite.pdlliteSetupReady);
		
		if(EvoInfraSanitySuite.pdlliteSetupReady) {		
			TestLog.info(TN + "init, pdlliteSetupReady ready");
		}else {
			TestLog.info(TN + "init, pdlliteSetupReady not ready, can't go further :( :(");
		}		
		
		TestLog.info(TN + "init, end, status = " + status);
		stall(EvoInfraConstantFields.WAIT_TIME_3_SEC);
		return status;
	}

	public void execute() {
		TestLog.info(TN + "execute, start");		
		performSearch();
		stall(EvoInfraConstantFields.WAIT_TIME_10_SEC);
		TestLog.info(TN + "execute, end");		
	}

	public void unInit() {
		TestLog.info(TN + "unInit, Entry");		
		validation();
		cleanup();
		TestLog.info(TN + "unInit, end");
	}

	private void performSearch(){
		TestLog.info(TN + "performSearch, start");
		
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
			int[] origins = new int[1];

			// set origin filters
			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.VOD);
			origins[0] = ContentOriginType.REMOTE_NETWORK;
			originFilters[0].setOrigin(origins);

			// set search filters
			gsFilter.setContentOriginFilters(originFilters);			
			gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL | SearchFilter.RESULT_ELEMENT_TYPE_GROUP);			
			gsFilter.setSource(SourceType.ALL);
			gsFilter.setSearchLanguage("eng");
			gsFilter.setRegionId(EvoInfraSanitySuite.regionID);
			gsFilter.setCatalogueId(EvoInfraSanitySuite.catalogueID);
			gsFilter.setClassificationId(EvoInfraSanitySuite.classificationID);			
			gsFilter.setTimeLimit(EvoInfraConstantFields.WAIT_TIME_3_SEC);
			gsFilter.setMaxResults(MAX_RESULTS);
			gsFilter.setThreshold(MAX_RESULTS);

			// set sort criteria
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_SORT_TITLE);
			
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);		
		
			try {
				TestLog.info(TN + "performSearch, startSearch called");
				gsProvider.startSearch();
				
				// 6 sec wait time to get search callbacks
				stall(EvoInfraConstantFields.WAIT_TIME_6_SEC);
			} catch (GlobalSearchException e) {
				TestLog.info(TN
						+ "performSearch, GlobalSearchException while startSearch = "
						+ e.getMessageId() + "e.getMessage: " + e.getMessage());
				e.printStackTrace();
			}			

		} catch (IllegalArgumentException e) {
			TestLog.info(TN + "performSearch, IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		TestLog.info(TN + "performSearch, end");
	}

	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchClose, start, status = " + status);		
		
		if(status == SearchStatus.DISPOSE_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchClose, Search DISPOSE_SUCCESS");
			searchDisposeSuccess = true;
		}
		
		TestLog.info(TN + "onGlobalSearchClose, end");
	}

	
	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchError, start, status = " + status);		
	}

	
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchExpand, start, status = " + status);		
	}

	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;
		
		TestLog.info(TN + "onGlobalSearchRetrieval, start, status = " + status);
		
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException getSearchResultList, id = "
					+ e.getMessageId());
		}
		TestLog.info(TN + "onGlobalSearchRetrieval, gsResultList.size = "
				+ gsResultList.size());
		if ((gsResultList != null) && (gsResultList.size() > 0)) {

			retrievePageSuccess = true;				

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);				
				
				if(gsResult != null) {					
					Content content = gsResult.getContent();

					if (content != null) {
						// enable below log on failure to debug
						//TestLog.info(TN + "onGlobalSearchRetrieval, Content Source = " + content.getSource());

						switch (content.getSource()) {

							case ContentSourceType.TYPE_VOD:
								// enable below log on failure to debug
								//TestLog.info(TN + "onGlobalSearchRetrieval, ContentSourceType.TYPE_VOD");
								try {									
									IPEvent event = (IPEvent) content;									
									if (null != event.getEventName()) {												
										TestLog.info(TN + "onGlobalSearchRetrieval, asset name[" + i + "] = " + event.getEventName());
									}	
								} catch (Exception e) {
									TestLog.info(TN + "onGlobalSearchRetrieval, execption onGlobalSearchRetrieval "
											+ e.getMessage());
									e.printStackTrace();	
								}
								break;
	
							default:
								TestLog.info(TN + "onGlobalSearchRetrieval, default case");
								break;
						}
					}
				}else {
					TestLog.info(TN + "onGlobalSearchRetrieval, NULL gsResult");
				}				
			}
		}
		
		try {
			TestLog.info(TN + "onGlobalSearchRetrieval, gsProvider.stopSearch called");
			gsProvider.stopSearch();					
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException for gsProvider.stopSearch = "
					+ e.getMessage());
			e.printStackTrace();
		}
	}


	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStart start, status = " + status);		

		if(status == SearchStatus.INITIATED) {
			TestLog.info(TN + "onGlobalSearchStart, Search INITIATED");
		}
		
		if(status == SearchStatus.IN_PROGRESS) {
			TestLog.info(TN + "onGlobalSearchStart, Search IN_PROGRESS");
		}
		
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN					
					+ "onGlobalSearchStart, Search COMPLETED");
			searchCompleteSuccess = true;

			try {
				gsTotalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(TN
								+ "onGlobalSearchStart, gsTotalResultCount = "
								+ gsTotalResultCount);

				if (gsTotalResultCount > 0) {
					nonZeroResultCountSuccess = true;

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);					
				} else {
					TestLog.info(TN
									+ "onGlobalSearchStart, ZERO result count");
					
					// stop incase result = 0
					try {
						TestLog.info(TN + "onGlobalSearchRetrieval, gsProvider.stopSearch called");
						gsProvider.stopSearch();					
					} catch (GlobalSearchException e) {
						TestLog.info(TN
								+ "onGlobalSearchRetrieval, GlobalSearchException for gsProvider.stopSearch = "
								+ e.getMessage());
						e.printStackTrace();
					}
				}			
			} catch (GlobalSearchException e) {
				TestLog.info(TN
								+ "onGlobalSearchStart, GlobalSearchException : while gsTotalResultCount or retrievePage "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog.info(TN
								+ "onGlobalSearchStart, IllegalArgumentException : while retrievePage "
								+ e.getMessage());
				e.printStackTrace();
			}
		}
	}

	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStop, start status = " + status);
		
		if(status == SearchStatus.STOP_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchStop, Search STOP_SUCCESS");
			searchStopSuccess = true;
		}
		
		if(status == SearchStatus.STOP_FAILED) {
			TestLog.info(TN + "onGlobalSearchStop, Search STOP_FAILED");
		}
		
		try {
			TestLog.info(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();					
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		TestLog.info(TN + "onGlobalSearchStop, end");		
	}

	private void validation(){
		TestLog.info(TN + "validation, start");
		
		TestLog.info(TN + "validation, searchCompleteSuccess = "
				+ searchCompleteSuccess);
		TestLog.info(TN + "validation, nonZeroResultCountSuccess = "
				+ nonZeroResultCountSuccess);
		TestLog.info(TN + "validation, gsTotalResultCount = "
				+ gsTotalResultCount);
		TestLog.info(TN + "validation, retrievePageSuccess = "
				+ retrievePageSuccess);
		TestLog.info(TN + "validation, searchStopSuccess = "
				+ searchStopSuccess);
		TestLog.info(TN + "validation, searchDisposeSuccess = "
				+ searchDisposeSuccess);

		if ((searchCompleteSuccess == true) && 
				(nonZeroResultCountSuccess == true)	&& 
				(gsTotalResultCount > 0) &&
				(retrievePageSuccess == true) && 
				(searchStopSuccess == true) &&
				(searchDisposeSuccess == true)) {			
			TestLog.info(TN + "validation, Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}

		TestLog.info(TN + "validation, end");
	}
	
	private void cleanup(){
		TestLog.info(TN + "cleanup, start");		

		if (gsProvider != null) {
			try {
				TestLog.info(TN + "cleanup, gsProvider.dispose called");
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(TN + "cleanup, GlobalSearchException"
						+ e.getMessageId());
			}
		}
		
		gsFilter = null;
		sortCriteria = null;
		gsManger = null;
		gsProvider = null;
		gsResultList = null;	
		
		System.gc();
		
		TestLog.info(TN + "cleanup, end");		
	}
}
