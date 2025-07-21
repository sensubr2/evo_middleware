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
 *  Task/Module Name   		:  Astro6AIsPurchasable
 *  File Name               :  Astro6A_001_ISPURCHASABLE_RetriveOnlyPurchasableAssets.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro6AIsPurchasable;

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
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;

public class Astro6A_001_ISPURCHASABLE_RetriveOnlyPurchasableAssets extends
		TestCase implements GlobalSearchListener {

	private GlobalSearchFilter gsFilter = null;

	private SortCriteria sortCriteria = null;

	private GlobalSearchProvider gsProvider = null;

	private GlobalSearchManager gsManager = null;

	private GlobalSearchResultList gsResult = null;

	private SearchResultItem gsResultsOne = null;

	private String testCaseName = "Astro6A_001_ISPURCHASABLE_RetriveOnlyPurchasableAssets ";

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean isTestCasePass = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info(testCaseName + "Init started");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			gsFilter.setSearchField(SearchFields.TITLE);
			gsFilter.setSource(SourceType.VOD);
			gsFilter.setSearchString(Astro6AIsPurchasableSuite.searchStringExpired);
			gsFilter.setPurchasableProperty(GlobalSearchFilter.ENABLE);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
			TestLog.info(testCaseName + "GSA START");

		} catch (Exception e) {
			TestLog.info(testCaseName + "Exception raised in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {
				gsProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(Astro6AIsPurchasableSuite.SEARCH_STALL_TIME);

		TestLog.info(testCaseName + "init ended");
		return status;
	}

	public void execute() {

		TestLog.info(testCaseName + "Execute started");
		if (isTestCasePass) {
			TestLog.info(testCaseName + "TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info(testCaseName + "TestCase FAIl:");
			setResult(FAIL);
		}
		try {
			gsProvider.dispose();
			stall(Astro6AIsPurchasableSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(testCaseName + testCaseName
					+ "GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info(testCaseName + testCaseName + "Execute ended");
	}

	public void unInit() {

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchError : callback: status: "
				+ status);

		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(testCaseName + "onGlobalSearchRetrieval : sucess "
				+ status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();

		} catch (GlobalSearchException e) {
			TestLog.info(testCaseName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());

		}

		if (gsResult != null) {
			TestLog.info(testCaseName + " Result list  " + gsResult.size());
			if (gsResult.size() == 0) {
				isTestCasePass = true;
			}

		}

		/* Got the retrieve success notification. Stop the timer. */
		stall(0);

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(testCaseName + "onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(testCaseName + "SEARCH IN_PROGRESS");

		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(testCaseName + "SEARCH  INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(testCaseName + "SEARCH COMPLETED");

		}
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */
			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info("Astro6AIsPurchasableSuite: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(50);

					globalSearchProvider.retrievePage(retrievalConfig);
					retrieveInitiated = true;
					TestLog.info(testCaseName
							+ "Astro6AIsPurchasableSuite : retrive sucess "
							+ retrieveInitiated);
				} catch (GlobalSearchException e) {
					TestLog
							.info("Astro6AIsPurchasableSuite: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}

				if (retrieveInitiated) {
					stall(Astro6AIsPurchasableSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6AIsPurchasableSuite.CLEAR_TIMER);
				}

			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchStop : callback");
	}

}
