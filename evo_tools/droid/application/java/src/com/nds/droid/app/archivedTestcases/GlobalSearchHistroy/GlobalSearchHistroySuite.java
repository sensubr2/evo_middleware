/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  GlobalSearchHistroySuite
 *  File Name               :  GlobalSearchHistroySuite.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearchHistroy;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.SearchHistoryItem;
import com.nds.epg.globalsearch.SearchHistoryList;
import com.nds.epg.globalsearch.SearchStatus;

/**
 * Common functionalities/variables used in the package GSA
 * 
 */
public class GlobalSearchHistroySuite extends Suite {

	/*
	 * Wait period for auto complete test cases to perform certain operations.
	 */
	public static final int GS_STALL_TIME = 9000;

	/*
	 * Wait period for search test cases to perform certain operations.
	 */
	public static final int SEARCH_STALL_TIME = 50000;

	/*
	 * GSH_MAX_RESULTS Global Search Histroy Max Results
	 */
	public static final int GSH_MAX_RESULTS = 1000;

	/*
	 * GSH_MAX_RESULTS Global Search Histroy Time limit
	 */

	public static final int GSH_TIME_LIMIT = 10000;

	public void init(TestCaseParam param) {

		TestLog.info("Inside init");

	}

	public void unInit() {
		TestLog.info("Inside uninit");

	}

	/**
	 * Method to print the search history list.
	 * 
	 * @param historyList
	 *            :SearchHistoryList : result of previous search stored in NVMRM
	 */
	public static void printSearchHistoryList(SearchHistoryList historyList) {
		SearchHistoryItem shItem = null;

		if (historyList != null) {
			TestLog.info("List Size: " + historyList.size());
			while (historyList.hasMoreElements()) {
				TestLog.info("History Index: " + historyList.getCurrentIndex());
				shItem = (SearchHistoryItem) historyList.next();

				TestLog.info("SearchString: " + shItem.getSearchString());
				TestLog.info("CriteriaFlags: " + shItem.getCriteriaFlags());
				TestLog.info("SearchFields: " + shItem.getSearchField());
				TestLog.info("Sources: " + shItem.getSources());
				TestLog.info("CatalogueId: " + shItem.getCatalogueId());
				TestLog.info("ClassificationId: "
						+ shItem.getClassificationId());
				TestLog.info("ContentType: " + shItem.getContentType());
			
				TestLog.info("EndTime: " + shItem.getEndTime());
				TestLog.info("StartTime: " + shItem.getStartTime());
				TestLog.info("");
			}
		}
	}

	/**
	 * Method to print the search Status.
	 * 
	 * @param staus
	 *            : SearchStatus
	 * 
	 */

	public static void printGloblaSearchStatus(int status) {

		TestLog.info("printGloblaSearchStatus() start " + status);

		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("onSearchError: Search FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("onSearchError: Search TIMEDOUT");
		case SearchStatus.DISPOSE_SUCCESS:
			TestLog.info("onSearchError: Search DISPOSE_SUCCESS");
		case SearchStatus.INTERRUPTED:
			TestLog.info("onSearchError: Search INTERRUPTED");
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("onSearchError: Search TIMEDOUT_STOP_FAILED");

			break;

		}
		TestLog.info("printAutoCompleteSearchStatus() end");

	}

}
