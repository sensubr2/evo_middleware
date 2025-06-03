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
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrGsa    	  
 * 	File Name  				: Mrdvr_023_PlannerForCompleteSeriesRecodedContent.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;


import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.ExtendedSearchParam;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.GroupContent;

/**
 * 
 * <strong>TestCase title: Start global search for Complete Series Recoded Content  </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>get DVRFilters from helper method by passing event status as
 * EVENT_STATUS_RECORDED_MASK and booking type as
 * CONTENT_BOOKING_TYPE_FILTER_SERIES</li>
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
 * recorded  and series or not</li>
 *<li>if all events are complete recorded  and series then pass the test case else fail the
 * test case</li>
 *<li>if any onGlobalSearchError while starting search or retrieving page fail
 * the test case.</li>
 *</ol>
 * </p>
 * 
 * */
public class Mrdvr_023_PlannerForCompleteSeriesRecodedContent extends TestCase implements
 GlobalSearchListener {

	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;

	private boolean retrieveInitiated;
	private SearchResultItem gsResultsOne;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass;
	private DVRFilter[] dvrFilters;
	GlobalSearchProvider globalSearchProvider = null;
	GlobalSearchFilter globalSearchFilter = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: init() started");
	

		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {
			gsaHelperClass = new Mrdvr_GSAHelperClass();
			/**
			 * 
			 * create array of DVRFilter
			 * */
			dvrFilters = new DVRFilter[1];
			dvrFilters[0] = gsaHelperClass.getGSDVRFilter(
					ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES,
					ContentFilterConstants.EVENT_STATUS_RECORDED_MASK,
					Mrdvr_GSAHelperClass.INVALID);
			/**
			 * get Global Search Listner
			 * */
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
		
			/**
			 * filter for Threshould 
			 * */
			
			globalSearchFilter.setThreshold(5);
			
			//globalSearchFilter.setContentViewedStatus(1);
			
			/**
			 * 
			 * filter for search source type
			 * */
			globalSearchFilter.setSource(SourceType.RECORDED);
			/**
			 * Extended Search Param for GSA to provide search item type and
			 * search server location URL.
			 * */
			ExtendedSearchParam extendedSearchParam = ExtendedSearchParam
					.getExtendedSearchParam();
			String[] urlList = new String[1];

			/**
			 * control URL is from suite MrdvrGsaSuite.java
			 * */
			urlList[0] = MrdvrGsaSuite.searchUrl;

			
			
			extendedSearchParam
					.setExtendedParam(
							ExtendedSearchParam.PARAM_TYPE_SEARCH_LOCATION_URL,
							urlList);
			
			/**
			 * filter for to set Extended Param.
			 * */
			globalSearchFilter.setExtendedSearchParam(extendedSearchParam);

			/**
			 * filter for content status i.e Fully recorded or partially
			 * recorded etc.
			 **/
			if(dvrFilters != null)
			globalSearchFilter.setDVRFilters(dvrFilters);

			

			/**
			 * filter for max result
			 * */
			globalSearchFilter.setMaxResults(MrdvrGsaSuite.MAX_RESULTS);

			
			/**
			 * Sort Criteria instance to set to Global search Filter and set
			 * order and type of sort
			 * */

			SortCriteria sortCriteria = null;
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			GlobalSearchManager globalSearchManager = GlobalSearchManager
					.getInstance();
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(
					globalSearchFilter, sortCriteria, this);
			if (globalSearchProvider != null) {
				try {
					/**
					 * start search on global search provider
					 * */
					globalSearchProvider.startSearch();
					status = true;
				} catch (GlobalSearchException e) {
					TestLog
							.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :GlobalSearchException while starting search "
									+ e.getMessageId());
				}

			} else {
				TestLog.info("Globlal search Provider null");
			}

			if (status) {
				 /**
				  * if no exception raised then 
				  *  wait for onGlobalSearchStart call back 
				  * */
				TestLog.info("wait for 10*60*1000 millisecond");
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			}
		} else {
			TestLog
			.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: init() discovery failed not starting GSA");
		}
		TestLog
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: execute() Started");

		if (isTestCasePass) {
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
			gsProvider.dispose();
			stall(MrdvrGsaSuite.DISPOSE_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: unInit() Started");

		gsResultList = null;
		gsProvider = null;
		gsaHelperClass = null;
		gsResultsOne = null;

		TestLog
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: unInit() Ended");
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
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: onGlobalSearchClose() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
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
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: onGlobalSearchError() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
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
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: onGlobalSearchExpand() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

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
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: onGlobalSearchRetrieval() started");
		/**
		 * print search status
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		try {
			/**
			 * get search result list from global search provider
			 * */
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			isTestCasePass = true;
			if (gsResultList.size() > 0) {
				/**
				 * print search results
				 * */
				MrdvrGsaSuite.printGlobalSearchResultList(gsResultList);
				TestLog.info("Results Got");
				for (int i = 0; i < gsResultList.size(); i++) {
					gsResultsOne = (SearchResultItem) gsResultList.elementAt(i);

					Content content = gsResultsOne.getContent();
					TestLog.info("Content Type " + content.getSource());
					if ( (content.getSource() == ContentSourceType.TYPE_GROUP) ||
						 (content.getSource() == ContentSourceType.TYPE_RECORDED) )
					{
						GroupContent groupContent = (GroupContent) content;
						TestLog.info("getSeriesId "
								+ groupContent.getSeriesId());
						TestLog.info("getType " + groupContent.getType());
						isTestCasePass = true;
						TestLog.info("Content type is  a TYPE_GROUP");
					} else {
						TestLog.info("Content type is not a TYPE_GROUP");
						isTestCasePass = false;
						stall(0);
						break;
					}
				}

			} else {
				TestLog.info("Results list is zero ");
				isTestCasePass = false;
			}
		} else {
			TestLog.info("GS result is null");
			isTestCasePass = false;
		}
		stall(MrdvrGsaSuite.CLEAR_WAITING);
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
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: onGlobalSearchStart() started");
		/**
		 * print search status
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if (status == SearchStatus.COMPLETED && (retrieveInitiated == false)) {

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
						.info("Mrdvr_023_PlannerForCompleteSeriesRecodedContent : Retrive sucess ?? "
								+ retrieveInitiated);

			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			}

			if (retrieveInitiated == true)
				stall(MrdvrGsaSuite.WAITING_TIME);
			else
				stall(MrdvrGsaSuite.CLEAR_WAITING);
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
				.info("TestCase: Mrdvr_023_PlannerForCompleteSeriesRecodedContent :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

}
