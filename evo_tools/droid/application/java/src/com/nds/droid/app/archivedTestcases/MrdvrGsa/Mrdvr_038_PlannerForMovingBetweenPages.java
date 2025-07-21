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
 *  Task/Module Name   		:  GlobalSearch
 *  File Name               :  Mrdvr_038_PlannerForMovingBetweenPages.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;


import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

/**
 * 
 * <strong>TestCase title: Start global search, retrieve First page , then retrieve Next page , again retrieve Previous page  </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>if device discovery not failed get globlaSearchProvider from helper class
 * method by passing, DVRFilters  , sort type sort order
 * and gloablsearchListener.</li>
 * <li>start search on global searchProvider wait for onGlobalSearchStart call
 * back</li>
 * <li>check search complete notification, once onGlobalSearchStart call back
 * received. <br>
 * get result count and retrieve FIRST_PAGE and wait for onGlobalSearchRetrieval
 * call back</li>
 * <li>once onGlobalSearchRetrieval call back received. for FIRST_PAGE <br>
 * get global search list  and retrieve NEXT_PAGE and wait for onGlobalSearchRetrieval
 * call back</li>
 * * <li>once onGlobalSearchRetrieval call back received. for NEXT_PAGE <br>
 * get global search list  and retrieve PREVIOUS_PAGE and wait for onGlobalSearchRetrieval
 * call back</li>
 *<li>if onGlobalSearchRetrieval received get global search result for second page from
 * globlasearchProvider.</li>
 *<li>if  onGlobalSearchRetrieval for PREVIOUS_PAGE success and  results list  for PREVIOUS_PAGE pages are not zero pass the test cases</li>
 *<li>if any onGlobalSearchError while starting search or retrieving page fail
 * the test case.</li>
 *</ol>
 * </p>
 * 
 * */

public class Mrdvr_038_PlannerForMovingBetweenPages extends TestCase implements
		GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	private boolean previousPageGot;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean nextPageRetCalled;

	private GlobalSearchResultList gsResult = null;

	private boolean prevPageRetCalled;

	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();

	private boolean gotresultForPreviousPage;

	private int totalResultCount;

	private boolean secondNextPageRetCalled;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_038_PlannerForMOvingBetweenPages :: Block: init() started");
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {

			/**
			 * get globlaSearchProvider from helper class method by passing sort
			 * type sort order and gloablsearchListener
			 * */
			gsProvider = gsaHelperClass.getGSProvider(null,
					SortCriteria.SORT_ORDER_ASCENDING,
					SortCriteria.SORT_TYPE_TITLE, this,
					Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID);

			try {
				/**
				 * start search on global search provider
				 * */
				gsProvider.startSearch();
				status = true;
			} catch (GlobalSearchException e) {
				TestLog
						.info("Global Exception In TestCase: Mrdvr_038_PlannerForMOvingBetweenPages :: Block: init()");
			}
			if (status) {
				/**
				 * if no exception raised then wait for onGlobalSearchStart call
				 * back
				 * */

				TestLog.info("wait for 2*60*1000 millisecond");
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			}
		} else {
			TestLog
					.info("TestCase: Mrdvr_038_PlannerForMOvingBetweenPages :: Block: init()Device discovery fail");

		}
		TestLog
				.info("TestCase: Mrdvr_038_PlannerForMOvingBetweenPages :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog.info("Execute started");

		if (previousPageGot && gotresultForPreviousPage) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase fail:");
			setResult(FAIL);
		}

		try {
			/**
			 * 
			 * dispose search session
			 * **/
			gsProvider.dispose();
			stall(MrdvrGsaSuite.DISPOSE_TIME);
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
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback status: " + status);
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback " + status);
		/**
		 * print search status
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if ((nextPageRetCalled == false) && (prevPageRetCalled == false)) {
			/** Got the 1st page notification. Proceed to fetch NEXT_PAGE. */
			try {

				gsResult = globalSearchProvider.getSearchResultList();
				TestLog.info("search result called first time ");
				TestLog.info("retrievePage  NEXT_PAGE Intiated ");
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.NEXT_PAGE);
				TestLog
						.info("retrievePage  NEXT_PAGE called ??  retrieveInitiated "
								+ retrieveInitiated);
				nextPageRetCalled = true;
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException : while retrive next page ");
				e.printStackTrace();
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while retrive next page "
						+ e.getMessageId());
				e.printStackTrace();
			}

		} else if ((nextPageRetCalled == true)
				&& (secondNextPageRetCalled == false)
				&& (prevPageRetCalled == false)) {
			/**
			 * Got the 1st page notification. Proceed to fetch second NEXT_PAGE.
			 */
			try {

				gsResult = globalSearchProvider.getSearchResultList();
				TestLog.info("search result called first time ");
				TestLog.info("retrievePage  NEXT_PAGE Intiated ");
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.NEXT_PAGE);
				TestLog
						.info("retrievePage  NEXT_PAGE called ??  retrieveInitiated "
								+ retrieveInitiated);
				secondNextPageRetCalled = true;
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException : while retrive next page ");
				e.printStackTrace();
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while retrive next page "
						+ e.getMessageId());
				e.printStackTrace();
			}

		} else if ((nextPageRetCalled == true)
				&& (secondNextPageRetCalled == true)
				&& (prevPageRetCalled == false)) {
			/** Got the 2st page notification. Proceed to fetch PREVIOUS_PAGE. */
			try {
				gsResult = globalSearchProvider.getSearchResultList();
				TestLog.info("search result called second time ");
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.PREVIOUS_PAGE);
				TestLog
						.info("retrievePage  PREVIOUS_PAGE called ??  retrieveInitiated "
								+ retrieveInitiated);

				prevPageRetCalled = true;
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException : while retrive PREVIOUS_PAGE ");
				e.printStackTrace();
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException : while retrive PREVIOUS_PAGE "
								+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			/**
			 * Got the retrieve notification for next page also. Clear the
			 * timer.
			 */
			try {
				gsResult = globalSearchProvider.getSearchResultList();
				TestLog.info("search result called third time ");
				if (gsResult != null) {
					if (gsResult.size() > 0) {
						MrdvrGsaSuite.printGlobalSearchResultList(gsResult);
						gotresultForPreviousPage = true;
					}
				}

				previousPageGot = true;
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while getting results"
						+ e.getMessageId());
				previousPageGot = false;
			}

			if (previousPageGot) {
				TestLog.info("List Size: " + gsResult.size());
				stall(20 * 1000);
			}

		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback");
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if (status == SearchStatus.COMPLETED && (retrieveInitiated == false)) {
			/* Retrieve first page. */

			TestLog.info("SEARCH COMPLETED  ");
			try {
				/**
				 * get result count
				 * */

				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info("TotalResults Fetched: " + totalResultCount);
				/**
				 * retrieve first page
				 * */
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.FIRST_PAGE);
				TestLog
						.info(" Mrdvr_038_PlannerForMOvingBetweenPages :Retrive sucess ?? "
								+ retrieveInitiated);

			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException  while getting result count "
								+ e.getMessageId());
				e.printStackTrace();
			}

			if (retrieveInitiated == true)
				stall(MrdvrGsaSuite.WAITING_TIME);
			else
				stall(MrdvrGsaSuite.CLEAR_WAITING);

		}

	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback");
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

}
