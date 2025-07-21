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
 *  Project Name            :   EPGE DROID
 *  Task/Module Name   		:  Astro6ASkipCount
 *  File Name               :  Astro6A_001_SKIPCOUNT_StartGSARetriveFirstPageWithPosetiveSkipCount.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro6ASkipCount;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEvent;

/* 1) StartGSA
 * 2 )  Retrieve First Page With Positive SkipCount 
 * 
 * */
public class Astro6A_001_SKIPCOUNT_StartGSARetriveFirstPageWithPosetiveSkipCount
		extends TestCase implements GlobalSearchListener {

	private int skipCount;

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	SearchResultItem gsResultsOne = null;

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveInitiated;

	private SearchResultItem gsResultsOneSuite;

	private boolean isTestCasePass = false;

	private static String testCaseName = "Astro6A_001_SKIPCOUNT_StartGSARetriveFirstPageWithPosetiveSkipCount ";

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info(testCaseName + "Init started");
			skipCount = ParameterExtractor.getIntParamValue(param, "skipCount");
			TestLog.info(testCaseName + " Skip count " + skipCount);
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilter.setSearchString(Astro6ASkipCountSuite.SEARCH_STRING);
			gsFilter.setSearchField(SearchFields.TITLE);
			gsFilter.setSource(Astro6ASkipCountSuite.sourceType);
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
						.info("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);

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
			stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(testCaseName
					+ "GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info(testCaseName + "Execute ended");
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

		if (skipCount < 0) {
			isTestCasePass = true;
		}
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(testCaseName + "onGlobalSearchRetrieval : status "
				+ status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();

		} catch (GlobalSearchException e) {
			TestLog.info(testCaseName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());

		}

		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(testCaseName + " Result list  " + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {

				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(testCaseName + "CurrentIndex: "
						+ gsResult.getCurrentIndex());
				printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(testCaseName + "sourceOfResults: "
						+ sourceOfResults);
			}
		}
		/* Got the retrieve success notification. Stop the timer. */
		stall(0);

		if (Astro6ASkipCountSuite.gsResult != null && gsResult != null) {

			for (int i = 0; i < 10; i++) {

				/* Suite result */
				gsResultsOneSuite = (SearchResultItem) Astro6ASkipCountSuite.gsResult
						.elementAt(skipCount + i);

				TestLog.info(testCaseName
						+ "CurrentIndex:  Astro6ASkipCountSuite.gsResult "
						+ Astro6ASkipCountSuite.gsResult.getCurrentIndex());
				String suiteEventTitle = printGlobalSearchResult(gsResultsOneSuite);
				sourceOfResults = gsResultsOneSuite.getContent().getSource();
				TestLog.info(testCaseName + "sourceOfResults: "
						+ sourceOfResults);

				/* Test case result */
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(testCaseName + "CurrentIndex: gsResult "
						+ gsResult.getCurrentIndex());
				String testcaseEventTitle = printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(testCaseName + "sourceOfResults: "
						+ sourceOfResults);

				TestLog.info(testCaseName + "Suite event name  "
						+ suiteEventTitle + " Test case event name "
						+ testcaseEventTitle);
				if (testcaseEventTitle.equals(suiteEventTitle)) {
					TestLog.info(testCaseName + "BOTH ARE EQUAL TEST CASE ");
					isTestCasePass = true;
				} else {
					TestLog.info(testCaseName + "NOT EQUAL TEST CASE FAILS");
					break;
				}

			}

		}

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
							.info("Astro6ASkipCountSuite: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(Astro6ASkipCountSuite.PAGE_SIZE);
					retrievalConfig.setSkipCount(skipCount);
					globalSearchProvider.retrievePage(retrievalConfig);
					retrieveInitiated = true;
					TestLog.info(testCaseName
							+ "Astro6ASkipCountSuite : retrive sucess "
							+ retrieveInitiated);
				} catch (GlobalSearchException e) {
					TestLog
							.info("Astro6ASkipCountSuite: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}

				if (retrieveInitiated) {
					stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6ASkipCountSuite.CLEAR_TIMER);
				}

			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchStop : callback");
	}

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResult
	 *            Global Search result Item
	 */
	public static String printGlobalSearchResult(SearchResultItem gsResult) {
		String returnValue = null;
		if (gsResult != null) {
			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {

				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					returnValue = xtvEvent.getName();
					TestLog.info(testCaseName + " TEST CASE XTV EVENT NAME: "
							+ xtvEvent.getName());
					break;
				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					returnValue = ipEvent.getEventName();
					TestLog.info(testCaseName + "  TEST CASE VOD EVENT NAME "
							+ ipEvent.getEventName());
					break;
				default:
					TestLog.info(testCaseName + "Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info(testCaseName + "NULL SearchResultItem");
		}
		return returnValue;
	}
}
