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
 * 	 Project Name   	:	 EVOINFRA       
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDL_SortDLoadContentInDescOrderInAlphabatical.java            
 * 	 Author				:	 ajayk                  
 * 	 Date				:	 Oct 10
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PDL;

import java.io.IOException;

import com.nds.epg.droid.DroidConfig;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.xtvsi.PDLEvent;

/**
 * Dependent test case :- PDL_BookAndDownLoadMultipleAsset
 * 
 * List/Search PDL events with event status as Downloaded Prerequisite - PDL
 * Downloaded assets available in previous test case steps: 1) perform search
 * operation with required filter configuration to list PDL downloaded assets 2)
 * retrieve available results and results should be equal to 6 3)set the sort
 * criteria as descending and filter it according to alphabatical order 4)if
 * each index asset name is same pass the test case else fail the test case
 * 
 */

public class PDL_SortDLoadContentInDescOrderInAlphabatical extends TestCase
		implements GlobalSearchListener {

	private String TN = " PDL_SortDLoadContentInDescOrderInAlphabatical ";
	private static final int MAX_ASSET_LIST = 6;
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
	private int compareByIndex;
	private boolean eventNameMatched;
	public String[] sortOrderdescendingAlphbeticel = new String[MAX_ASSET_LIST];
	private boolean eventNameDidnotMatched;

	// configure the search filters
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(TN + " [init] Entry");
		try {
			DroidConfig droidCfg = new DroidConfig();
			TestLog.info(TN + "readDroidCfgParam start");
			try {
				// since we know the order of the assets so these assets will be
				// used for validation
				droidCfg.openDroidCfgFile();
				sortOrderdescendingAlphbeticel[0] = droidCfg.getString("COMMON",
						"FREE_DOWNLOADABLE_ASSET_1");
				sortOrderdescendingAlphbeticel[1] = droidCfg.getString("COMMON",
						"FREE_DOWNLOADABLE_ASSET_4");
				sortOrderdescendingAlphbeticel[2] = droidCfg.getString("COMMON",
						"FREE_DOWNLOADABLE_ASSET_2");
				sortOrderdescendingAlphbeticel[3] = droidCfg.getString("COMMON",
						"CONTENT_GONE_ASSET");
				sortOrderdescendingAlphbeticel[4] = droidCfg.getString("COMMON",
						"INVALID_URL_ASSET");
				sortOrderdescendingAlphbeticel[5] = droidCfg.getString("COMMON",
						"FREE_DOWNLOADABLE_ASSET_3");
				droidCfg.closeFile();
			} catch (IOException e) {
				TestLog.info(TN
						+ "readDroidCfgParam IOException while openDroidCfgFile or closeFile call "
						+ e.getMessage());
				e.printStackTrace();
			}

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
			int[] origins = new int[1];
			DVRFilter[] dvrFilterArray = new DVRFilter[1];

			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.RECORDED);
			origins[0] = ContentOriginType.LOCAL;
			originFilters[0].setOrigin(origins);
			dvrFilterArray[0] = DVRFilter.getDVRFilter();
			dvrFilterArray[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
			dvrFilterArray[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK);

			dvrFilterArray[0]
					.setClassificationType(ContentFilterConstants.CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR);
			// set search filters
			gsFilter.setContentOriginFilters(originFilters);

			gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
			gsFilter.setSource(SourceType.ALL);
			gsFilter.setSearchLanguage("eng");
			gsFilter.setTimeLimit(3000); // 3 sec configured for search results
			gsFilter.setMaxResults(7);
			gsFilter.setDVRFilters(dvrFilterArray);

			// set sort criteria
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			stall(3000);
			TestLog.info(TN + "init end");
		} catch (Exception e) {
			TestLog.info(TN + "init Exception: " + e.getMessage());
			e.printStackTrace();
		}
		return true;
	}

	// initiate search start
	public void execute() {

		TestLog.info(TN + " [execute] Entry");

		try {
			TestLog.info(TN + "execute() startSearch called");
			gsProvider.startSearch();
			TestLog.info(TN + " execute() startSearch : wait for notification");
			stall(4000); // 4 sec delay
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ " Exception in execute GlobalSearchException while starting search "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception E) {
			TestLog.info(TN + " execute()Exception while startSearch "
					+ E.getMessage());
		}
	}

	public void unInit() {

		TestLog.info(TN + " [unInit] Entry");

		/*
		 * validation: 1) Search should be complete 2) Search retrieval should
		 * have > 0 results(assuming required results are available) 3) Retrieve
		 * page should be success 4) eventNameMatched should be true (valid data
		 * should be retrieved)
		 */
		TestLog.info(TN + " [unInit] searchComplete: " + searchComplete);
		TestLog.info(TN + " [unInit] eventNameMatched: " + eventNameMatched);
		TestLog.info(TN + " [unInit] eventNameDidnotMatched: "
				+ eventNameDidnotMatched);
		TestLog.info(TN + " [unInit] nonZeroResultCount: " + nonZeroResultCount);
		TestLog.info(TN + " [unInit] retrievePage: " + retrievePage);
		TestLog.info(TN + " [unInit] printAssetDetails: " + printAssetDetails);

		if ((retrievePage == true) && (searchComplete == true)
				&& (nonZeroResultCount == true) && (printAssetDetails == false)
				&& (eventNameMatched == true)
				&& (eventNameDidnotMatched == false)) {
			TestLog.info(TN + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

		if (gsProvider != null) {

			try {
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(TN + " [unInit] GlobalSearchException"
						+ e.getMessageId());
			}
		}

		System.gc();
		TestLog.info(TN + " [unInit] Exit");

	}

	// GSA methods
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchClose and status = " + status);

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchError and status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchExpand and status = " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(TN + "onGlobalSearchRetrieval, status " + status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(TN + "GlobalSearchException : getSearchResultList"
					+ e.getMessageId());
		}
		if ((gsResult != null) && (gsResult.size() > 0)) {
			TestLog.info(TN + " Global search result " + gsResult.size());
			TestLog.info(TN
					+ "onGlobalSearchRetrieval: search results of page no: "
					+ retrievePageNo);

			retrievePage = true;
			TestLog.info(TN + "printSearchResult: called ");
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.debug(TN + " index i = " + i);
				compareByIndex = i;
				printSearchResultAndMatchEventName(gsResultsOne, compareByIndex);
			}

		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStart " + "status " + status);

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN + "onGlobalSearchStart: Search COMPLETED");
			searchComplete = true;

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(TN
						+ "onGlobalSearchStart: globalSearchProvider, totalResultCount: "
						+ totalResultCount);

				if (totalResultCount > 0) {
					nonZeroResultCount = true;

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(MAX_ASSET_LIST);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
					retrievePageNo++;
					TestLog.info(TN
							+ "onGlobalSearchStart and retrievePageNo = "
							+ retrievePageNo);
					globalSearchProvider.retrievePage(retrievalConfig);
				} else {
					TestLog.info(TN
							+ "onGlobalSearchStart: globalSearchProvider, ZERO result count "
							+ totalResultCount);

				}
			} catch (GlobalSearchException e) {
				TestLog.info(TN
						+ "onGlobalSearchStart: GlobalSearchException : while getResultCount/retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog.info(TN
						+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
						+ e.getMessage());
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStop and status = " + status);
	}

	public void printSearchResultAndMatchEventName(SearchResultItem gsResult, int index) {

		// TestLog.info(TN + "printSearchResult: start ");

		if (gsResult != null) {

			Content content = gsResult.getContent();
			if (content != null) {
				switch (content.getSource()) {

				case ContentSourceType.TYPE_DOWNLOADED:
					try {
						PDLEvent pdlEvent = (PDLEvent) content;

						TestLog.debug(TN + " event download status = "
								+ pdlEvent.getContentStatus());

						TestLog.debug(TN + " event booking time = "
								+ pdlEvent.getEventBookingTime());

						TestLog.debug(TN + " event name = "
								+ pdlEvent.getName());

						TestLog.debug(TN
								+ " event name  from cfgIndex at index "
								+ index + " = " + sortOrderdescendingAlphbeticel[index]);

						if ((pdlEvent.getName()) == sortOrderdescendingAlphbeticel[index]) {
							TestLog.debug(" event names are matching ");
							eventNameMatched = true;
						} else {
							TestLog.debug(" event names are not matching ");
							eventNameDidnotMatched = true;
						}

						TestLog.info(" ");
					} catch (Exception e) {
						TestLog.info(TN + "printSearchResultAndMatchEventName "
								+ "execption while printing results "
								+ e.getMessage());
						e.printStackTrace();

					}
					break;

				default:
					TestLog.info(TN + "printSearchResultAndMatchEventName "
							+ "Invalid content source type: "
							+ content.getSource());
					break;
				}

			}
		} else {
			TestLog.info(TN + "printSearchResultAndMatchEventName " + "NULL SearchResultItem ");
		}
	}

}