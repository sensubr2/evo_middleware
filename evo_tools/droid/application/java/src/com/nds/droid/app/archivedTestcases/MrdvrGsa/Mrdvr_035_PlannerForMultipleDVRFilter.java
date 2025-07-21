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
 * 	File Name  				: Mrdvr_022_PlannerForPartialRecodedContent.java             
 * 	Author  				: sunilh                 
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
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

/**
 * 
 * <strong>TestCase title: Start global search for Multiple DVRFilter
 * </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>get multiple DVRFilters from helper method by passing event status ,booking type </li>
 * <li>if device discovery not failed get globlaSearchProvider from helper class
 * method by passing, DVRFilters  , sort type sort order
 * and gloablsearchListener.</li>
 * <li>start search on global searchProvider wait for onGlobalSearchStart call
 * back</li>
 * <li>check search complete notification, once onGlobalSearchStart call back
 * received. <br>
 * get result count and retrieve First page and wait for onGlobalSearchRetrieval
 * call back</li>
 *<li>if onGlobalSearchRetrieval received get global search result from
 * globlasearchProvider.</li>
 *<li>if global search result list is not zero , check all events are complete
 * recorded and series or not</li>
 *<li>if all events are complete recorded and series then pass the test case
 * else fail the test case</li>
 *<li>if any onGlobalSearchError while starting search or retrieving page fail
 * the test case.</li>
 *</ol>
 * </p>
 * 
 * */
public class Mrdvr_035_PlannerForMultipleDVRFilter extends TestCase implements
		GlobalSearchListener {

	

	
	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private SearchResultItem gsResultsOne;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass;
	private int eventStatus;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: init() started");
		gsaHelperClass = new Mrdvr_GSAHelperClass();

		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {
			 /** 
			 * create array of DVRFilter
			 * */
			DVRFilter[] dvrFilters = new DVRFilter[4];
			System.out.println(" dvrFilters " + dvrFilters);
			dvrFilters[0] = gsaHelperClass
					.getGSDVRFilter(
							ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT,
							ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
									| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK,
							Mrdvr_GSAHelperClass.INVALID);
			dvrFilters[1] = gsaHelperClass
					.getGSDVRFilter(
							ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR,
							ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
									| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK,
							Mrdvr_GSAHelperClass.INVALID);
			dvrFilters[2] = gsaHelperClass
					.getGSDVRFilter(
							ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR,
							ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
									| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK,
							Mrdvr_GSAHelperClass.INVALID);
			dvrFilters[3] = gsaHelperClass
					.getGSDVRFilter(
							ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD,
							ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK
									| ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK,
							Mrdvr_GSAHelperClass.INVALID);

			
			/**
			 * get globlaSearchProvider from helper class method by passing
			 * DVRFilter ,sort type sort order and gloablsearchListener
			 * */
			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
					SortCriteria.SORT_ORDER_ASCENDING,
					SortCriteria.SORT_TYPE_TITLE, this,
					Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID);
			if (gsProvider != null) {
				try {
					/**
					 * start search on global search provider
					 * */
					gsProvider.startSearch();
					status = true;
					TestLog.info("search started");
				} catch (GlobalSearchException e) {
					TestLog
							.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :GlobalSearchException while starting search "
									+ e.getMessageId());
				}

			} else {
				TestLog.info("Globlal search Provider null");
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
					.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: init() device discevry fail");
		}
		TestLog
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: execute() Started");

		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("Test case pass");
		} else {
			setResult(FAIL);
			TestLog.info("Test case fail");
		}

		try {
			
			/**
			 * 
			 * dispose search session 
			 * **/
			gsProvider.dispose();
			stall(MrdvrGsaSuite.DISPOSE_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: unInit() Started");

		

		gsResultList=null;
		gsProvider=null;	
		gsaHelperClass=null;
		gsResultsOne=null;

		
		TestLog
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: unInit() Ended");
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
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: onGlobalSearchClose() started");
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
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: onGlobalSearchError() started");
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
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: onGlobalSearchExpand() started");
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
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: onGlobalSearchRetrieval() started");
		
		
		/**
		 * print search status
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		
		TestLog.info("1");
		//isTestCasePass=gsaHelperClass.isTestCassPass(globalSearchProvider, eventStatus);
		TestLog.info("2");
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
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: onGlobalSearchStart() started");
		/**
		 * print search status
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if ((status == SearchStatus.COMPLETED) && (retrieveInitiated == false)) {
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
						.info(" Mrdvr_035_PlannerForMultipleDVRFilter :Retrive sucess ?? "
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
				.info("TestCase: Mrdvr_035_PlannerForMultipleDVRFilter :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

}

