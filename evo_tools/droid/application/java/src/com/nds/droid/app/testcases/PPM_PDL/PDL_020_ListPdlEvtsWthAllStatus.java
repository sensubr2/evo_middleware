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
 * 	 Project Name   	:	 PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 PDL_020_ListPdlEvtsWthAllStatus.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Dec 8, 2014           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_PDL;


import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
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
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.DownloadStatus;
import com.nds.epg.xtvsi.PDLEvent;


/**
 * List/Search PDL events with event status as per download manager
 * Prerequisite - PDL assets available(as per US10814) with different event status
 * steps: 1) perform search operation with required filter configuration to list PDL assets with different download status
 *			2) retrieve available results and results should be > 0
 *			
 */

public class PDL_020_ListPdlEvtsWthAllStatus extends TestCase implements
		GlobalSearchListener {

	private String mainClassName = "PDL_020_ListPdlEvtsWthAllStatus ";
	TimerManager timerManager;
	String title;
	private SearchResultItem gsResultsOne;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;	
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResult;
	private boolean searchComplete;
	private boolean nonZeroResultCount;
	private boolean retrievePage;
	private boolean printAssetDetails;
	private int retrievePageNo = 0;

	// configure the search filters
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");

		try {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		DVRFilter[] dvrFilterArray = new DVRFilter[1];		

		// set sort criteria
		sortCriteria = new SortCriteria(); 
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
				
		originFilters[0] = ContentOriginFilter.getContentOriginFilter(SourceType.PDL);		
		
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		// set DVR filters
		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
		dvrFilterArray[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK |
										ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK |
										ContentFilterConstants.EVENT_STATUS_STARTING_DOWNLOAD_MASK |
										ContentFilterConstants.EVENT_STATUS_STOPPING_DOWNLOAD_MASK |
										ContentFilterConstants.EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK);
		
		// set search filters
		gsFilter.setContentOriginFilters(originFilters);		
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);		
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(3000); // 3 sec configured for search results to be available 
		gsFilter.setMaxResults(10);
		gsFilter.setThreshold(5);
		gsFilter.setDVRFilters(dvrFilterArray);
		
		gsManger = GlobalSearchManager.getInstance();
		gsProvider = gsManger.getGlobalSearchProvider(gsFilter, sortCriteria, this);
		}catch(Exception e){
			TestLog.info(mainClassName + " [execute] Exception: " + e.getMessage() );
			e.printStackTrace();
		}
		return true;
	}

	// initiate search start
	public void execute() {

		TestLog.info(mainClassName + " [execute] Entry");

		try {			
			TestLog.info(mainClassName + "execute() startSearch called");
			gsProvider.startSearch();
			TestLog.info(mainClassName
					+ " execute() startSearch : wait for notification");
				stall(3000); // 3 sec delay
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
					+ " execute() GlobalSearchException while starting search "
					+ e.getMessageId());
			e.printStackTrace();
			} catch (Exception E) {
				TestLog.info(mainClassName
					+ " execute()Exception while startSearch "
					+ E.getMessage());
			} 
	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");

		/* 
		 * validation: 	1) Search should be complete
		 * 				2) Search retrieval should have > 0 results(assuming required results are available)
		 * 				3) Retrieve page should be success
		 * 				4) printAssetDetails should be true (valid data should be retrieved) 
		 */
		TestLog.info(mainClassName + " [unInit] searchComplete: "
				+ searchComplete);
		TestLog.info(mainClassName + " [unInit] nonZeroResultCount: "
				+ nonZeroResultCount);
		TestLog.info(mainClassName + " [unInit] retrievePage: "
				+ retrievePage);
		TestLog.info(mainClassName + " [unInit] printAssetDetails: " + printAssetDetails);
		
		if ((retrievePage == true) && (searchComplete == true) && (nonZeroResultCount == true) && (printAssetDetails == true)) {
			TestLog.info(mainClassName + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

		if (gsProvider != null) {

			try {
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName + " [unInit] GlobalSearchException"
						+ e.getMessageId());
			}
		}
		
		System.gc();
		TestLog.info(mainClassName + " [unInit] Exit");

	}

	// GSA methods
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchClose");
		TestLog.info(mainClassName + "onGlobalSearchClose ");

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchError");
		TestLog.info(mainClassName + "onGlobalSearchError ");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchExpand");
		TestLog.info(mainClassName + "onGlobalSearchExpand ");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		//PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchRetrieval");
		
		TestLog.info(mainClassName + "onGlobalSearchRetrieval, status " + status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + "GlobalSearchException : getSearchResultList"
					+ e.getMessageId());
		}
		if ((gsResult != null) && (gsResult.size() > 0)) {
			TestLog.info(mainClassName + " Global search result " + gsResult.size());
			TestLog.info(mainClassName + "onGlobalSearchRetrieval: search results of page no: " + retrievePageNo);
			
			retrievePage = true;
			TestLog.info(mainClassName + "printSearchResult: called ");
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				//TestLog.info(mainClassName + "CurrentIndex: " + gsResult.getCurrentIndex());

				printSearchResult(gsResultsOne, retrievePageNo);
				
				//sourceOfResults = gsResultsOne.getContent().getSource();
				//TestLog.info(mainClassName + " sourceOfResults " + sourceOfResults);				
			}
			/*
			RetrievalConfig retrievalConfig = new RetrievalConfig();
			retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
			retrievalConfig.setSize(PPMContantFields.PAGE_SIZE);
			try {
				globalSearchProvider
					.retrievePage(retrievalConfig);
			} catch (IllegalArgumentException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			} catch (GlobalSearchException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			}
			stall(PPMContantFields.GSA_WIATING_TIME);
			*/
			//retrievePage = true;			
		}		
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStart");
		TestLog.info(mainClassName + "onGlobalSearchStart " + "status " + status);

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(mainClassName + "onGlobalSearchStart: Search COMPLETED");
			searchComplete = true;
			
			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(mainClassName + "onGlobalSearchStart: globalSearchProvider, totalResultCount: " + totalResultCount);
				
				if(totalResultCount > 0) {
					nonZeroResultCount = true;
					
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PPMContantFields.PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
					retrievePageNo++;
					
					globalSearchProvider
						.retrievePage(retrievalConfig);
					stall(3000); // 3 sec delay
				} else {
					TestLog.info(mainClassName + "onGlobalSearchStart: globalSearchProvider, ZERO result count " + totalResultCount);
					stall(0);
				}
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName + "onGlobalSearchStart: GlobalSearchException : while getResultCount/retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			}catch (IllegalArgumentException e) {
				TestLog.info(mainClassName + "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
						+ e.getMessage());
			} 
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStop");
		TestLog.info(mainClassName + "onGlobalSearchStop ");
	}

	public void printSearchResult(SearchResultItem gsResult, int retrievePageNo){

		//TestLog.info(mainClassName + "printSearchResult: start ");
				
		if (gsResult != null) {
			
			Content content = gsResult.getContent();
			if (content != null) {
				//TestLog.info(mainClassName + "printSearchResult" + "Content Source: " + content.getSource());
				
				switch (content.getSource()) {

				case ContentSourceType.TYPE_DOWNLOADED:
					try{
						PDLEvent pdlEvent = (PDLEvent) content;
						
						TestLog.info(" ");
						TestLog.info(mainClassName + "Asset SourceType : "
								+ pdlEvent.getSource());
						
						/**
						 * assets with event download status DOWNLOADING, STARTING_DOWNLOAD and SUSPENDED
						 */
						if ((DownloadStatus.DOWNLOADING == pdlEvent
								.getEventDownloadStatus()) ||
								(DownloadStatus.STARTING_DOWNLOAD == pdlEvent
										.getEventDownloadStatus()) ||
										(DownloadStatus.SUSPENDED == pdlEvent
												.getEventDownloadStatus())) {
							TestLog.info(mainClassName
									+ "Asset DownloadStatus : "
									+ pdlEvent.getEventDownloadStatus());

							if (null != ((PDLEvent) pdlEvent).getName()) {
								TestLog.info(mainClassName + "Asset Title : "
										+ ((PDLEvent) pdlEvent).getName());

								if (0 != pdlEvent.getEventDuration()) {
									TestLog.info(mainClassName
											+ "Asset Duration : "
											+ pdlEvent.getEventDuration());

									if (0 != pdlEvent.getEventStartTime()) {
										TestLog.info(mainClassName
												+ "Asset StartTime : "
												+ pdlEvent.getEventStartTime());

										if ((false == pdlEvent
												.getEventViewedStatus())
												|| (true == pdlEvent
														.getEventViewedStatus())) {
											TestLog
													.info(mainClassName
															+ "Asset ViewedStatus: "
															+ pdlEvent
																	.getEventViewedStatus());

											if ((DiskStoreType.NON_RESIDENT == pdlEvent.getEventDiskStoreType())
													|| (DiskStoreType.RESIDENT == pdlEvent.getEventDiskStoreType())) {
												TestLog
														.info(mainClassName
																+ "Asset Locked		: "
																+ pdlEvent
																		.getEventDiskStoreType());
												
												printAssetDetails = true;
											}
										}
									}
								}
							}
						}						
						TestLog.info(" ");
						
					}catch(Exception e){
						TestLog.info(mainClassName + "printSearchResult " + "execption while printing results "
								+ e.getMessage());
						e.printStackTrace();
					}
					break;					

				default:
					TestLog.info(mainClassName + "printSearchResult " + "Invalid content source type: " + content.getSource());
					break;
				}
			}				
		} else {
			TestLog.info(mainClassName + "printSearchResult " + "NULL SearchResultItem ");
		}
	}

}