/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrAggregateListing   	  
 * 	File Name  				: Mrdvr_AGG_LIST_005_Recorded.java             
 * 	Author  				: Chandrababu K                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrAggregateListing;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;

/**
 * 
 * <strong>TestCase title: Start global search for complete recorded events
 * </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>get DVRFilters from helper method by passing event status as
 * EVENT_STATUS_RECORDED_MASK and booking type as
 * CONTENT_BOOKING_TYPE_FILTER_EXPLICIT</li>
 * <li>if device discovery not failed get globlaSearchProvider from helper class
 * method by passing, DVRFilters , sort type sort order and
 * gloablsearchListener.</li>
 * <li>start search on global searchProvider wait for onGlobalSearchStart call
 * back</li>
 * <li>check search complete notification, once onGlobalSearchStart call back
 * received. <br>
 * get result count and retrieve First page and wait for onGlobalSearchRetrieval
 * call back</li>
 *<li>if onGlobalSearchRetrieval received get global search result from
 * globlasearchProvider.</li>
 *<li>if global search result list is not zero , check all events are complete
 * recorded or not</li>
 *<li>if all events are complete recorded then pass the test case else fail the
 * test case</li>
 *<li>if any onGlobalSearchError while starting search or retrieving page fail
 * the test case.</li>
 *</ol>
 * </p>
 * 
 * */
