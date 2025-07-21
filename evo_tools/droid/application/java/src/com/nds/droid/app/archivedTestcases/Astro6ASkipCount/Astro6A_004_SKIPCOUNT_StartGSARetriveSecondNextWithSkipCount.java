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
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  Astro6ASkipCount
 *  File Name               :  Astro6A_004_SKIPCOUNT_StartGSARetriveSecondNextWithSkipCount.java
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
 * 1) start GSA
 * 2) Retrieve Second Next With SkipCount
 * 
 * */
public class Astro6A_004_SKIPCOUNT_StartGSARetriveSecondNextWithSkipCount
		extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	SearchResultItem gsResultsOne = null;

	private String testcasename = "Astro6A_004_SKIPCOUNT_StartGSARetriveSecondNextWithSkipCount ";

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean nextPageRetrive;

	private SearchResultItem gsResultsOneSuite;

	private boolean isTestCasePass;

	int resultSize;

	private int skipCount;

	private boolean nextSecondPageRetrive;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info(testcasename + "Init started");
			skipCount = ParameterExtractor.getIntParamValue(param, "skipCount");
			TestLog.info(testcasename + " Skip count " + skipCount);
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
			TestLog.info(testcasename + "GSA START");

		} catch (Exception e) {
			TestLog.info(testcasename + "Exception raised in init()");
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

		TestLog.info(testcasename + "init ended");
		return status;
	}

	public void execute() {

		TestLog.info(testcasename + "Execute started");
		if (isTestCasePass) {
			TestLog.info(testcasename + "TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info(testcasename + "TestCase FAIl:");
			setResult(FAIL);
		}
		try {
			gsProvider.dispose();
			stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename
					+ "GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info(testcasename + "Execute ended");
	}

	public void unInit() {

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchError : callback: status: "
				+ status);

		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(testcasename + "onGlobalSearchRetrieval : sucess "
				+ status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			stall(Astro6ASkipCountSuite.CLEAR_TIMER);
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());

		}

		if (gsResult != null) {
			TestLog
					.info(testcasename + " Page Result list  "
							+ gsResult.size());
			if (gsResult.size() > 0) {

				TestLog.info(testcasename + " Result list  " + gsResult.size());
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
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog.info(": getPage() totalResultCount is :  "
							+ totalResultCount);
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					resultSize = gsResult.size();
					TestLog.info(testcasename + "result size " + resultSize);
					retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
					retrievalConfig.setSize(Astro6ASkipCountSuite.PAGE_SIZE);
					globalSearchProvider.retrievePage(retrievalConfig);

					nextPageRetrive = true;
					TestLog.info(testcasename
							+ " : retrive sucess First  nextPageRetrive	 "
							+ nextPageRetrive);
				} catch (GlobalSearchException e) {
					TestLog.info(testcasename
							+ ": GlobalSearchException : while retrive page   "
							+ e.getMessageId());
				}

				if (nextPageRetrive) {
					stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6ASkipCountSuite.CLEAR_TIMER);
				}
			}
		} else if (nextPageRetrive == true && nextSecondPageRetrive == false) {
			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog.info(testcasename
							+ ": getPage() totalResultCount is :  "
							+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					resultSize = resultSize + gsResult.size();
					TestLog.info(testcasename + "  result size " + resultSize);
					retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);

					retrievalConfig.setSize(Astro6ASkipCountSuite.PAGE_SIZE);
					retrievalConfig.setSkipCount(skipCount);

					globalSearchProvider.retrievePage(retrievalConfig);

					nextSecondPageRetrive = true;
					TestLog
							.info(testcasename
									+ " : retrive sucess second  nextSecondPageRetrive	 "
									+ nextSecondPageRetrive);
				} catch (GlobalSearchException e) {
					TestLog.info(testcasename
							+ "GlobalSearchException : while retrive page   "
							+ e.getMessageId());
				}

				if (nextSecondPageRetrive) {
					stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6ASkipCountSuite.CLEAR_TIMER);
				}
			}
		} else if (nextSecondPageRetrive == true) {

			if (Astro6ASkipCountSuite.gsResult != null && gsResult != null) {

				for (int i = 0; i < gsResult.size(); i++) {

					/* Suite result */
					gsResultsOneSuite = (SearchResultItem) Astro6ASkipCountSuite.gsResult
							.elementAt(skipCount + i + resultSize);

					String suiteEventTitle = printGlobalSearchResult(gsResultsOneSuite);

					sourceOfResults = gsResultsOneSuite.getContent()
							.getSource();

					/* Test case result */
					gsResultsOne = (SearchResultItem) gsResult.elementAt(i);

					TestLog.info(testcasename + "************************: ");
					String testcaseEventTitle = printGlobalSearchResult(gsResultsOne);

					sourceOfResults = gsResultsOne.getContent().getSource();

					TestLog.info(testcasename + "Suite event name  "
							+ suiteEventTitle + " Test case event name "
							+ testcaseEventTitle);
					if (testcaseEventTitle.equals(suiteEventTitle)) {
						TestLog
								.info(testcasename
										+ "BOTH ARE EQUAL TEST CASE ");
						isTestCasePass = true;
					} else {
						TestLog
								.info(testcasename
										+ "NOT EQUAL TEST CASE FAILS");
						isTestCasePass = false;
						break;
					}

				}

			} else {
				TestLog.info(testcasename + "GSA result list is null");
			}

		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info(testcasename + "onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(testcasename + "SEARCH IN_PROGRESS");

		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(testcasename + "SEARCH  INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(testcasename + "SEARCH COMPLETED");

		}
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */
			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog.info(" getPage() totalResultCount is :  "
							+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(Astro6ASkipCountSuite.PAGE_SIZE);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.info(testcasename
							+ "testcasename : retrive sucess "
							+ retrieveInitiated);
				} catch (GlobalSearchException e) {
					TestLog
							.info("testcasename: GlobalSearchException : while retrive page   "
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
		TestLog.info(testcasename + "onGlobalSearchStop : callback");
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
					TestLog.info(testcasename + " TEST CASE XTV EVENT NAME: "
							+ xtvEvent.getName());

					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					returnValue = ipEvent.getEventName();

					TestLog.info(testcasename + "  TEST CASE VOD EVENT NAME "
							+ ipEvent.getEventName());

					break;

				default:
					TestLog.info(testcasename + "Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info(testcasename + "NULL SearchResultItem");
		}
		return returnValue;
	}
}
