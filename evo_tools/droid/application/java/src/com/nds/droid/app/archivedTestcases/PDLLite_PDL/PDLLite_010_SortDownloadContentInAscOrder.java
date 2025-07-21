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
package com.nds.droid.app.testcases.PDLLite_PDL;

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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.PDLEvent;

/**
 * List/Search PDL events with event status as Downloaded Prerequisite - PDL
 * Downloaded assets available(as per US10814) steps: 1) perform search
 * operation with required filter configuration to list PDL downloaded assets 2)
 * retrieve available results and results should be > 4 3)set the sort criteria
 * as descending and filter it by time make a comparison with fetch result by each
 * index. 4)if each index asset name is same pass the test case else fail the
 * test case
 * 
 */

public class PDLLite_010_SortDownloadContentInAscOrder extends TestCase implements
		GlobalSearchListener {

	private String mainClassName = " PDLLite_011_SortDownloadedContent ";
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
	public String[] downloadedPrg = { null, null, null, null, null, null };
	private int compareByIndex;
	private boolean eventNameMatched;
	public int[] cfgIndex = { 0, 0, 0, 0, 0, 0 };

	// configure the search filters
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");

		try {

			DroidConfig droidCfg = new DroidConfig();
			TestLog.info(mainClassName + "readDroidCfgParam start");

			try {
				droidCfg.openDroidCfgFile();
				cfgIndex[0] = droidCfg.getInteger("PDLLite_PDL",
						"MULTI_BOOKING_INDEX1");
				cfgIndex[1] = droidCfg.getInteger("PDLLite_PDL",
						"MULTI_BOOKING_INDEX2");
				cfgIndex[2] = droidCfg.getInteger("PDLLite_PDL",
						"MULTI_BOOKING_INDEX3");
				cfgIndex[3] = droidCfg.getInteger("PDLLite_PDL",
						"MULTI_BOOKING_INDEX4");
				cfgIndex[4] = droidCfg.getInteger("PDLLite_PDL",
						"MULTI_BOOKING_INDEX5");
				cfgIndex[5] = droidCfg.getInteger("PDLLite_PDL",
						"MULTI_BOOKING_INDEX6");
				droidCfg.closeFile();
			} catch (IOException e) {
				TestLog.info(mainClassName
						+ "readDroidCfgParam IOException while openDroidCfgFile or closeFile call "
						+ e.getMessage());
				e.printStackTrace();
			}

/*
 * For validation we know which assets will fail and which assets will pass(Assume HE is not going to change)
 * 
 * 
 */
			PDLLite_001_PerformSearchToListPdlAssets pdlAssetList = new PDLLite_001_PerformSearchToListPdlAssets();

			downloadedPrg[0] = (pdlAssetList.globalPdlIPEvent[cfgIndex[4]])
					.getEventName();

			downloadedPrg[1] = (pdlAssetList.globalPdlIPEvent[cfgIndex[1]])
					.getEventName();
			downloadedPrg[2] = (pdlAssetList.globalPdlIPEvent[cfgIndex[0]])
					.getEventName();
			downloadedPrg[3] = (pdlAssetList.globalPdlIPEvent[cfgIndex[3]])
					.getEventName();

//failed assets
			downloadedPrg[4] = (pdlAssetList.globalPdlIPEvent[cfgIndex[2]])
					.getEventName();
//failed assets
			downloadedPrg[5] = (pdlAssetList.globalPdlIPEvent[cfgIndex[5]])
					.getEventName();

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
			sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			stall(3000);
			TestLog.info(mainClassName + "init end");
		} catch (Exception e) {
			TestLog.info(mainClassName + "init Exception: " + e.getMessage());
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
					+ " Exception in execute GlobalSearchException while starting search "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception E) {
			TestLog.info(mainClassName
					+ " execute()Exception while startSearch " + E.getMessage());
		}
	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");

		/*
		 * validation: 1) Search should be complete 2) Search retrieval should
		 * have > 0 results(assuming required results are available) 3) Retrieve
		 * page should be success 4) eventNameMatched should be true (valid
		 * data should be retrieved)
		 */
		TestLog.info(mainClassName + " [unInit] searchComplete: "
				+ searchComplete);
		TestLog.info(mainClassName + " [unInit] eventNameMatched: "
				+ eventNameMatched);
		TestLog.info(mainClassName + " [unInit] nonZeroResultCount: "
				+ nonZeroResultCount);
		TestLog.info(mainClassName + " [unInit] retrievePage: " + retrievePage);
		TestLog.info(mainClassName + " [unInit] printAssetDetails: "
				+ printAssetDetails);

		if ((retrievePage == true) && (searchComplete == true)
				&& (nonZeroResultCount == true) && (printAssetDetails == false)
				&& (eventNameMatched == true)) {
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

		TestLog.info(mainClassName + "onGlobalSearchClose and status = "
				+ status);

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(mainClassName + "onGlobalSearchError and status = "
				+ status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(mainClassName + "onGlobalSearchExpand and status = "
				+ status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(mainClassName + "onGlobalSearchRetrieval, status "
				+ status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName
					+ "GlobalSearchException : getSearchResultList"
					+ e.getMessageId());
		}
		if ((gsResult != null) && (gsResult.size() > 0)) {
			TestLog.info(mainClassName + " Global search result "
					+ gsResult.size());
			TestLog.info(mainClassName
					+ "onGlobalSearchRetrieval: search results of page no: "
					+ retrievePageNo);

			retrievePage = true;
			TestLog.info(mainClassName + "printSearchResult: called ");
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.debug(mainClassName + " index i = " + i);
				compareByIndex = i;
				printSearchResult(gsResultsOne, compareByIndex);
			}

		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(mainClassName + "onGlobalSearchStart " + "status "
				+ status);

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(mainClassName
					+ "onGlobalSearchStart: Search COMPLETED");
			searchComplete = true;

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(mainClassName
						+ "onGlobalSearchStart: globalSearchProvider, totalResultCount: "
						+ totalResultCount);

				if (totalResultCount > 0) {
					nonZeroResultCount = true;

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(5);
					retrievalConfig.setDirection(0);
					retrievePageNo++;
					TestLog.info(mainClassName
							+ "onGlobalSearchStart and retrievePageNo = "
							+ retrievePageNo);
					globalSearchProvider.retrievePage(retrievalConfig);
					stall(3000); // 3 sec delay
				} else {
					TestLog.info(mainClassName
							+ "onGlobalSearchStart: globalSearchProvider, ZERO result count "
							+ totalResultCount);
					stall(0);
				}
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ "onGlobalSearchStart: GlobalSearchException : while getResultCount/retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog.info(mainClassName
						+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
						+ e.getMessage());
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(mainClassName + "onGlobalSearchStop and status = "
				+ status);
	}

	public void printSearchResult(SearchResultItem gsResult, int index) {

		// TestLog.info(mainClassName + "printSearchResult: start ");

		if (gsResult != null) {

			Content content = gsResult.getContent();
			if (content != null) {
				switch (content.getSource()) {

				case ContentSourceType.TYPE_DOWNLOADED:
					try {
						PDLEvent pdlEvent = (PDLEvent) content;

						TestLog.info(" ");
						TestLog.info(mainClassName + "Asset SourceType : "
								+ pdlEvent.getSource());

						TestLog.debug(mainClassName
								+ " event download status = "
								+ pdlEvent.getContentStatus());
						TestLog.debug(mainClassName + " event booking time = "
								+ pdlEvent.getEventBookingTime());
						TestLog.debug(mainClassName + " event name = "
								+ pdlEvent.getName());

						TestLog.debug(mainClassName
								+ " event name  from downloadedPrg at index  "
								+ downloadedPrg[index]);

						if ((pdlEvent.getName()).equals(downloadedPrg[index])) {
							TestLog.debug(" event names are matching ");
							eventNameMatched = true;
						} else {
							TestLog.debug(" event names are not matching ");
							eventNameMatched = false;
						}

						TestLog.info(" ");
					} catch (Exception e) {
						TestLog.info(mainClassName + "printSearchResult "
								+ "execption while printing results "
								+ e.getMessage());
						e.printStackTrace();

					}
					break;

				default:
					TestLog.info(mainClassName + "printSearchResult "
							+ "Invalid content source type: "
							+ content.getSource());
					break;
				}

			}
		} else {
			TestLog.info(mainClassName + "printSearchResult "
					+ "NULL SearchResultItem ");
		}
	}

}