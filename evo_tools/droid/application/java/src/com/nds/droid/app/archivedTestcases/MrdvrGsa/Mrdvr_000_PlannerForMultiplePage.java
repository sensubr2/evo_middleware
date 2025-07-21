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
 *  File Name               :  Mrdvr_000_PlannerForMultiplePage.java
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

public class Mrdvr_000_PlannerForMultiplePage extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;
	
	private boolean status;

	private boolean retrieveInitiated;

	private boolean nextPageRetCalled;
	
	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();

	private int totalResultCount;

	private boolean passTestcase;

	private int pageCount;
	
	private DVRFilter[] dvrFilters;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_000_PlannerForMultiplePage :: Block: init() started");
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {

			/**
			 * get globlaSearchProvider from helper class method by passing sort
			 * type sort order and gloablsearchListener
			 * */
			
			dvrFilters = new DVRFilter[1];

			dvrFilters[0] = gsaHelperClass
					.getGSDVRFilter(
							ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT,
							ContentFilterConstants.EVENT_STATUS_RECORDED_MASK,
							Mrdvr_GSAHelperClass.INVALID); 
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
						.info("Global Exception In TestCase: Mrdvr_000_PlannerForMultiplePage :: Block: init()");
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
					.info("TestCase: Mrdvr_000_PlannerForMultiplePage :: Block: init()Device discovery fail");

		}
		TestLog
				.info("TestCase: Mrdvr_000_PlannerForMultiplePage :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog.info("Execute started");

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

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback status: " + status);
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if (status == SearchStatus.RETRIEVAL_FAILED) {
			passTestcase = false;
		}
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");
		/**
		 * print search status
		 * */

		totalResultCount = totalResultCount - 6;

		MrdvrGsaSuite.printGlobalSearchStatus(status);
		TestLog.info("totalResultCount " + totalResultCount);
		if (totalResultCount >= 6) {
			try {
				gsResult = globalSearchProvider.getSearchResultList();
				if (gsResult != null) {
					if (gsResult.size() > 0) {
						MrdvrGsaSuite.printGlobalSearchResultList(gsResult);
						retrieveInitiated = gsaHelperClass.getPage(
								globalSearchProvider,
								RetrievalDirection.NEXT_PAGE);
						pageCount++;
						TestLog.info("pageCount " + pageCount);
						stall(MrdvrGsaSuite.WAITING_TIME);
					} else {
						passTestcase = true;
					}
				}

			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException : while getting results"
								+ e.getMessageId());
				nextPageRetCalled = false;
			}

		} else if (totalResultCount < 6) {
			try {
				gsResult = globalSearchProvider.getSearchResultList();
				if (gsResult != null) {
					if (gsResult.size() > 0) {
						MrdvrGsaSuite.printGlobalSearchResultList(gsResult);
						retrieveInitiated = gsaHelperClass.getPage(
								globalSearchProvider,
								RetrievalDirection.NEXT_PAGE);
						pageCount++;
						TestLog.info("pageCount " + pageCount);
						stall(MrdvrGsaSuite.WAITING_TIME);
					} else {
						passTestcase = true;
					}
				}

			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException : while getting results"
								+ e.getMessageId());
				nextPageRetCalled = false;
			}
		} else if (totalResultCount <= 0) {

			for (int i = 0; i < (pageCount - 1); i++) {
				try {
					gsResult = globalSearchProvider.getSearchResultList();
					if (gsResult != null) {
						if (gsResult.size() > 0) {
							MrdvrGsaSuite.printGlobalSearchResultList(gsResult);
							retrieveInitiated = gsaHelperClass.getPage(
									globalSearchProvider,
									RetrievalDirection.PREVIOUS_PAGE);

							TestLog.info("i" + i);
							stall(MrdvrGsaSuite.WAITING_TIME);
						} else {
							passTestcase = true;
						}
					}

				} catch (GlobalSearchException e) {
					TestLog
							.info("GlobalSearchException : while getting results"
									+ e.getMessageId());
					nextPageRetCalled = false;
				}
			}
			stall(MrdvrGsaSuite.CLEAR_WAITING);
		} else {
			stall(MrdvrGsaSuite.CLEAR_WAITING);
		}

	} 

	

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback");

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
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.FIRST_PAGE);
				pageCount++;
				TestLog
						.info(" Mrdvr_000_PlannerForMultiplePage :Retrive sucess ?? "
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