public class Mrdvr_AGG_LIST_005_Recorded extends TestCase implements
		GlobalSearchListener {

	private GlobalSearchProvider globalSearchProvider;
	private Mrdvr_GSAHelperClass gsaHelperClass;

	private boolean isTestCasePassed;

	private int eventStatus, count, totalCount;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_001_Recorded :: Block: init() started");

		boolean status = false;
		DVRFilter[] dvrFilters = null;
		int bookingType = -3;

		bookingType = ParameterExtractor.getIntParamValue(param, "bookingType");
		eventStatus = ParameterExtractor.getIntParamValue(param, "eventStatus");

		gsaHelperClass = new Mrdvr_GSAHelperClass();

		/**
		 * 
		 * create array of DVRFilter
		 * */
		dvrFilters = new DVRFilter[1];

		dvrFilters[0] = gsaHelperClass.getGSDVRFilter(bookingType, eventStatus,
				Mrdvr_GSAHelperClass.INVALID);

		/**
		 * get globlaSearchProvider from helper class method by passing
		 * DVRFilter ,sort type sort order and gloablsearchListener
		 * */
		globalSearchProvider = gsaHelperClass.getSearchProvider(
				SourceType.RECORDED, dvrFilters,
				SortCriteria.SORT_ORDER_ASCENDING,
				SortCriteria.SORT_TYPE_TITLE, this,
				Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID);

		if (globalSearchProvider != null) {
			try {
				/**
				 * start search on global search provider
				 * */
				globalSearchProvider.startSearch();
				status = true;
			} catch (GlobalSearchException e) {
				TestLog
						.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :GlobalSearchException while starting search "
								+ e.getMessageId());
			}

		} else {
			TestLog.info("Globlal search Provider null");
		}

		if (status) {
			/**
			 *if no exception raised then wait for onGlobalSearchStart call
			 * back
			 * */
			TestLog.info("wait for 2*60*1000 millisecond");
			stall(MrdvrAggregateListingSuite.STALL_GLOBAL_SEARCH);
		}

		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: init() Ended");

		return status;

	}

	public void execute() {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: execute() Started");

		if (isTestCasePassed) {
			setResult(PASS);
			TestLog.info("Test case pass");
		} else {
			setResult(FAIL);
			TestLog.info("Test case fail");
		}

		try {
			/**
			 * dispose search session
			 * */
			globalSearchProvider.dispose();
			TestLog.info("dispose called ");
			stall(MrdvrAggregateListingSuite.STALL_DISPOSE);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: unInit() Started");

		globalSearchProvider = null;
		gsaHelperClass = null;

		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: unInit() Ended");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchClose(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: onGlobalSearchClose() started");
		MrdvrAggregateListingSuite.printGlobalSearchStatus(status);
		stall(MrdvrAggregateListingSuite.STALL_CLEAR);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchError(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: onGlobalSearchError() started");
		MrdvrAggregateListingSuite.printGlobalSearchStatus(status);
		stall(MrdvrAggregateListingSuite.STALL_CLEAR);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchExpand(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: onGlobalSearchExpand() started");
		MrdvrAggregateListingSuite.printGlobalSearchStatus(status);
		stall(MrdvrAggregateListingSuite.STALL_CLEAR);

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchRetrieval
	 * (com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: onGlobalSearchRetrieval() started");
		GlobalSearchResultList globalSearchResultList = null;
		SearchResultItem searchResultItem = null;
		int index = 0;

		/**
		 * print search status
		 * */
		MrdvrAggregateListingSuite.printGlobalSearchStatus(status);

		try {
			/**
			 * get search result list from global search provider
			 * */
			globalSearchResultList = globalSearchProvider.getSearchResultList();
			TestLog.info("After GsResult ");

		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (globalSearchResultList != null) {
			TestLog.info("Gs Result is not null ");
			if (globalSearchResultList.size() > 0) {
				/**
				 * print search results
				 * */
				MrdvrAggregateListingSuite
						.printGlobalSearchResultList(globalSearchResultList);
				TestLog.info("Results Got");
				for (index = 0; index < globalSearchResultList.size(); index++) {
					searchResultItem = (SearchResultItem) globalSearchResultList
							.elementAt(index);
					if (searchResultItem != null) {
						TestLog
								.info(" Mrdvr_AGG_LIST_005_Recorded :is collapsed "
										+ searchResultItem.isCollapsed());
						Content content = searchResultItem.getContent();
						TestLog.info("Content Type " + content.getSource());

						boolean validateResultFirst = MrdvrAggregateListingSuite
								.validateContent(content, eventStatus);
						TestLog.info("validateResultFirst "
								+ validateResultFirst);
						boolean validateResultSecond = MrdvrAggregateListingSuite
								.validateResult(searchResultItem,
										MrdvrAggregateListingSuite.INVALID);
						TestLog.info("validateResultSecond "
								+ validateResultSecond);
						if (validateResultFirst && validateResultSecond) {

							isTestCasePassed = true;
						} else {
							isTestCasePassed = false;
							TestLog.info("validateResultFirst "
									+ validateResultFirst
									+ " validateResultSecond "
									+ validateResultSecond
									+ " -->validation fails");

							break;
						}
					} else {
						TestLog.info("search resul item is null ");
						isTestCasePassed = false;

						break;
					}
				}

				if ((index == globalSearchResultList.size())
						&& (isTestCasePassed)) {

					count += globalSearchResultList.size();

					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Count : "
									+ count);

					if (totalCount > count) {

						gsaHelperClass.getPage(globalSearchProvider,
								RetrievalDirection.NEXT_PAGE);
						stall(MrdvrAggregateListingSuite.STALL_SEARCH_RESULT_RETRIEVAL);
					}

				}

			} else {
				TestLog.info("Results list is zero ");
				isTestCasePassed = false;
			}
		} else {
			TestLog.info("GS result is null");
			isTestCasePassed = false;
		}
		
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStart(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: onGlobalSearchStart() started");

		boolean retrieveInitiated = false;

		MrdvrAggregateListingSuite.printGlobalSearchStatus(status);
		if ((status == SearchStatus.COMPLETED) && (retrieveInitiated == false)) {

			TestLog.info("SEARCH COMPLETED");
			try {

				/**
				 * get result count
				 * */

				totalCount = globalSearchProvider.getResultCount();
				TestLog.info("TotalResults Fetched: " + totalCount);
				/**
				 * retrieve first page
				 * */
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.FIRST_PAGE);

				TestLog.info(" Mrdvr_AGG_LIST_005_Recorded :Retrive sucess ?? "
						+ retrieveInitiated);

			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			}

			if (retrieveInitiated == true)
				stall(MrdvrAggregateListingSuite.STALL_SEARCH_RESULT_RETRIEVAL);
			else
				stall(MrdvrAggregateListingSuite.STALL_CLEAR);
		}

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStop(com.
	 * nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("TestCase: Mrdvr_AGG_LIST_005_Recorded :: Block: onGlobalSearchStop() started");
		MrdvrAggregateListingSuite.printGlobalSearchStatus(status);
		stall(MrdvrAggregateListingSuite.STALL_CLEAR);

	}

}
