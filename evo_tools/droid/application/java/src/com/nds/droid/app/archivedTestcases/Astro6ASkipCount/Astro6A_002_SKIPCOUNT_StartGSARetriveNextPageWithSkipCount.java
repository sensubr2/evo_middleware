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
 *  Project Name            :  EPGE DROID
 *  Task/Module Name   		:  Astro6ASkipCount
 *  File Name               :  Astro6A_002_SKIPCOUNT_StartGSARetriveNextPageWithSkipCount.java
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
import com.nds.epg.appbase.InvalidLocatorException;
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
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/* 
 * 1) StartGSA
 * 2 )  Retrieve Next Page WithS kipCount
 ***/
public class Astro6A_002_SKIPCOUNT_StartGSARetriveNextPageWithSkipCount extends
		TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	SearchResultItem gsResultsOne = null;

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean nextPageRetrive;

	private SearchResultItem gsResultsOneSuite;

	private boolean isTestCasePass;

	int resultSize;

	private int skipCount;

	private static String testCaseName = "Astro6A_002_SKIPCOUNT_StartGSARetriveNextPageWithSkipCount ";

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info(testCaseName + "Init started");
			skipCount = ParameterExtractor.getIntParamValue(param, "skipCount");
			TestLog.info(testCaseName + "  Skip count " + skipCount);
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
			stall(Astro6ASkipCountSuite.CLEAR_TIMER);
		} catch (GlobalSearchException e) {
			TestLog.info(testCaseName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());

		}

		TestLog.info(testCaseName
				+ "onGlobalSearchRetrieval : LastRetrievedStartIndex "
				+ globalSearchProvider.getLastRetrievedStartIndex());

		if (gsResult != null) {
			TestLog.info(testCaseName + " Result list  " + gsResult.size());
			if (gsResult.size() > 0) {

				TestLog.info(testCaseName + " Result list  " + gsResult.size());
				for (int i = 0; i < gsResult.size(); i++) {

					gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
					printGlobalSearchResult(gsResultsOne);
					sourceOfResults = gsResultsOne.getContent().getSource();

				}
			}
		}
		if (nextPageRetrive == false) {
			if (globalSearchProvider != null) {
				try {

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					resultSize = gsResult.size();
					TestLog.info(testCaseName + "result size " + resultSize);
					retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);

					retrievalConfig.setSize(32);
					retrievalConfig.setSkipCount(skipCount);

					globalSearchProvider.retrievePage(retrievalConfig);

					nextPageRetrive = true;
					TestLog.info(testCaseName
							+ " : retrive sucess nextPageRetrive	 "
							+ nextPageRetrive);
				} catch (GlobalSearchException e) {
					TestLog.info(testCaseName
							+ " GlobalSearchException : while retrive page   "
							+ e.getMessageId());
				}

				if (nextPageRetrive) {
					stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6ASkipCountSuite.CLEAR_TIMER);
				}
			}
		} else if (nextPageRetrive == true) {

			if (Astro6ASkipCountSuite.gsResult != null && gsResult != null) {

				for (int i = 0; i < gsResult.size(); i++) {

					/* Suite result */
					gsResultsOneSuite = (SearchResultItem) Astro6ASkipCountSuite.gsResult
							.elementAt(skipCount + i + resultSize);

					TestLog.info("**********START************");
					String suiteEventTitle = printGlobalSearchResult(gsResultsOneSuite);
					sourceOfResults = gsResultsOneSuite.getContent()
							.getSource();

					/* Test case result */
					gsResultsOne = (SearchResultItem) gsResult.elementAt(i);

					String testcaseEventTitle = printGlobalSearchResult(gsResultsOne);
					sourceOfResults = gsResultsOne.getContent().getSource();

					TestLog.info("************END**********");
					TestLog.info(testCaseName + "Suite event name  "
							+ suiteEventTitle + " Test case event name "
							+ testcaseEventTitle);
					if (testcaseEventTitle.equals(suiteEventTitle)) {
						TestLog
								.info(testCaseName
										+ "BOTH ARE EQUAL TEST CASE ");
						isTestCasePass = true;
					} else {
						TestLog
								.info(testCaseName
										+ "NOT EQUAL TEST CASE FAILS");
						isTestCasePass = false;
						break;
					}

				}

			}

		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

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
					TestLog.info(testCaseName
							+ ": getPage() totalResultCount is :  "
							+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(Astro6ASkipCountSuite.PAGE_SIZE);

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
	public String printGlobalSearchResult(SearchResultItem gsResult) {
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
