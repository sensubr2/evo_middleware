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
 * 	File Name  				: Mrdvr_000_PlannerForDownloadedContent.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;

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
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;


/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    source,max results,extendedSearchParam, SortCriteria, 											  *
 * 2) start global search  wait for search complete notification                                          *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success, get search result.                                                      *      
 * 6) if result list size is not zero pass the test case.                                           						  *                       
 *  																								      *                                                         
 *                                                                                                        *
 * ********************************************************************************************************/

public class Mrdvr_000_PlannerForDownloadedContent extends TestCase implements
		GlobalSearchListener {

	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();
	private int eventStatus;
	private int bookingType;
	private DVRFilter[] dvrFilters;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: init() started");

		TestLog
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: init() MrdvrGsaSuite.deviceDiscoveryFailed "
						+ MrdvrGsaSuite.deviceDiscoveryFailed);
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {

			eventStatus = ParameterExtractor.getIntParamValue(param,
					"eventStatus");
			bookingType = ParameterExtractor.getIntParamValue(param,
					"bookingType");

			TestLog
					.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: init() bookingType "
							+ bookingType);

			TestLog
					.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: init() eventStatus "
							+ eventStatus);
			gsaHelperClass = new Mrdvr_GSAHelperClass();

			/**
			 * 
			 * create array of DVRFilter
			 * */
			dvrFilters = new DVRFilter[1];

			dvrFilters[0] = gsaHelperClass.getGSDVRFilter(bookingType,
					eventStatus, Mrdvr_GSAHelperClass.INVALID);

			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
					SortCriteria.SORT_ORDER_ASCENDING,
					SortCriteria.SORT_TYPE_TITLE, this,
					Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID);

			if (gsProvider != null) {
				try {
					gsProvider.startSearch();
					status = true;
				} catch (GlobalSearchException e) {
					TestLog
							.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :GlobalSearchException while starting search "
									+ e.getMessageId());
				}

			} else {
				TestLog.info("Globlal search Provider null");
			}

			/**
			 *if no exception raised then wait for notification
			 * */

			if (status) {
				TestLog.info("wait for 2*60*1000 millisecond");
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			}
		} else {
			TestLog
					.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: init() device discovery fail");
		}
		TestLog
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: execute() Started");

		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("Test case pass");
		} else {
			setResult(FAIL);
			TestLog.info("Test case fail");
		}

		try {
			gsProvider.dispose();
			stall(60 * 1000);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: unInit() Started");

		gsResultList = null;
		gsProvider = null;
		gsaHelperClass = null;

		

		TestLog
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: unInit() Ended");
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
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: onGlobalSearchClose() started");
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
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: onGlobalSearchError() started");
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
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: onGlobalSearchExpand() started");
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
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: onGlobalSearchRetrieval() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
			TestLog.info("After GsResult ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			TestLog.info("Gs Result is not null ");
			if (gsResultList.size() > 0) {
				TestLog.info("");
				MrdvrGsaSuite.printGlobalSearchResultList(gsResultList);
				TestLog.info("Results Got");
				isTestCasePass = true;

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
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: onGlobalSearchStart() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH  INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");
			try {
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info("TotalResults Fetched: " + totalResultCount);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			}
		}
		TestLog
				.info(" Mrdvr_000_PlannerForDownloadedContent :Retrive sucess ?? "
						+ retrieveInitiated);
		if (((status == SearchStatus.COMPLETED) || (status == SearchStatus.IN_PROGRESS))
				&& (retrieveInitiated == false)) {

			try {
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info("TotalResults Fetched: " + totalResultCount);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			} catch (Exception e) {
				TestLog.debug("Exception: while getResultCount(): "
						+ e.getMessage());
			}
			TestLog.info("SEARCH COMPLETED 3 ");
			try {
				retrieveInitiated = gsaHelperClass
				.getPage(globalSearchProvider,RetrievalDirection.FIRST_PAGE);

				TestLog.info("SEARCH COMPLETED 4 ");
			} catch (Exception e) {
				TestLog.debug("Exception: while retrivePage(): "
						+ e.getMessage());
			}

			TestLog.info("SEARCH COMPLETED 2");
			TestLog
					.info(" Mrdvr_000_PlannerForDownloadedContent :Retrive sucess ?? after "
							+ retrieveInitiated);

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
				.info("TestCase: Mrdvr_000_PlannerForDownloadedContent :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

}
