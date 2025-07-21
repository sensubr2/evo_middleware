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
 * 	 File Name			:	 PDLLite_010_DownloadFewEvents.java            
 * 	 Author				:	 ajayk                  
 * 	 Date				:	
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
 * criteria as descending and filter it according to recent first 4)if each
 * index asset name is same pass the test case else fail the test case
 * 
 */

public class PDL_SortDLoadContentInDescOrderInRecentFirst extends TestCase
		implements GlobalSearchListener {

	private static final int MAX_ASSET_LIST = 6;
	private String TN = " PDL_SortDLoadContentInDescOrderInRecentFirst ";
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
	public String[] sortOrderDescendingRecentFirst = new String[MAX_ASSET_LIST];
	private boolean eventNameDidnotMatched;

	// configure the search filters
	public boolean init(String sequenceId, TestCaseParam param) {

		log(TN + " [init] Entry");
		try {
			DroidConfig droidCfg = new DroidConfig();
			log(TN + "readDroidCfgParam start");
			try {
				droidCfg.openDroidCfgFile();
				sortOrderDescendingRecentFirst[0] = droidCfg.getString("PDL",
						"FREE_DOWNLOADABLE_ASSET_4");
				sortOrderDescendingRecentFirst[1] = droidCfg.getString("PDL",
						"FREE_DOWNLOADABLE_ASSET_3");
				sortOrderDescendingRecentFirst[2] = droidCfg.getString("PDL",
						"FREE_DOWNLOADABLE_ASSET_2");
				sortOrderDescendingRecentFirst[3] = droidCfg.getString("PDL",
						"FREE_DOWNLOADABLE_ASSET_1");
				sortOrderDescendingRecentFirst[4] = droidCfg.getString("PDL",
						"CONTENT_GONE_ASSET");
				sortOrderDescendingRecentFirst[5] = droidCfg.getString("PDL",
						"INVALID_URL_ASSET");
				droidCfg.closeFile();
			} catch (IOException e) {
				log(TN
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
			gsFilter.setMaxResults(MAX_ASSET_LIST);
			gsFilter.setDVRFilters(dvrFilterArray);

			// set sort criteria
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			stall(3000);
			log(TN + "init end");
		} catch (Exception e) {
			log(TN + "init Exception: " + e.getMessage());
			e.printStackTrace();
		}
		return true;
	}

	// initiate search start
	public void execute() {

		log(TN + " [execute] Entry");

		try {
			log(TN + "execute() startSearch called");
			gsProvider.startSearch();
			log(TN + " execute() startSearch : wait for notification");
			stall(4000); // 4 sec delay
		} catch (GlobalSearchException e) {
			log(TN
					+ " Exception in execute GlobalSearchException while starting search "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception E) {
			log(TN + " execute()Exception while startSearch " + E.getMessage());
		}
	}

	public void unInit() {

		log(TN + " [unInit] Entry");

		/*
		 * validation: 1) Search should be complete 2) Search retrieval should
		 * have > 0 results(assuming required results are available) 3) Retrieve
		 * page should be success 4) eventNameMatched should be true (valid data
		 * should be retrieved)
		 */
		log(TN + " [unInit] searchComplete: " + searchComplete);
		log(TN + " [unInit] eventNameMatched: " + eventNameMatched);
		log(TN + " [unInit] eventNameDidnotMatched: " + eventNameDidnotMatched);
		log(TN + " [unInit] nonZeroResultCount: " + nonZeroResultCount);
		log(TN + " [unInit] retrievePage: " + retrievePage);
		log(TN + " [unInit] printAssetDetails: " + printAssetDetails);

		if ((retrievePage == true) && (searchComplete == true)
				&& (nonZeroResultCount == true) && (printAssetDetails == false)
				&& (eventNameMatched == true)
				&& (eventNameDidnotMatched == false)) {
			log(TN + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			log(TN + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

		if (gsProvider != null) {

			try {
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				log(TN + " [unInit] GlobalSearchException" + e.getMessageId());
			}
		}

		System.gc();
		log(TN + " [unInit] Exit");

	}

	// GSA methods
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchClose and status = " + status);

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchError and status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchExpand and status = " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		log(TN + "onGlobalSearchRetrieval, status " + status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log(TN + "GlobalSearchException : getSearchResultList"
					+ e.getMessageId());
		}
		if ((gsResult != null) && (gsResult.size() > 0)) {
			log(TN + " Global search result " + gsResult.size());
			log(TN + "onGlobalSearchRetrieval: search results of page no: "
					+ retrievePageNo);

			retrievePage = true;
			log(TN + "printSearchResult: called ");
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				log(TN + " index i = " + i);
				compareByIndex = i;
				printSearchResultAndMatchEventName(gsResultsOne, compareByIndex);
			}

		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStart " + "status " + status);

		if (status == SearchStatus.COMPLETED) {
			log(TN + "onGlobalSearchStart: Search COMPLETED");
			searchComplete = true;

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				log(TN
						+ "onGlobalSearchStart: globalSearchProvider, totalResultCount: "
						+ totalResultCount);

				if (totalResultCount > 0) {
					nonZeroResultCount = true;

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(MAX_ASSET_LIST);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
					retrievePageNo++;
					log(TN + "onGlobalSearchStart and retrievePageNo = "
							+ retrievePageNo);
					globalSearchProvider.retrievePage(retrievalConfig);
				} else {
					log(TN
							+ "onGlobalSearchStart: globalSearchProvider, ZERO result count "
							+ totalResultCount);

				}
			} catch (GlobalSearchException e) {
				log(TN
						+ "onGlobalSearchStart: GlobalSearchException : while getResultCount/retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log(TN
						+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
						+ e.getMessage());
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStop and status = " + status);
	}

	public void printSearchResultAndMatchEventName(SearchResultItem gsResult,
			int index) {

		log(TN + "printSearchResultAndMatchEventName: start ");

		if (gsResult != null) {

			Content content = gsResult.getContent();
			if (content != null) {
				switch (content.getSource()) {

				case ContentSourceType.TYPE_DOWNLOADED:
					try {
						PDLEvent pdlEvent = (PDLEvent) content;

						log(TN + " event download status = "
								+ pdlEvent.getContentStatus());

						log(TN + " event booking time = "
								+ pdlEvent.getEventBookingTime());

						log(TN + " event name = " + pdlEvent.getName());

						log(TN + " event name  from cfg file at index " + index
								+ " = " + sortOrderDescendingRecentFirst[index]);

						if ((pdlEvent.getName()) == sortOrderDescendingRecentFirst[index]) {
							log(" event names are matching ");
							eventNameMatched = true;
						} else {
							log(" event names are not matching ");
							eventNameDidnotMatched = true;
						}

						log(" ");
					} catch (Exception e) {
						log(TN + "printSearchResultAndMatchEventName "
								+ "execption while printing results "
								+ e.getMessage());
						e.printStackTrace();

					}
					break;
				default:
					log(TN + "printSearchResultAndMatchEventName "
							+ "Invalid content source type: "
							+ content.getSource());
					break;
				}
			}
		} else {
			log(TN + "printSearchResultAndMatchEventName "
					+ "NULL SearchResultItem ");
		}
	}

	private void log(String msg) {
		log(" : " + msg);
	}
}