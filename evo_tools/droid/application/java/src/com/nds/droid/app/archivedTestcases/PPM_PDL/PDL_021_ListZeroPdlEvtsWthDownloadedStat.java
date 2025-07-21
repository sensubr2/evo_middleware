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
 * 	 File Name			:	 PDL_021_ListZeroPdlEvtsWthDownloadedStat.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Dec 8, 2014           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_PDL;

import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.core.content.ContentOriginType;
import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;


/**
 * List/Search PDL events with event status as Downloaded Prerequisite - PDL
 * Downloaded assets available(as per US10814) steps: 1) perform search
 * operation with required filter configuration to list PDL downloaded assets 2)
 * retrieve available results and results should be > 0
 * 
 */

public class PDL_021_ListZeroPdlEvtsWthDownloadedStat extends TestCase implements
		GlobalSearchListener {

	private String mainClassName = "PDL_021_ListZeroPdlEvtsWthDownloadedStat ";
	TimerManager timerManager;
	String title;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private boolean searchComplete;
	private boolean zeroResultCount;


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

			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.PDL);
			origins[0] = ContentOriginType.LOCAL;
			originFilters[0].setOrigin(origins);

			// set DVR filters
			dvrFilterArray[0] = DVRFilter.getDVRFilter();
			dvrFilterArray[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
			dvrFilterArray[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK);

			// set search filters
			gsFilter.setContentOriginFilters(originFilters);
			gsFilter
					.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
			gsFilter.setSource(SourceType.ALL);
			gsFilter.setSearchLanguage("eng");
			gsFilter.setTimeLimit(3000); // 3 sec configured for search results										
			gsFilter.setMaxResults(10);
			gsFilter.setThreshold(5);
			gsFilter.setDVRFilters(dvrFilterArray);

			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
		} catch (Exception e) {
			TestLog.info(mainClassName + " [execute] Exception: "
					+ e.getMessage());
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
			TestLog
					.info(mainClassName
							+ " execute()Exception while startSearch "
							+ E.getMessage());
		}
	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");

		/*
		 * validation: 1) Search should be complete 2) Search retrieval should
		 * have 0 results(assuming required results are not available) 
		 */
		TestLog.info(mainClassName + " [unInit] searchComplete: "
				+ searchComplete);
		TestLog.info(mainClassName + " [unInit] zeroResultCount: "
				+ zeroResultCount);

		if ((searchComplete == true) && (zeroResultCount == true)) {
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
		TestLog.info(mainClassName + "onGlobalSearchRetrieval ");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStart");
		TestLog.info(mainClassName + "onGlobalSearchStart " + "status "
				+ status);

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(mainClassName
					+ "onGlobalSearchStart: Search COMPLETED");
			searchComplete = true;

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info(mainClassName
								+ "onGlobalSearchStart: globalSearchProvider, totalResultCount: "
								+ totalResultCount);

				if (totalResultCount == 0) {
					zeroResultCount = true;
				} else {
					TestLog
							.info(mainClassName
									+ "onGlobalSearchStart: globalSearchProvider, non-ZERO result count "
									+ totalResultCount);
				}
			} catch (GlobalSearchException e) {
				TestLog
						.info(mainClassName
								+ "onGlobalSearchStart: GlobalSearchException : while getResultCount/retrievePage "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog
						.info(mainClassName
								+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
								+ e.getMessage());
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStop");
		TestLog.info(mainClassName + "onGlobalSearchStop ");
	}
}