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
 *  File Name               :  Mrdvr_037a_PlannerForMultiplePage.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;


import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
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
 * <strong>TestCase title: Start global search, retrieve First page , then retrieve Next page  </strong><br>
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
 * get result count and retrieve First page and wait for onGlobalSearchRetrieval
 * call back</li>
 * <li>once onGlobalSearchRetrieval call back received. <br>
 * get global search list  and retrieve Next page and wait for onGlobalSearchRetrieval
 * call back</li>
 *<li>if onGlobalSearchRetrieval received get global search result for second page from
 * globlasearchProvider.</li>
 *<li>if both onGlobalSearchRetrieval success and  results list  for both pages are not zero pass the test cases</li>
 *<li>if any onGlobalSearchError while starting search or retrieving page fail
 * the test case.</li>
 *</ol>
 * </p>
 * 
 * */


/*
 * comment: retreive till last page.
 * */

public class Mrdvr_037a_PlannerForMultiplePage extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	
	private boolean nextPageGot;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean nextPageRetCalled;
	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();

	private boolean secondPageResulGot;

	private boolean firstPageResulGot;

	private int totalResultCount;

	private boolean secondNextPageCalled;

	private boolean thirdPageResultGot;
	
	private DVRFilter[] dvrFilters;

	private int pageCount;

	private boolean passTestcase;

	private boolean previousCalled;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_037a_PlannerForMultiplePage :: Block: init() started");
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {

			
			dvrFilters = new DVRFilter[1];

/*			dvrFilters[0] = gsaHelperClass.getGSDVRFilter(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT,
							ContentFilterConstants.EVENT_STATUS_RECORDED_MASK,
							Mrdvr_GSAHelperClass.INVALID);*/
			
			/*dvrFilters[0] = gsaHelperClass
			.getGSDVRFilter(
					ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD,
					ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK,
					Mrdvr_GSAHelperClass.INVALID);*/
			
			
			dvrFilters[0] = gsaHelperClass.getGSDVRFilter(
					ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES,
					ContentFilterConstants.EVENT_STATUS_RECORDED_MASK,
					Mrdvr_GSAHelperClass.INVALID);
			
			/**
			 * get globlaSearchProvider from helper class method by passing sort
			 * type sort order and gloablsearchListener
			 * */
			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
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
						.info("Global Exception In TestCase: Mrdvr_037a_PlannerForMultiplePage :: Block: init()");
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
					.info("TestCase: Mrdvr_037a_PlannerForMultiplePage :: Block: init()Device discovery fail");

		}
		TestLog
				.info("TestCase: Mrdvr_037a_PlannerForMultiplePage :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog.info("Execute started");

		TestLog.info("Execute started " + passTestcase);

		if (passTestcase) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase Fail:");
			setResult(FAIL);
		}

		try {
			/**
			 * 
			 * dispose search session
			 * **/
			gsProvider.dispose();
			stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info("Execute ended");
	}

	public void unInit() {
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage unInit() start");
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage unInit() ended");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage onGlobalSearchClose : callback");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage onGlobalSearchError : callback status: " + status);
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage onGlobalSearchExpand : callback");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info("Mrdvr_037a_PlannerForMultiplePage onGlobalSearchRetrieval : callback");
		/**
		 * print search status
		 * */
		
		
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage totalResultCount " + totalResultCount);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			if (gsResult != null) { 
				if (gsResult.size() > 0) {
					TestLog.info("gsResult.size() onGlobalSearchRetrieval " + gsResult.size());
					MrdvrGsaSuite.printGlobalSearchResultList(gsResult);
				/*	totalResultCount = totalResultCount
							- Mrdvr_GSAHelperClass.PAGE_SIZE;
				*/	TestLog.info("pageCount onGlobalSearchRetrieval " + pageCount);
					if (totalResultCount > 0) {
						retrieveInitiated = gsaHelperClass.getPage(
								globalSearchProvider,
								RetrievalDirection.NEXT_PAGE);
						totalResultCount = totalResultCount
						- Mrdvr_GSAHelperClass.PAGE_SIZE;
						nextPageRetCalled=true;
						pageCount++;
						TestLog.info("pageCount " + pageCount);
						stall(MrdvrGsaSuite.WAITING_TIME);
					} else if (totalResultCount <= 0
							&& nextPageRetCalled == true && pageCount != 0) {
						TestLog.info("previous called " + pageCount);
						retrieveInitiated = gsaHelperClass.getPage(
								globalSearchProvider,
								RetrievalDirection.PREVIOUS_PAGE);
						TestLog.info("onGlobalSearchRetrieval previous called ");
						pageCount--;
						TestLog.info("pageCount " + pageCount);
						stall(MrdvrGsaSuite.WAITING_TIME);
					} else {
						passTestcase = true;
						stall(0);
					}
				} else {
					passTestcase = false;
				}
			}

		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			nextPageRetCalled = false;
		}
}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage onGlobalSearchStart : callback");

		if ((status == SearchStatus.COMPLETED) && (retrieveInitiated == false)) {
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
				if (totalResultCount != 0) {
					retrieveInitiated = gsaHelperClass
							.getPage(globalSearchProvider,
									RetrievalDirection.FIRST_PAGE);
					totalResultCount = totalResultCount
					- Mrdvr_GSAHelperClass.PAGE_SIZE;
		
				} else {
					TestLog.info("no result to retreive");
				}
				TestLog
						.info(" Mrdvr_037a_PlannerForMultiplePage :Retrive sucess ?? "
								+ retrieveInitiated);

			} catch (GlobalSearchException e) {
				TestLog
						.info("Mrdvr_037a_PlannerForMultiplePage GlobalSearchException  while getting result count "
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
		TestLog.info("Mrdvr_037a_PlannerForMultiplePage onGlobalSearchStop : callback");
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

}
