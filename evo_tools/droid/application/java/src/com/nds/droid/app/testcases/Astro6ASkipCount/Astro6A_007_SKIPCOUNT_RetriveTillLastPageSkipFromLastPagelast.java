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
 *  File Name               :  Astro6A_003_SKIPCOUNT_StartGSARetrivePreviousWithSkipCount.java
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

/**
 * 1) start GSA 
 * 2) from the last page retrieve previous page with skip count
 * 
 * */
public class Astro6A_007_SKIPCOUNT_RetriveTillLastPageSkipFromLastPagelast
		extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	SearchResultItem gsResultsOne = null;

	private String testcaseName = "Astro6A_007_SKIPCOUNT_RetriveTillLastPageSkipFromLastPagelast ";

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean previousPageRetrive;

	private SearchResultItem gsResultsOneSuite;

	private boolean isTestCasePass;

	int resultSize;

	private int skipCount;

	private int totalResultCount;

	private boolean nextPageRetrive;

	private int c1;

	private int counter;

	private int noOfPage;

	private int pageSize;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("Init started");
			skipCount = ParameterExtractor.getIntParamValue(param, "skipCount");
			noOfPage = ParameterExtractor.getIntParamValue(param, "noOfPage");
			pageSize = ParameterExtractor.getIntParamValue(param, "pageSize");
			TestLog.info(testcaseName + "Skip count " + skipCount);
			TestLog.info(testcaseName + "noOfPage " + noOfPage);
			TestLog.info(testcaseName + "pageSize " + pageSize);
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
			TestLog.info(testcaseName + "GSA START");

		} catch (Exception e) {
			TestLog.info("Exception raised in init()");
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

		TestLog.info("init ended");
		return status;
	}

	public void execute() {

		TestLog.info("Execute started " + isTestCasePass);
		if (isTestCasePass) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase FAIl:");
			setResult(FAIL);
		}
		try {
			gsProvider.dispose();
			stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info("Execute ended");
	}

	public void unInit() {

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback: status: " + status);
		if (skipCount > 0) {
			isTestCasePass = true;
		}

		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(testcaseName + "onGlobalSearchRetrieval : sucess "
				+ status);

		TestLog.info("FIRST PAGE " + counter);

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			stall(Astro6ASkipCountSuite.CLEAR_TIMER);
		} catch (GlobalSearchException e) {
			TestLog
					.info(testcaseName
							+ "onGlobalSearchRetrieval :GlobalSearchException : while getting results"
							+ e.getMessageId());

		}

		if (gsResult != null) {
			TestLog.info(testcaseName
					+ " onGlobalSearchRetrieval  Result list  "
					+ gsResult.size());
			if (gsResult.size() > 0) {

				for (int i = 0; i < gsResult.size(); i++) {

					gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
					printGlobalSearchResult(gsResultsOne);
					sourceOfResults = gsResultsOne.getContent().getSource();

				}
			}
		}

		TestLog
				.info(testcaseName
						+ " onGlobalSearchRetrieval :globalSearchProvider.getLastRetrievedStartIndex()--> "
						+ globalSearchProvider.getLastRetrievedStartIndex());

		totalResultCount = totalResultCount - gsResult.size();

		TestLog.info(testcaseName
				+ " onGlobalSearchRetrieval :.tatal result list --> "
				+ totalResultCount);

		TestLog.info(testcaseName + " onGlobalSearchRetrieval :conter --> "
				+ counter);

		if (previousPageRetrive == false && counter <= noOfPage) {
			if (globalSearchProvider != null) {

				counter++;
				try {
					RetrievalConfig retrievalConfig = new RetrievalConfig();

					resultSize = gsResult.size();
					TestLog.info(testcaseName
							+ " onGlobalSearchRetrieval result size "
							+ resultSize);
					retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);

					retrievalConfig.setSize(pageSize);
					TestLog.info(testcaseName
							+ " onGlobalSearchRetrieval RETRIVE NEXT PAGE ");
					globalSearchProvider.retrievePage(retrievalConfig);
					nextPageRetrive = true;
					TestLog
							.info(testcaseName
									+ " : onGlobalSearchRetrieval NEXT PAGE sucess prevPageRetrive	 "
									+ nextPageRetrive);
				} catch (GlobalSearchException e) {
					TestLog
							.info(testcaseName
									+ " : onGlobalSearchRetrieval   : while retrive page   "
									+ e.getMessageId());
				}

				if (nextPageRetrive) {
					stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6ASkipCountSuite.CLEAR_TIMER);
				}

			}

		} else if (previousPageRetrive == false && nextPageRetrive == true) {

			if (globalSearchProvider != null) {
				try {
					totalResultCount = totalResultCount - gsResult.size();

					TestLog.info(testcaseName + " PREVIOUS PAGE " + c1);
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info(testcaseName
									+ ":  onGlobalSearchRetrieval() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig
							.setDirection(RetrievalDirection.PREVIOUS_PAGE);

					retrievalConfig.setSize(pageSize);
					retrievalConfig.setSkipCount(skipCount);

					globalSearchProvider.retrievePage(retrievalConfig);
					previousPageRetrive = true;

					TestLog
							.info(testcaseName
									+ ": onGlobalSearchRetrieval PREVIOUS_PAGE sucess prevPageRetrive	 "
									+ previousPageRetrive);
				} catch (GlobalSearchException e) {
					TestLog
							.info(testcaseName
									+ " onGlobalSearchRetrieval GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}

				if (previousPageRetrive) {
					stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6ASkipCountSuite.CLEAR_TIMER);
				}
			}
		} else if (Astro6ASkipCountSuite.gsResult != null && gsResult != null
				&& previousPageRetrive == true) {
			TestLog.info("VALIDATE START " + gsResult.size());
			for (int i = gsResult.size(); i > 0; i--) {

				// Suite result

				TestLog.info("Suite index "
						+ (noOfPage * pageSize - skipCount + i - 1));
				TestLog.info("Test case index " + (i - 1));
				gsResultsOneSuite = (SearchResultItem) Astro6ASkipCountSuite.gsResult
						.elementAt(noOfPage * pageSize - skipCount + i - 1);

				String suiteEventTitle = printGlobalSearchResult(gsResultsOneSuite);
				sourceOfResults = gsResultsOneSuite.getContent().getSource();
				TestLog.info("sourceOfResults: " + sourceOfResults);

				// Test case result
				TestLog.info("Test case index " + (i - 1));
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i - 1);

				String testcaseEventTitle = printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();

				TestLog.info(testcaseName + "SUNIL H: Suite event name  "
						+ suiteEventTitle + " Test case event name "
						+ testcaseEventTitle);
				if (testcaseEventTitle.equals(suiteEventTitle)) {

					isTestCasePass = true;
					TestLog.info(testcaseName + "BOTH ARE EQUAL TEST CASE PASS"
							+ isTestCasePass);
				} else {
					TestLog.info(testcaseName + "NOT EQUAL TEST CASE FAILS");
					isTestCasePass = false;

				}

			}
			TestLog.info("VALIDATE END");
		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");

		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH  INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");

		}
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */
			if (globalSearchProvider != null) {
				try {
					totalResultCount = globalSearchProvider.getResultCount();
					TestLog
							.info(testcaseName
									+ " onGlobalSearchStart getPage() totalResultCount is :  "
									+ totalResultCount);
					TestLog
							.info(testcaseName
									+ " onGlobalSearchStart: getPage() LastRetrievedStartIndex is :  "
									+ globalSearchProvider
											.getLastRetrievedStartIndex());

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(pageSize);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.info(testcaseName
							+ " onGlobalSearchStart: : retrive sucess "
							+ retrieveInitiated);
				} catch (GlobalSearchException e) {
					TestLog
							.info(testcaseName
									+ " onGlobalSearchStart: GlobalSearchException : while retrive page   "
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
		TestLog.info("onGlobalSearchStop : callback");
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
					TestLog.info(testcaseName + " TEST CASE XTV EVENT NAME: "
							+ xtvEvent.getName());
					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					returnValue = ipEvent.getEventName();

					TestLog.info(testcaseName + "  TEST CASE VOD EVENT NAME "
							+ ipEvent.getEventName());

					break;

				default:
					TestLog.info(testcaseName + "Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info(testcaseName + "NULL SearchResultItem");
		}
		return returnValue;
	}
}
